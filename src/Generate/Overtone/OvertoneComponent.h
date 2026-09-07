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

    **It draws exactly one thing of its own: the generator's exit arrow**, carrying the signal out of
    the chain's locked slot and up into the tuning column. The chain strip drew that up-turn itself
    until 2026-09-06. It moved here for two reasons. The arrow is STATIC -- it never dims and nothing
    in the chain alters it -- so it did not belong among the strip's two occupancy colours; and it
    spans two siblings, which only their parent can place.

    **Everything it draws by hand is measured in scaled pixels.** It flexes on both axes, so
    layoutRow() gives it no transform -- correctly, since only the marks it paints itself need the
    step. It therefore reads the step and multiplies, exactly as layoutRow() does for a fixed-size
    child. See scaleStep().

    **The arrow lives entirely above the divider line, and is allowed to vanish.** It ran down into a
    band the locked slot reserved for it for one day, and that read as a line entering a box rather
    than a signal leaving one. It now stops a gap short of the divider and starts a gap below the
    tuning column's last unit, so it occupies that column's slack and nothing else. At the minimum
    window height there is no slack, and it is simply not drawn -- the arrow is the first element to
    go, which is the accepted price of never letting it cross into the chain.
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

    /**
        Draws the exit arrow, over both children it spans.

        paintOverChildren() rather than paint(): the arrow sits inside the tuning panel's bounds, and
        that panel fills its own background -- anything drawn beneath it would be covered. It was the
        locked slot's background that covered it until 2026-09-07; the component changed, the reason
        did not.
    */
    void paintOverChildren (juce::Graphics&) override;

    void resized() override;

    /**
        The arrow's rectangle in this component's coordinates: the tuning column's slack, less one
        gap at each end.

        In SCALED pixels. Every authored number the arrow is built from -- the two gaps, the head
        length and the spread -- is multiplied by the editor-wide step, because this component
        carries no transform to do it for them. The minimum-length rule scales with them, so
        "shorter than a head plus an equal stem" stays the same statement at every step rather than
        becoming stricter as the window shrinks.

        EMPTY whenever that slack is too short to hold a head plus an equal stem, which includes the
        minimum window height -- callers must handle an empty arrow as a normal outcome rather than
        as a failure.

        The full extent of what is drawn, arrowhead spread included, so "the arrow covers no control"
        is a rectangle intersection rather than a guess about stroke width.

        Public, and a function rather than something inlined into the painting, so the geometry can
        be asserted without rendering -- the same reason the chain strip's own division is a pure
        static.

        Empty before the component has been given bounds, and empty if the strip has not built its
        locked slot.
    */
    [[nodiscard]] juce::Rectangle<int> getExitArrowBounds() const;

private:
    /**
        The editor-wide scale the marks this component draws by hand are measured in.

        This component carries no transform of its own -- it flexes on both axes, so layoutRow()
        gives it none -- which means its authored pixel numbers are the only thing in its painting
        that would not shrink with the editor. Read here rather than at each use site so the arrow's
        four numbers cannot end up measured in two different scales.

        Message-thread only, like every other reader of the global step: it is written during the
        editor's own resize pass with no lock.
    */
    [[nodiscard]] float scaleStep() const;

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
