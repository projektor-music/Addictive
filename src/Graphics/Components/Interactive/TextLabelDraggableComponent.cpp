/*
  ==============================================================================

    TextLabelDraggableComponent.cpp
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelDraggableComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

TextLabelDraggableComponent::TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter,
                                                         const TempoSource* tempo)
    : config(ConfigFactory::getInstance().getTextLabelDraggableConfig(key)), parameter(parameter),
      editable(parameter), tempo(tempo)
{
    // The base's four mouse handlers are final, so the right-click raise hangs off its own callback
    // rather than an override -- which is the escape hatch that base documents for exactly this.
    onMouseDown = [this](const juce::MouseEvent& e) { handleParameterPopupClick(e); };

    // The base fires onClick from its own final mouseUp, so this doubles as the gesture-end hook.
    // It fires on EVERY mouse-up though, including one with no drag in between, so the guard below
    // is what keeps the begin/end calls matched -- without it a plain click ends a gesture that
    // mouseDrag() never began, which JUCE asserts on in debug builds.
    //
    // `dragging` is the only thing that can distinguish the two cases here: onClick is a plain
    // callback with no MouseEvent to inspect.
    onClick = [this]
    {
        if (!dragging)
            return;

        this->parameter.endChangeGesture();
        dragging = false;

        if (dragSource)
        {
            dragSource->enableUnboundedMouseMovement(false);
            dragSource.reset();
        }
    };

    // paint() already reads the parameter fresh every time, so following an external change is
    // purely a matter of being told to repaint. Listening on the parameter itself rather than on
    // the APVTS is what keeps this class free of any ParameterRegistry dependency -- it stays a
    // Graphics/ widget that happens to be bound to a parameter, not a plugin-specific component.
    parameter.addListener(this);
}

TextLabelDraggableComponent::~TextLabelDraggableComponent()
{
    // Before `editable` goes, since the popup holds a reference to it -- see the destructor's doc.
    dismissParameterPopup();

    parameter.removeListener(this);
}

void TextLabelDraggableComponent::parameterValueChanged(int, float)
{
    // Called on whichever thread changed the parameter -- the audio thread for host automation --
    // so the repaint has to be handed to the message thread. The SafePointer matters because the
    // queued lambda can outlive this component: removeListener() in the destructor stops any
    // further calls, but cannot recall one already in the queue.
    juce::Component::SafePointer<TextLabelDraggableComponent> safeThis(this);
    juce::MessageManager::callAsync([safeThis]
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void TextLabelDraggableComponent::parameterGestureChanged(int, bool)
{
}

void TextLabelDraggableComponent::mouseDrag(const juce::MouseEvent& e)
{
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

    // A right-button drag belongs to the popup gesture, not to this one. Without this an
    // unnoticed pixel of movement while right-clicking would move the value as well as opening the
    // popup over it.
    if (e.mods.isPopupMenu())
        return;

    // Read live rather than from e.mods, so pressing or releasing Ctrl part-way through a drag takes
    // effect immediately. Sensitivity is value-per-pixel, so dividing it slows the drag down.
    const bool ctrlDown = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float sensitivity = ctrlDown ? config.getSensitivity() / static_cast<float>(Constants::ctrlFineDragRatio)
                                        : config.getSensitivity();

    // Screen Y grows downward, so this subtraction is what makes dragging up increase the value.
    // Measured against the mouse-down point rather than the previous event, so the value depends
    // only on where the pointer is now -- no accumulated drift, and no need to store a last
    // position.
    float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y);
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy * sensitivity);
    parameter.setValueNotifyingHost(newValue);
    repaint();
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
    g.setColour(resolveColor(config.getBackgroundKey()));
    g.fillRect(border);

    auto font = FontManager::getInstance().get(config.getFont());
    g.setFont(font.withHeight(resolveTextHeight(config.getTextHeight())));

    // Asked of the parameter rather than formatted here: it is the only thing that knows how many
    // decimals it stores and what unit it is in, and it is what the host's automation lane reads
    // too. Formatting locally is how the same value ends up printed two different ways.
    g.setColour(resolveColor(config.getValueDisplayKey()));
    const juce::String value = parameter.getText(parameter.getValue(), 0);
    const juce::String unit = parameter.getLabel();
    g.drawText(unit.isEmpty() ? value : value + " " + unit, getContentBounds(), juce::Justification::centred);

    // drawRect contains its stroke inside the rectangle it is given, unlike drawRoundedRectangle,
    // so the outline sits wholly within the border box and none of it bleeds into the margin.
    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRect(border, static_cast<int>(config.getOutlineWidth()));
}

void TextLabelDraggableComponent::resized()
{
}
