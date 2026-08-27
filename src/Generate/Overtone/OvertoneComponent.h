/*
  ==============================================================================

    OvertoneComponent.h
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"

#include "Units/HarmonicEditor.h"
#include "Units/OutputSectionComponent.h"
#include "TuningPanelComponent.h"
#include "OvertoneConfig.h"

//==============================================================================
/**
    The additive generator's top-level panel: it owns the generator's four blocks and positions
    them as one row.

    It positions blocks and lays out no controls of its own -- every child lays out its own
    interior. That division is why this class stays short; before the blocks were extracted it
    held 512 sliders directly.

    Row proportions are not computed here. Each child declares its own per-axis fixed size or
    lack of one, and layoutRow() resolves the row from that, so changing the proportions is a
    config edit rather than a code edit. The one split this class does own -- how much vertical
    space the editor row takes -- comes from its own config too.
*/
class OvertoneComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, and builds all four
        children.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        OvertoneConfig::getPanelKey() rather than being a second constructor argument.

        `registry`, `domainState`, `watcher` and the config are all held by reference and must
        outlive this component; the three are handed to the children that need them. Throws if
        `key` was never registered.
    */
    OvertoneComponent(ConfigKeys::OvertoneType key, ParameterRegistry& registry,
                      DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    /**
        Held only so the references outlive the children they were handed to at construction;
        nothing reads them afterwards. Expose one through a getter rather than making it public
        again if a later consumer needs it.
    */
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    const OvertoneConfig& config;

    std::unique_ptr<HarmonicEditor> harmonicEditor;
    std::unique_ptr<TuningPanelComponent> tuningPanel;

    /**
        An outline-only placeholder with no content, standing in for the wavecycle display.

        It is throwaway, but keep it until the real widget exists rather than shrinking the row to
        three members: a four-member row with a mix of fixed and flexible children is what
        exercises layoutRow()'s hard cases, and it has already caught two layout bugs that a
        two-member row could not have surfaced. Its fixed-width counterpart became real on
        2026-08-27; this one is the last of the pair.
    */
    std::unique_ptr<PanelComponent> waveformDisplayPanel;

    // The row's fixed-width member. It declares that width through its own PanelConfig, exactly as
    // the placeholder before it did, so the row's shape did not change when it became real.
    std::unique_ptr<OutputSectionComponent> outputSection;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OvertoneComponent)
};
