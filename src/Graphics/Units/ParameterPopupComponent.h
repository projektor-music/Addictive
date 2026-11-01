/*
  ==============================================================================

    ParameterPopupComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include <optional>

#include "Core/Parameters/EditableParameter.h"
#include "Core/Parameters/ParameterFormats.h"
#include "Core/Timing/TempoSource.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/ParameterPopupConfig.h"

#include "Graphics/Units/ModulationRowComponent.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    The one *everything about this parameter* popup: its name, its value as editable text, and the
    range that value has to fall in.

    Raised by right-click on any parameter control. **The modulator list it was named for arrived
    2026-09-13**, and the value row is at exactly the Y it was at before -- which was the standing
    consequence recorded when right-click was spent on this popup: the list grows the popup
    DOWNWARD, below the three rows that were already there, rather than rearranging them.

    A popup over a control with no modulation, or over one that was never wired, is unchanged in
    every respect: no header, no rows, and the same height it has always had.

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

    It closes on a press outside it, never on one inside it.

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
        @param modulation The editor's modulation state, or **nullptr** for a popup with no
                         modulator list -- which is what a control that was never wired passes, and
                         what the screenshot harness passes. Must outlive this popup.
        @param target    Which value the raising control edits. ModTarget::None lists nothing, and is
                         the default so an unwired raiser needs to say nothing at all.
    */
    ParameterPopupComponent(ConfigKeys::ParameterPopupType key,
                            EditableParameter& parameter,
                            const TempoSource* tempo,
                            ModulationUiState* modulation = nullptr,
                            ModTarget target = ModTarget::None);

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

    /** Called after a typed value lands, since the write never echoes to a listener on the same editable. */
    std::function<void()> onCommitted;

    /** Whether a press on `pressed` lands in a parameter popup or any of its children, a popup raised from inside one included; false for nullptr. */
    [[nodiscard]] static bool isInsideAnyPopup(const juce::Component* pressed) noexcept;

    /** Starts watching for outside presses once parented, a message-loop turn later so the opening press is not one, and stops when unparented. */
    void parentHierarchyChanged() override;

    /** This popup's fixed width, forwarded straight from its config. */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /**
        The config's height plus whatever the modulator list needs.

        The one axis that is NOT simply forwarded, and the reason is the promise made when
        right-click was spent here: the three original rows keep their pixel heights, so the list
        can only be paid for by the popup getting taller.
    */
    [[nodiscard]] std::optional<int> getFixedHeight() const override;

    /** How many modulator rows the popup is currently showing. Zero on an unmodulated target. */
    [[nodiscard]] int getModulationRowCount() const noexcept { return (int) modulationRows.size(); }

    /**
        The bounds the value row occupies, for a test asserting it did not move.

        Exposed because "the value row is where it always was" is the one property this whole
        section was designed around, and it is not observable from outside any other way.
    */
    [[nodiscard]] juce::Rectangle<int> getValueRowBounds() const;

    /**
        Opens as a level to step into rather than straight into typing: the value field waits for
        Enter, Escape closes the popup, and focus leaving the popup closes it. Call before the popup
        is added to a parent.
    */
    void setKeyboardMode(bool shouldUseKeyboard);

    /** Escape closes the popup in keyboard mode; every other key is declined. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** Closes the popup in keyboard mode once focus has left it. */
    void focusOfChildComponentChanged(FocusChangeType cause) override;

    /** Closes the popup in keyboard mode once focus has left it. */
    void focusLost(FocusChangeType cause) override;

    /** This popup's margin and padding keys, forwarded straight from its config. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** Fills the popup's background and draws its border. */
    void paint(juce::Graphics& g) override;

    /** Stacks the three rows within the content box. */
    void resized() override;

private:
    /** Commits and dismisses the popup when a press lands outside every parameter popup. */
    class OutsideClickWatcher  : private juce::MouseListener
    {
    public:
        /** Stores `owner` by reference; the watcher is its member, so it cannot outlive it. */
        explicit OutsideClickWatcher(ParameterPopupComponent& owner);

        /** Stops listening if still active, so no global listener outlives this object. */
        ~OutsideClickWatcher() override;

        /** Begins listening to every press on the desktop. Idempotent. */
        void start();

        /** Stops listening. Idempotent. */
        void stop();

    private:
        void mouseDown(const juce::MouseEvent& event) override;

        ParameterPopupComponent& owner;
        bool listening = false;

        JUCE_DECLARE_NON_COPYABLE(OutsideClickWatcher)
    };

    /** Fires onDismiss in keyboard mode when nothing in the popup holds focus. */
    void dismissIfFocusLeft();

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

    /**
        Rebuilds the row list from the router, and resizes the popup if the count changed.

        Rebuilt wholesale rather than refreshed in place: a row addresses its assignment's entry
        ELEMENT, and a removal shuffles every index above it -- so the only safe refresh is one that
        throws every row away.
    */
    void rebuildModulationRows();

    /** How tall the list is, header included. Zero when there are no assignments. */
    [[nodiscard]] int getModulationListHeight() const;

    const ParameterPopupConfig& config;
    EditableParameter& parameter;
    const TempoSource* tempo;

    std::unique_ptr<TextLabelStaticComponent> nameLabel;
    std::unique_ptr<TextEntryComponent> valueField;
    std::unique_ptr<TextLabelStaticComponent> rangeLabel;

    // Null on a popup raised from a control that was never wired, which is what makes the list
    // absent rather than empty.
    ModulationUiState* modulation = nullptr;

    ModTarget target = ModTarget::None;

    bool keyboardMode = false;

    // Hidden entirely when there are no rows, so an unmodulated control's popup looks exactly as it
    // did before this section existed.
    std::unique_ptr<TextLabelStaticComponent> modulationHeader;

    std::vector<std::unique_ptr<ModulationRowComponent>> modulationRows;

    OutsideClickWatcher outsideClickWatcher { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParameterPopupComponent)
};
