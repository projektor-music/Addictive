/*
  ==============================================================================

    ParameterPopupComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <optional>

#include "Core/Parameters/ParameterFormats.h"
#include "Core/Timing/TempoSource.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/ParameterPopupConfig.h"

//==============================================================================
/**
    The one *everything about this parameter* popup: its name, its value as editable text, and the
    range that value has to fall in.

    Raised by right-click on any parameter control. It is the first slice of a surface that will
    later hold that parameter's full modulator list, which is why it is named for the parameter
    rather than for typing -- the name stays correct once the rest moves in.

    Its subject is exactly one parameter. Every control that can raise it binds one, which is what
    makes that true rather than a simplification: the envelope graph, whose DecayEnd handle drives
    two parameters at once, is deliberately not a raising surface.

    Threading: message thread only, except parameterValueChanged(), which JUCE may call from the
    audio thread and which therefore hops rather than touching the UI directly.

    Ownership & lifetime: created on demand and destroyed on dismissal, holding no state between
    raises. `parameter` is held by reference and must outlive the popup -- which it does trivially,
    since the popup lives for one interaction and parameters live for the plugin instance.

    Constructible standalone from (key, parameter) and renderable without being parented. That is a
    hard requirement rather than a convenience: the screenshot harness builds every component in
    isolation, so a popup that could only exist through the raise path would be untestable.
*/
class ParameterPopupComponent  : public BaseComponent,
                                 private juce::AudioProcessorParameter::Listener
{
public:
    /**
        Resolves `key`'s config and builds the three rows for `parameter`.

        Both `config` and `parameter` are held by reference for this object's lifetime. Throws if
        `key` was never registered. Registers as a listener on `parameter`, so the field follows a
        change made by the host or by the control underneath while the popup is open.

        @param key       Which popup style to resolve.
        @param parameter The parameter this popup is about.
        @param tempo     Read at commit time, so a typed note value resolves against the host's
                         tempo. **May be null**, in which case note values resolve against
                         TempoSource::fallbackBpm -- which is what a raiser with no route to a tempo
                         source passes, and what the screenshot harness passes. Held as a pointer and
                         must outlive this popup.
    */
    ParameterPopupComponent(ConfigKeys::ParameterPopupType key,
                            juce::RangedAudioParameter& parameter,
                            const TempoSource* tempo);

    /** Deregisters from `parameter`; required, since the parameter outlives this popup. */
    ~ParameterPopupComponent() override;

    /**
        Called when the popup has decided it is finished and should be taken away.

        Mirrors the dismissal shape the menu list already uses: the popup never removes or deletes
        itself, it says so and lets whoever created it act. Assigned by the raiser.

        **Do not destroy the popup synchronously from inside this callback** -- it fires from the
        popup's own handlers, so the object is still executing. Hop through
        juce::MessageManager::callAsync().
    */
    std::function<void()> onDismiss;

    /** This popup's fixed size per axis, forwarded straight from its config. */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** This popup's margin and padding keys, forwarded straight from its config. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** Fills the popup's background and draws its border. */
    void paint(juce::Graphics& g) override;

    /** Stacks the three rows within the content box. */
    void resized() override;

private:
    /**
        Reads the field, and either commits the value or refuses and stays open.

        Returns whether the text was accepted. A refusal deliberately leaves the text exactly as
        typed: blanking it or reverting it would take away the only evidence the user has that the
        input did not land.
    */
    bool commit();

    /** Seeds the field with the parameter's current text, as the parameter itself formats it. */
    void refreshFromParameter();

    /**
        The unit this parameter's values are expressed in, inferred from what it prints.

        The parameter owns its unit as a display string rather than as a ParameterFormats::Unit, so
        recovering the enum means matching that string back. Falls back to Normalised, which is the
        unitless case and also what an unrecognised suffix should behave as -- a plain number.
    */
    [[nodiscard]] ParameterFormats::Unit resolveUnit() const;

    /**
        Repaints the field when the parameter changes underneath the popup.

        Called by JUCE on **whatever thread changed the parameter**, including the audio thread, so
        it hops to the message thread rather than touching the field directly.
    */
    void parameterValueChanged(int parameterIndex, float newValue) override;

    /** Required by the interface; this popup draws no gesture state, so there is nothing to do. */
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;

    const ParameterPopupConfig& config;
    juce::RangedAudioParameter& parameter;
    const TempoSource* tempo;

    std::unique_ptr<TextLabelStaticComponent> nameLabel;
    std::unique_ptr<TextEntryComponent> valueField;
    std::unique_ptr<TextLabelStaticComponent> unitLabel;
    std::unique_ptr<TextLabelStaticComponent> rangeLabel;

    // True while commit() is writing the parameter, so the listener callback it triggers does not
    // overwrite the text the user is still looking at. Without it, committing a clamped value would
    // reseed the field mid-dismissal.
    bool committing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParameterPopupComponent)
};
