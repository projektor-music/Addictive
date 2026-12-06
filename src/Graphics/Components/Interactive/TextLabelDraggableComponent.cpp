/*
  ==============================================================================

    TextLabelDraggableComponent.cpp
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelDraggableComponent.h"
#include "Graphics/Components/BoxPainter.h"

#include "Graphics/Navigation/NavigationStep.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include <cmath>

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** The excursion track's height in pixels, and how far above the field's bottom edge it sits. */
    constexpr int modulationTrackHeight = 2;
    constexpr int modulationTrackInset = 2;
}

//==============================================================================

TextLabelDraggableComponent::TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, EditableParameter& parameter,
                                                         const TempoSource* tempo)
    : config(ConfigFactory::getInstance().getTextLabelDraggableConfig(key)), parameter(parameter),
      tempo(tempo)
{
    // The base's four mouse handlers are final, so the right-click raise hangs off its own callback
    // rather than an override -- which is the escape hatch that base documents for exactly this.
    onMouseDown = [this](const juce::MouseEvent& e)
    {
        plainPress = ! e.mods.isPopupMenu() && ! e.mods.isAnyModifierKeyDown() && e.getNumberOfClicks() == 1
                  && ! isArmedForModulation();
        handleParameterPopupClick(e);
    };

    setNavigationRole(Role::Leaf);

    // The base fires onClick from its own final mouseUp, so this doubles as the gesture-end hook.
    // It fires on EVERY mouse-up though, including one with no drag in between, so the guard below
    // is what keeps the begin/end calls matched -- without it a plain click ends a gesture that
    // mouseDrag() never began, which JUCE asserts on in debug builds.
    //
    // `dragging` is the only thing that can distinguish the two cases here: onClick is a plain
    // callback with no MouseEvent to inspect.
    onClick = [this]
    {
        // Unconditional and first: a modulation gesture is ended by a release whether or not the
        // pointer ever moved, where the value gesture below is guarded on having actually begun.
        handleModulationMouseUp();

        if (! dragging)
        {
            // Copied first, because the owner's handler may destroy this field.
            if (plainPress && onPlainClick)
            {
                auto callback = onPlainClick;
                callback();
            }

            return;
        }

        this->parameter.endChangeGesture();
        dragging = false;

        if (dragSource)
        {
            dragSource->enableUnboundedMouseMovement(false);
            dragSource.reset();
        }
    };

    // paint() already reads the parameter fresh every time, so following an external change is
    // purely a matter of being told to repaint. Listening on the editable rather than on the APVTS
    // is what keeps this class free of any ParameterRegistry dependency -- it stays a Graphics/
    // widget bound to a value, with no opinion about which tier stores it.
    parameter.addChangeListener(this);
}

TextLabelDraggableComponent::~TextLabelDraggableComponent()
{
    // Before the subscription goes, since the popup reads the parameter through this widget -- see
    // the destructor's doc.
    dismissParameterPopup();

    parameter.removeChangeListener(this);
}

void TextLabelDraggableComponent::editableValueChanged()
{
    repaint();
}

void TextLabelDraggableComponent::pressBegan(const juce::MouseEvent& e)
{
    // The return value is deliberately dropped: what a claimed press has to prevent is the VALUE
    // drag, and mouseDrag() below is where that is prevented. Nothing else about a press changes.
    handleModulationMouseDown(e);
}

void TextLabelDraggableComponent::paintModulationOverlay(juce::Graphics& g, const juce::Colour accent,
                                                          const juce::Colour marker,
                                                          const float fromNorm, const float toNorm,
                                                          const float liveNorm)
{
    const auto content = getContentBounds();

    if (content.getWidth() <= 0)
        return;

    const auto band = juce::Rectangle<int>(content.getX(),
                                           content.getBottom() - modulationTrackHeight - modulationTrackInset,
                                           content.getWidth(), modulationTrackHeight).toFloat();

    const float fromX = band.getX() + band.getWidth() * juce::jmin(fromNorm, toNorm);
    const float toX = band.getX() + band.getWidth() * juce::jmax(fromNorm, toNorm);

    // Translucent, so the track reads as a range rather than a second value display.
    g.setColour(accent.withAlpha(Modulatable::bandOpacity));
    g.fillRect(juce::Rectangle<float>(fromX, band.getY(), juce::jmax(1.0f, toX - fromX), band.getHeight()));

    // Square rather than round, and as tall as the track is thick times two, so the marker is
    // findable on a two-pixel band without becoming the thing you see first.
    const float markerX = band.getX() + band.getWidth() * juce::jlimit(0.0f, 1.0f, liveNorm);

    g.setColour(marker);
    g.fillRect(juce::Rectangle<float>((float) modulationTrackHeight, band.getHeight() * 2.0f)
                   .withCentre({ markerX, band.getCentreY() }));
}

