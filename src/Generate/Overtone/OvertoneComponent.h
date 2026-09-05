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
#include "Core/Analysis/AudioTap.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"

#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Units/EffectsStripComponent.h"
#include "Units/HarmonicEditor.h"
#include "Graphics/Units/OutputSectionComponent.h"
#include "Units/WaveformDisplayComponent.h"
#include "TuningPanelComponent.h"
#include "OvertoneConfig.h"

//==============================================================================
/**
    The additive generator's top-level panel: it owns the generator's five blocks and positions
    them as two rows.

    The upper row is the base tone -- tuning, harmonic editor, waveform display, output module --
    and the lower one is the harmonic-effects chain. The split between them is the only proportion
    this class decides, and it comes from its own config; everything horizontal is resolved by
    layoutRow() from what each child declares about itself.

    It positions blocks and lays out no controls of its own -- every child lays out its own
    interior. That division is why this class stays short; before the blocks were extracted it
    held 512 sliders directly.

    The lower row is given whatever the upper one did not take, rather than a size of its own. The
    chain strip flexes on both axes and derives its slots from the width it is handed, so a second
    number here would be a second owner of the same space.
*/
class OvertoneComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, and builds all four
        children.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        OvertoneConfig::getPanelKey() rather than being a second constructor argument.

        `registry`, `domainState`, `watcher`, `outputTap` and the config are all held by reference
        and must outlive this component; the four are handed to the children that need them. Throws
        if `key` was never registered.

        The tap is passed straight through to the waveform display and is not read here. This class
        positions blocks; it does not measure anything.
    */
    OvertoneComponent(ConfigKeys::OvertoneType key, ParameterRegistry& registry,
                      DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                      const AudioTap& outputTap,
                      FloatingLayerComponent* floatingLayer = nullptr);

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
    const AudioTap& outputTap;

    const OvertoneConfig& config;

    std::unique_ptr<HarmonicEditor> harmonicEditor;
    std::unique_ptr<TuningPanelComponent> tuningPanel;

    // The row's second flexible member, and the last placeholder to become real (2026-08-28). It
    // keeps the both-axes-flex shape the placeholder declared, so it still splits the row's
    // remainder evenly with the harmonic editor and layoutRow()'s fixed/flexible mix is unchanged.
    std::unique_ptr<WaveformDisplayComponent> waveformDisplay;

    // The row's fixed-width member. It declares that width through its own PanelConfig, exactly as
    // the placeholder before it did, so the row's shape did not change when it became real.
    std::unique_ptr<OutputSectionComponent> outputSection;

    // The whole of the lower row, and the only child not laid out by layoutRow(): it takes the
    // remainder directly, because there is nothing beside it to share a row with.
    std::unique_ptr<EffectsStripComponent> effectsStrip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OvertoneComponent)
};
