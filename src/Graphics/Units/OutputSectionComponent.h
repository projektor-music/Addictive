/*
  ==============================================================================

    OutputSectionComponent.h
    Created: 27 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"

#include "Modulation/ModulationUiState.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Graphics/Configs/Units/OutputSectionConfig.h"

//==============================================================================
/**
    The per-oscillator output module: the generator's level control, plus its mute and invert
    toggles.

    Everything an oscillator's signal passes through on its way out, and nothing else. It owns no
    routing control and no routing readout, deliberately: routing stays editable only in the Mixer
    tab, and a second editor of one piece of state is exactly what the plugin's design avoids. Pan
    is absent for a different reason -- the oscillator front-end is mono and the stereo architecture
    is still open, so there is nothing yet for a pan control to mean.

    It is the fourth member of the generator row and keeps the shape the placeholder it replaced
    presented: a FIXED WIDTH and a FLEXING HEIGHT. Both come from the PanelConfig its own config
    names, which PanelComponent already forwards -- so this class deliberately does NOT override
    getFixedWidth()/getFixedHeight(). That mix of fixed and flexible members is what exercises
    layoutRow()'s hard cases, and it has already caught layout bugs a uniform row could not.

    Layout: the descriptor label, the knob and the level readout are one group, centred vertically,
    with the two toggles sharing one row pinned to the bottom edge. Every row height is authored in
    pixels, so the module's slack is a known gap between the group and the toggles rather than
    something the knob silently absorbs.

    Mute and polarity are domain state, not parameters: they are booleans, and the tier rule puts a
    boolean in the modulatable-only tier because it needs threshold/gate semantics once something
    modulates it. So the toggles write through DomainStateRegistry::set() and learn about outside
    changes -- a preset load, most obviously -- by POLLING a version counter through the watcher.
    There is no listener, by design: domain state has no push notification, because marshalling one
    to the message thread would allocate on whatever thread wrote it.

    `registry`, `domainState` and `watcher` are all held by reference and must outlive this
    component.
*/
class OutputSectionComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, builds all five
        children, and binds the two toggles to their domain-state entries.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        OutputSectionConfig::getPanelKey() rather than being a second constructor argument, the same
        way OvertoneComponent does it.

        Both domain-state handles are resolved here and kept, which is what the registry's contract
        asks for: resolve() is message-thread only and is the one function on it that hashes and
        compares a string, so resolving per click or per poll would put that on a path running at
        interaction rate.

        Throws if `key` was never registered. Asserts if the output level parameter or either
        domain-state entry is missing, which is a build-time mistake rather than a runtime one.
    */
    OutputSectionComponent(ConfigKeys::OutputSectionType key,
                           ParameterRegistry& registryReference,
                           DomainStateRegistry& domainStateReference,
                           DomainStateWatcher& watcherReference,
                           ModulationUiState* modulation = nullptr);

    /** Unregisters both watches. Required: the watcher outlives this component. */
    ~OutputSectionComponent() override;

    void resized() override;

    /**
        The module's own padding, overriding the PanelConfig's.

        PanelComponent answers this from the panel config it shares with every other panel, which is
        where a *panel's* padding belongs -- the gap below a header strip. This module's padding is
        its own layout number and lives in OutputSectionConfig beside its row heights, so the
        override is what makes getContentBounds() the band its rows are actually laid out in.

        It was authored from the day this class was written and read by nobody until 2026-09-04,
        which is why the module's controls sat flush against its border.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
    {
        return config.getPaddingKey();
    }

private:
    /**
        Pushes both toggles' visual state back to what the registry currently holds.

        Called from the watcher, and only when an entry's version has actually moved. Writes with
        dontSendNotification and relies on setToggleState() ignoring a value it already holds, so
        the module's own click -- which wrote the value that woke this -- produces no second event.
    */
    void refreshTogglesFromState();

    /**
        `area` narrowed to the module's authored control width, centred horizontally.

        The band the readout and both toggles are laid out in, and the horizontal counterpart of the
        row heights: those decide how much height a control gets, this decides how much width. Never
        widens `area` -- a band wider than the content would push a control under the module's own
        border -- so a narrow module degrades by keeping its controls inside itself.

        @param area  The full-width row to narrow. Its height is passed through untouched.
    */
    [[nodiscard]] juce::Rectangle<int> controlBand(juce::Rectangle<int> area) const;

    const OutputSectionConfig& config;

    /**
        Held so the references outlive the children built from them, and so the toggles have
        somewhere to write and something to be refreshed from.

        `registry` is unread after construction. `domainState` is the toggles' only write path and
        `watcher` their only read path -- there is deliberately no third route to either value.
    */
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    // Resolved once in the constructor and kept for this component's life. Handles cannot be
    // invalidated: the registry's entry set is fixed at its construction.
    DomainStateRegistry::Handle muteHandle;
    DomainStateRegistry::Handle polarityHandle;

    // Declared before the field that binds it, so the adapter outlives the widget listening to it --
    // members are destroyed in reverse declaration order.
    std::unique_ptr<ApvtsEditableParameter> levelEditable;

    std::unique_ptr<TextLabelStaticComponent>   levelLabel;
    std::unique_ptr<KnobComponent>              levelKnob;
    std::unique_ptr<TextLabelDraggableComponent> levelValue;

    // One key styles both; only the label text differs, which is per-instance content.
    std::unique_ptr<ButtonTextComponent> muteToggle;
    std::unique_ptr<ButtonTextComponent> invertToggle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OutputSectionComponent)
};
