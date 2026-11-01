/*
  ==============================================================================

    FaderComponent.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "FaderComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/NavigationAccessibility.h"
#include "Graphics/Navigation/NavigationStep.h"

//==============================================================================

FaderComponent::FaderComponent(ConfigKeys::FaderType key, juce::RangedAudioParameter& hostParameter)
    : config(ConfigFactory::getInstance().getFaderConfig(key)),
      ownedAdapter(std::make_unique<ApvtsEditableParameter>(hostParameter)),
      parameter(*ownedAdapter), valueGesture(parameter)
{
    initialise();
}

FaderComponent::FaderComponent(ConfigKeys::FaderType key, EditableParameter& parameter)
    : config(ConfigFactory::getInstance().getFaderConfig(key)), parameter(parameter), valueGesture(parameter)
{
    initialise();
}

void FaderComponent::initialise()
{
    // Cosmetic and inert, as on the knob: nothing reads the inherited value.
    setSliderStyle(juce::Slider::LinearBarVertical);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    setSliderSnapsToMousePosition(false);
    setVelocityBasedMode(false);

    parameter.addChangeListener(this);
}

FaderComponent::~FaderComponent()
{
    // Before `ownedAdapter` goes, since the popup holds a reference to it.
    dismissParameterPopup();

    parameter.removeChangeListener(this);
}

void FaderComponent::editableValueChanged()
{
    repaint();
}

float FaderComponent::thumbCentreFor(const float proportion) const noexcept
{
    const auto content = getContentBounds().toFloat();
    const float halfThumb = (float) config.getThumbHeight() * 0.5f;

    const float highest = content.getY() + halfThumb;
    const float lowest = content.getBottom() - halfThumb;

    return lowest + proportion * (highest - lowest);
}

juce::Rectangle<float> FaderComponent::trackBounds() const
{
    return getContentBounds().toFloat().withSizeKeepingCentre((float) config.getTrackWidth(),
                                                              (float) getContentBounds().getHeight());
}

int FaderComponent::travelPixels() const
{
    return juce::jmax(1, getContentBounds().getHeight() - config.getThumbHeight());
}

void FaderComponent::mouseDown(const juce::MouseEvent& e)
{
    if (handleParameterPopupClick(e))
        return;

    handleModulationMouseDown(e);

    BaseInteractiveSliderComponent::mouseDown(e);
}

void FaderComponent::mouseUp(const juce::MouseEvent& e)
{
    BaseInteractiveSliderComponent::mouseUp(e);

    handleModulationMouseUp();

    valueGesture.release();
}

void FaderComponent::mouseDrag(const juce::MouseEvent& e)
{
    // Never chains to juce::Slider::mouseDrag, which is what keeps the inherited value inert.
    if (e.mods.isPopupMenu() || handleModulationMouseDrag(e))
        return;

    valueGesture.drag(e, travelPixels());
    repaint();
}

void FaderComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    valueGesture.resetToDefault();
    repaint();
}

bool FaderComponent::adjust(const int dx, const int dy, const bool fine)
{
    const int steps = dx + dy;

    if (steps == 0)
        return false;

    const bool moved = valueGesture.step(steps, fine, travelPixels());
    repaint();
    return moved;
}

bool FaderComponent::adjustModulation(const int steps, const bool fine)
{
    return nudgeModulationDepth(steps, NavigationStep::pixels(fine));
}

void FaderComponent::paint(juce::Graphics& g)
{
    const auto content = getContentBounds().toFloat();
    const auto track = trackBounds();

    g.setColour(resolveColor(config.getTrackKey()));
    g.fillRect(track);

    const float centre = thumbCentreFor(juce::jlimit(0.0f, 1.0f, parameter.getValue()));

    g.setColour(resolveColor(config.getFillKey()));
    g.fillRect(track.withTop(centre));

    const auto thumb = content.withHeight((float) config.getThumbHeight())
                              .withY(centre - (float) config.getThumbHeight() * 0.5f);

    g.setColour(resolveColor(config.getThumbKey()));
    g.fillRect(thumb);

    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRect(thumb, 1.0f);

    // Last, so the band and its marker sit over the thumb rather than under it.
    paintModulation(g);
}

void FaderComponent::paintModulationOverlay(juce::Graphics& g, const juce::Colour accent, const juce::Colour marker,
                                            const float fromNorm, const float toNorm, const float liveNorm)
{
    const auto track = trackBounds();

    const float fromY = thumbCentreFor(fromNorm);
    const float toY = thumbCentreFor(toNorm);

    g.setColour(accent.withAlpha(Modulatable::bandOpacity));
    g.fillRect(track.withTop(juce::jmin(fromY, toY)).withBottom(juce::jmax(fromY, toY)));

    g.setColour(marker);
    g.fillRect(track.withHeight(track.getWidth()).withCentre({ track.getCentreX(), thumbCentreFor(liveNorm) }));
}

std::unique_ptr<juce::AccessibilityHandler> FaderComponent::createAccessibilityHandler()
{
    return std::make_unique<ParameterAccessibilityHandler>(*this, parameter);
}
