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

#include "Modulation/ModulationUiState.h"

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

    **It draws two things of its own, and both exist because they span siblings.** The first is the
    rule between the two rows. It used to be whatever bottom outlines the top row's four panels
    happened to draw, and only two of them draw one -- the tuning panel's outline colour is
    transparent and the harmonic editor is not a panel at all -- so the line ran across the right
    two-thirds and stopped exactly above the locked slot, which is the one place it was load-bearing:
    that slot's own top outline is clipped away and this rule is its visible top edge. One owner and
    one rectangle now, drawn across the full width including where a panel already draws its own edge
    -- overdrawing there is idempotent, and drawing only the missing segments would put the line's
    continuity at the mercy of four panels' colour keys.

    **The second is the generator's exit arrow**, carrying the signal out of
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
class OvertoneComponent  : public PanelComponent,
                           private juce::Timer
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

        @param generator which generator this shows, 0-based.
    */
    OvertoneComponent(int generator, ConfigKeys::OvertoneType key, ParameterRegistry& registry,
                      DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                      const AudioTap& outputTap,
                      FloatingLayerComponent* floatingLayer = nullptr,
                      ModulationUiState* modulation = nullptr);

    /** The output node's centre in this component's space: inside the right edge, level with the output module. */
    [[nodiscard]] juce::Point<float> getOutputNodeCentre(int nodeSize) const;

    /** Called on Ctrl+L, which starts routing this generator from the keyboard. */
    std::function<void()> onArmCable;

    bool keyPressed(const juce::KeyPress& key) override;

    /** Stops the timer. Required: juce::Timer must not outlive the object it calls back into. */
    ~OvertoneComponent() override;

    void paint (juce::Graphics&) override;

    /**
        Draws the row divider and then the exit arrow, over the children both span.

        paintOverChildren() rather than paint(): both marks cross siblings that fill their own
        backgrounds, so anything drawn beneath them would be covered silently. It was the locked
        slot's background that covered the arrow until 2026-09-07; the component changed, the reason
        did not.

        The divider goes first. The arrow stops a gap short of that row and the two never touch, but
        the divider is the surface and the arrow is the mark on it, so it is drawn in that order.
    */
    void paintOverChildren (juce::Graphics&) override;

    void resized() override;

    /**
        The arrow's rectangle in this component's coordinates: the tuning column's slack, less one
        gap at each end.

        In SCALED pixels, and in THIS component's coordinate space throughout. Every authored number
        the arrow is built from -- the two gaps, the head length and the spread -- is multiplied by
        the editor-wide step, because this component carries no transform to do it for them; and the
        tuning column's content bottom is converted out of that panel's own space rather than added
        to its position, since a transformed panel reports the two in different scales. The minimum-length rule scales with them, so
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

    /**
        The divider rule's rectangle in this component's coordinates: one row, the full content
        width.

        The row directly above the chain strip, which is where the top row's panels draw their own
        bottom outlines -- two of the four actually do, and this rule is what makes the line
        continuous across all four. It is also the LOCKED SLOT's visible top edge: that slot's own
        top outline is clipped away by its parent, so if this stops being drawn the slot loses its
        top edge with nothing else to report it.

        One row at every scale, deliberately. The panel outlines this continues are drawn at their
        authored width with no step applied, so a scaled rule would thicken relative to the boxes it
        joins as the window shrinks.

        Public and separate from the painting for the same reason getExitArrowBounds() is: the
        geometry is assertable without rendering.

        Empty before the component has been given bounds, and empty if the strip has not been built.
    */
    [[nodiscard]] juce::Rectangle<int> getRowDividerBounds() const;

private:
    /**
        Polls the harmonic count and pushes it into the editor.

        Polling rather than an APVTS listener, for two reasons that point the same way. Nothing in
        src/ subscribes to APVTS -- the established idiom for "learn that a value changed" is a
        juce::Timer, as DomainStateWatcher and both measured views do. And an APVTS listener fires
        from wherever setValueNotifyingHost() was called, which for a host automation lane is the
        AUDIO thread; that is the exact hazard the 2026-08-28 domain-state migration removed from
        the harmonic editor, and reintroducing it to move one integer would be a poor trade.

        The editor ignores a value it already holds, so this costs one atomic load per tick while
        the count is still.
    */
    void timerCallback() override;

    /**
        How often the count is polled, in Hz.

        The same ~15 Hz the domain-state watches around it settle on: what a slower rate costs is
        latency between a host automation move and the scrim following it, and the scrim is not a
        meter.
    */
    static constexpr int countPollHz = 15;

    /**
        The harmonic count's atomic, resolved once at construction.

        Resolved once rather than looked up per tick, which is what getRawParameterPointer() is
        for. Null if the parameter was never registered, which the tick treats as "nothing to
        push" rather than dereferencing.
    */
    std::atomic<float>* harmonicCountParameter = nullptr;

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
