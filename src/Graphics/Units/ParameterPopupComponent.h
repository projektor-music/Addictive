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

#include "Core/Parameters/EditableParameter.h"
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

    **It edits an EditableParameter, not a juce::RangedAudioParameter.** The popup only ever needed
    nine value operations and a subscription, and naming that set as an interface is what lets one
    popup serve both host parameters and bulk state -- the harmonic arrays have no automation lane
    and cannot be host parameters at all.

    Threading: message thread only. The editable promises its listeners the message thread, so the
    hop off the audio thread that host automation arrives on lives in the adapter rather than here.

    Ownership & lifetime: created on demand and destroyed on dismissal, holding no state between
    raises. `parameter` is held by reference and must outlive the popup -- which is why a widget that
    owns its own editable dismisses the popup before that member is destroyed.

    Constructible standalone from (key, editable) and renderable without being parented. That is a
    hard requirement rather than a convenience: the screenshot harness builds every component in
    isolation, so a popup that could only exist through the raise path would be untestable.
*/
class ParameterPopupComponent  : public BaseComponent,
                                 private EditableParameter::Listener
{
public:
    /**
        Resolves `key`'s config and builds the three rows for `parameter`.

        Both `config` and `parameter` are held by reference for this object's lifetime. Throws if
        `key` was never registered. Registers as a listener on `parameter`, so the field follows a
        change made by the host or by the control underneath while the popup is open.

        @param key       Which popup style to resolve.
        @param parameter The value this popup is about.
        @param tempo     Read at commit time, so a typed note value resolves against the host's
                         tempo. **May be null**, in which case note values resolve against
                         TempoSource::fallbackBpm -- which is what a raiser with no route to a tempo
                         source passes, and what the screenshot harness passes. Held as a pointer and
                         must outlive this popup.
    */
    ParameterPopupComponent(ConfigKeys::ParameterPopupType key,
                            EditableParameter& parameter,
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
        Reseeds the field when the value changes underneath the popup.

        Message thread, guaranteed by the editable. The popup's own commit does not arrive here: an
        editable does not call its own listeners back for a write made through it, which is what
        keeps the text the user typed from being replaced mid-dismissal.
    */
    void editableValueChanged() override;

    const ParameterPopupConfig& config;
    EditableParameter& parameter;
    const TempoSource* tempo;

    std::unique_ptr<TextLabelStaticComponent> nameLabel;
    std::unique_ptr<TextEntryComponent> valueField;
    std::unique_ptr<TextLabelStaticComponent> unitLabel;
    std::unique_ptr<TextLabelStaticComponent> rangeLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParameterPopupComponent)
};
