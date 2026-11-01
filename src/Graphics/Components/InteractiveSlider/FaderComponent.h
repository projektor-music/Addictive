/*
  ==============================================================================

    FaderComponent.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <memory>
#include <optional>

#include "Core/Parameters/ApvtsEditableParameter.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/FaderConfig.h"

#include "Graphics/Components/BaseInteractiveSliderComponent.h"
#include "Graphics/Components/InteractiveSlider/ParameterDragGesture.h"
#include "Graphics/Components/ParameterEditable.h"

#include "Modulation/Modulatable.h"

//==============================================================================
/**
    A vertical control on a track, with KnobComponent's gestures and modulation band.

    The inherited juce::Slider's own value stays inert, as on the knob; a drag moves the thumb one
    pixel per pixel, so the pointer stays on it. Message thread.
*/
class FaderComponent  : public BaseInteractiveSliderComponent,
                        public ParameterEditable,
                        public Modulatable,
                        private EditableParameter::Listener
{
public:
    /** Binds a host parameter through an owned adapter. Throws if `key` was never registered. */
    FaderComponent(ConfigKeys::FaderType key, juce::RangedAudioParameter& parameter);

    /** Binds any editable value; `parameter` must outlive this. Throws if `key` was never registered. */
    FaderComponent(ConfigKeys::FaderType key, EditableParameter& parameter);

    /** Takes down any popup and stops listening. */
    ~FaderComponent() override;

    /** This widget, so the popup can be positioned over it. */
    [[nodiscard]] juce::Component* asEditableComponent() override { return this; }

    /** This widget, so the modulation overlay can be measured over it. @see Modulatable */
    [[nodiscard]] juce::Component* asModulatableComponent() override { return this; }

    [[nodiscard]] EditableParameter* getEditableParameter() override { return &parameter; }

    /** Always null: a fader's value is never a duration. */
    [[nodiscard]] const TempoSource* getEditableTempo() const override { return nullptr; }

    /** This fader's fixed width, forwarded straight from its config. */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /** This fader's margin and padding keys, forwarded straight from its config. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** The thumb's centre Y for normalised `proportion`, inside the content box. */
    [[nodiscard]] float thumbCentreFor(float proportion) const noexcept;

    /** Raises the popup on a right-click, or tracks the press; a value gesture starts only on the first drag. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Closes whatever gesture a drag opened. */
    void mouseUp(const juce::MouseEvent& e) override;

    /** Applies a vertical drag to the value, or to a modulation depth when one owns the press. */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Resets the value to its default, as one complete host gesture. */
    void mouseDoubleClick(const juce::MouseEvent&) override;

    /** A slider reading and writing this fader's value. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Moves the value one key step, as one host gesture. */
    bool adjust(int dx, int dy, bool fine) override;

    /** Moves a modulation depth on this fader by one key step. @see Modulatable::nudgeModulationDepth */
    bool adjustModulation(int steps, bool fine) override;

    /** Whether a modulator is armed on this control. @see Modulatable::isArmedForModulation */
    [[nodiscard]] bool isModulationArmed() const override { return isArmedForModulation(); }

    /** Raises the parameter popup, since a parameter has no click action of its own. */
    bool activate() override { return raiseParameterPopup(); }

    /** Raises the parameter popup, as a right click does. */
    bool activateAlternative() override { return raiseParameterPopup(); }

    void paint(juce::Graphics& g) override;

protected:
    /** An accent band along the track from the base to the reach, with a white square at the live value. */
    void paintModulationOverlay(juce::Graphics& g, juce::Colour accent, juce::Colour marker,
                                float fromNorm, float toNorm, float liveNorm) override;

private:
    /** Settings shared by both constructors. */
    void initialise();

    /** Repaints so the thumb follows a change made anywhere other than this widget. */
    void editableValueChanged() override;

    /** The track's box, centred across the content box and spanning its height. */
    [[nodiscard]] juce::Rectangle<float> trackBounds() const;

    /** Pixels of thumb travel, which is what makes a drag follow the pointer. */
    [[nodiscard]] int travelPixels() const;

    const FaderConfig& config;

    // Null when the caller owns the editable. Declared before `parameter`, which refers to it.
    std::unique_ptr<ApvtsEditableParameter> ownedAdapter;

    EditableParameter& parameter;

    ParameterDragGesture valueGesture;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FaderComponent)
};