void TextLabelDraggableComponent::mouseDrag(const juce::MouseEvent& e)
{
    // A right-button drag belongs to the popup gesture, not to this one. Without this an
    // unnoticed pixel of movement while right-clicking would move the value as well as opening the
    // popup over it.
    if (e.mods.isPopupMenu())
        return;

    // Before the lazy gesture start below, not after it: an armed or Shift drag moves a DEPTH, and
    // opening a host change gesture on the value would leave one the release never closes.
    if (handleModulationMouseDrag(e))
        return;

    // Lazily start the gesture on the first drag event rather than on mouse-down, so a plain click
    // never opens one. Unbinding the mouse here is what lets a long drag keep going past the
    // label's edge or the edge of the screen.
    if (!dragging)
    {
        dragging = true;
        dragStartValue = parameter.getValue();
        parameter.beginChangeGesture();
        dragSource = e.source;
        dragSource->enableUnboundedMouseMovement(true);
    }

    // Read live rather than from e.mods, so pressing or releasing Ctrl part-way through a drag takes
    // effect immediately. Sensitivity is per pixel in DRAG SPACE, which is the normalised value only
    // while the skew below is 1, so dividing it slows the drag down either way.
    const bool ctrlDown = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float sensitivity = ctrlDown ? config.getSensitivity() / static_cast<float>(Constants::ctrlFineDragRatio)
                                        : config.getSensitivity();

    // Screen Y grows downward, so this subtraction is what makes dragging up increase the value.
    // Measured against the mouse-down point rather than the previous event, so the value depends
    // only on where the pointer is now -- no accumulated drift, and no need to store a last
    // position.
    float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y);

    const float skew = config.getDragSkewExponent();

    // A linear config takes the arithmetic it always took, untouched: pow() at an exponent of 1 is
    // identity in theory and not always in floats, and every other field in the plugin is linear.
    float newValue;

    if (juce::approximatelyEqual(skew, 1.0f))
    {
        newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy * sensitivity);
    }
    else
    {
        // The gesture is linear in DRAG SPACE and the parameter is the skewed image of it, so the
        // pointer moves at one speed while the value it writes accelerates -- which is what gives a
        // 512-wide count single-step control at the bottom without a 511px sweep.
        const float startInDragSpace = std::pow(dragStartValue, 1.0f / skew);

        newValue = std::pow(juce::jlimit(0.0f, 1.0f, startInDragSpace + dy * sensitivity), skew);
    }

    parameter.setValueNotifyingHost(newValue);
    repaint();
}

bool TextLabelDraggableComponent::adjust(const int dx, const int dy, const bool fine)
{
    const int steps = dx + dy;

    if (steps == 0)
        return false;

    const auto range = parameter.getNormalisableRange();
    const float current = parameter.getValue();
    const float travel = (float) steps * NavigationStep::pixels(fine) * config.getSensitivity();
    const float skew = config.getDragSkewExponent();

    float value;

    // The same two branches as mouseDrag(), so a key press and two pixels of drag land on one value.
    if (NavigationStep::isDiscrete(range))
        value = NavigationStep::discreteStep(range, current, steps);
    else if (juce::approximatelyEqual(skew, 1.0f))
        value = juce::jlimit(0.0f, 1.0f, current + travel);
    else
        value = std::pow(juce::jlimit(0.0f, 1.0f, std::pow(current, 1.0f / skew) + travel), skew);

    const bool moved = NavigationStep::write(parameter, value);
    repaint();
    return moved;
}

bool TextLabelDraggableComponent::adjustModulation(const int steps, const bool fine)
{
    return nudgeModulationDepth(steps, NavigationStep::pixels(fine));
}

void TextLabelDraggableComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
    repaint();
}

void TextLabelDraggableComponent::paint(juce::Graphics& g)
{
    // fillAll() specifically cannot be used here -- it would flood the margin band as well, which
    // is the one call that silently defeats the box model.
    const auto border = getBorderBounds();
    BoxPainter::paint(g, border.toFloat(), resolveColor(config.getBackgroundKey()),
                      resolveColor(config.getOutlineKey()), config.getOutlineWidth(), 0.0f);

    g.setFont(getDrawnFont());
    g.setColour(resolveColor(config.getValueDisplayKey()));
    g.drawText(getDrawnText(), getTextBox(), getTextJustification());

    // Last, so the excursion track sits over the field rather than under its fill.
    paintModulation(g);
}

void TextLabelDraggableComponent::resized()
{
}

std::unique_ptr<juce::AccessibilityHandler> TextLabelDraggableComponent::createAccessibilityHandler()
{
    return std::make_unique<ParameterAccessibilityHandler>(*this, parameter);
}

juce::String TextLabelDraggableComponent::getDrawnText() const
{
    // Asked of the parameter rather than formatted here: it is the only thing that knows how many
    // decimals it stores and what unit it is in, and it is what the host's automation lane reads
    // too. Formatting locally is how the same value ends up printed two different ways.
    const juce::String value = parameter.getTextForValue(parameter.getValue(), 0);
    const juce::String unit = parameter.getFieldLabel();

    return unit.isEmpty() ? value : value + " " + unit;
}

juce::Font TextLabelDraggableComponent::getDrawnFont() const
{
    return FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight()));
}

juce::Rectangle<int> TextLabelDraggableComponent::getTextBox() const
{
    return getContentBounds();
}

juce::Rectangle<int> TextLabelDraggableComponent::getOutlineBox() const
{
    return getBorderBounds();
}

float TextLabelDraggableComponent::getOutlineThickness() const
{
    return config.getOutlineWidth();
}

juce::Justification TextLabelDraggableComponent::getTextJustification() const
{
    return juce::Justification::centred;
}
