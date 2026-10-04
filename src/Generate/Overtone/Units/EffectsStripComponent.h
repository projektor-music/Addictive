/*
  ==============================================================================

    EffectsStripComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Generate/Overtone/Units/EffectsStripConfig.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Generate/Overtone/Units/InsertSlotComponent.h"

#include "Modulation/ModulationUiState.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    The generator's lower bar: six slots laid right to left, with the signal flow drawn through the
    gaps between them.

    The flow used to turn up at the left end into the tuning panel and harmonic editor. It no longer
    does: that up-turn was static -- it never dimmed and nothing in the chain could change it -- so
    it did not belong among paths whose entire job is to express occupancy through colour.
    OvertoneComponent draws it now, because that is the only component that knows where both the
    tuning column and this bar are.

    Six is the FRAME, not the library. Only one or two harmonic effects will ship, but a bar that
    changes shape later is a layout re-decided after it has already been judged -- so all six slots
    exist from the start. Slot 0 is the leftmost and holds the locked slot; slots 1..5 hold the five
    insert slots.

    **Right to left, so slot 5 is FIRST in signal order and slot 0 is last.** That is the arrangement
    a reader is most likely to reverse, and it follows from where the locked slot has to sit: two of
    its controls are per-note and are therefore applied after everything the inserts do.

    **The locked slot is the one child this component places itself, and it goes through the shared
    footprint rule.** It declares a fixed width -- the tuning column's -- so it has to shrink with
    the editor exactly as that column does, and BaseComponent::applyScaledFootprint() is the single
    place that rule lives. A plain setBounds() here would opt the slot out of the downscale silently:
    no compiler error, correct at the reference size, and a 200px slot under a 100px column at the
    ladder's floor.

    **A slot component is a face onto a BLOCK, and a screen position is what the chain's order list
    decides.** So the five insert slots are built once, one per block, and never rebuilt -- a reorder
    moves them across the bar instead. That is the visible form of the same split that makes
    reordering automation-safe: a block keeps its parameters and its face, and only where it sits
    changes.

    **Drag a slot's header to reorder it.** The dragged face follows the pointer, the others shuffle
    to show where it would land, and the drop commits the new order. Releasing outside the bar
    cancels. Every insert slot is a valid drop position, empty ones included -- an empty slot is a
    position in the chain like any other.

    **Right-clicking a slot's header opens "Move left" / "Move right"**, which permutes the same
    array. That is the path for anyone who cannot or does not want to drag, and it is deliberately
    not a lesser fallback. It is on the header rather than on the slot as a whole because right-click
    on a PARAMETER control is already spent on the per-parameter popup.

    Derives BaseComponent rather than PanelComponent, and draws no background and no outline: it
    sits inside the generator's own panel and holds six slots that each draw their own border, so a
    seventh border around them would be a box inside a box around boxes.

    Every reference is held for this component's lifetime and must outlive it.

    Derives BaseComponent rather than PanelComponent, and draws no background and no outline: it
    sits inside the generator's own panel and holds six slots that each draw their own border, so a
    seventh border around them would be a box inside a box around boxes.

    `registry` is held by reference and must outlive this component.
*/
class EffectsStripComponent  : public BaseComponent
{
public:
    /**
        How many slots the bar draws, locked slot included.

        A constant rather than a config field because the count is frozen by design: the frame is
        six whatever the effect library eventually holds, and making it configurable would invite
        exactly the later re-decision the fixed frame exists to prevent.
    */
    static constexpr int slotCount = 6;

    /** Which slot the locked one occupies. Leftmost, and therefore last in signal order. */
    static constexpr int lockedSlotIndex = 0;

    /**
        How far the LOCKED slot escapes the strip's content band, in pixels, on each side it escapes.

        Only three sides: the right edge is decided by the locked width and must not move, because it
        is what lines the slot up with the tuning column above it.

        A parameter rather than something slotBoundsIn() works out for itself, for the same reason
        that function is a pure static at all -- so the division can be swept across every width and
        every overhang rather than sampled at whatever the strip happened to be given.
    */
    struct LockedSlotOverhang
    {
        int left = 0;
        int top = 0;
        int bottom = 0;

        bool operator== (const LockedSlotOverhang&) const = default;
    };

    /**
        The one row of the locked slot that is deliberately positioned outside the strip.

        JUCE clips a child to its parent, so a slot placed one row high loses exactly its top outline
        -- which is the point: the row above it already carries the divider line the top row's panels
        draw, and a second line directly beneath that is what makes the pair read as one thick rule
        instead of one edge. PanelComponent draws all four outline edges with a single drawRect() and
        cannot omit one, so this is how that edge is suppressed.
    */
    static constexpr int clippedOutlineRow = 1;

    /**
        One extra column on the LOCKED slot's right, past the width it shares with the tuning column.

        Judged by eye against the running plugin rather than derived: at every scale the slot's right
        outline already lands on the same column the tuning column's units draw theirs on, and it
        still reads as one pixel short. So the slot draws one column wider than the width it is
        given, and its right outline sits just outside that column's box rather than on its edge.

        Named rather than folded into the width because the width has a different job -- it is the
        number that has to AGREE with the tuning column, and a 201 authored there would break that
        agreement everywhere it is asserted. It also takes the gutter after the locked slot from 24px
        to the mockups' 23.

        UNSCALED, like the row divider's single row and for the same reason: it is an outline pixel,
        and outlines are drawn at their authored width at every step. That is why the slot is placed
        with BaseComponent::FootprintFit::exact -- under the default its fixed width would snap back
        to the authored constant and swallow this column at every step below 1.0.
    */
    static constexpr int sharedOutlineColumn = 1;

    /**
        How many of the six slots are insert slots. The sixth is the locked one.

        Equal to the chain's own block count, and asserted so in the implementation -- the two
        describe the same five things and are declared in different tiers.
    */
    static constexpr int insertSlotCount = slotCount - 1;

    /**
        Resolves `key`'s config, builds the locked slot and the five insert slots, and watches the
        chain's order so an outside change -- a preset load, or a slot's own move-left -- re-lays the
        bar out.

        Throws if `key` was never registered.

        @param key                Which strip style to draw.
        @param registryReference  Holds every parameter the slots bind to.
        @param domainStateReference Holds the chain's topology.
        @param watcherReference   Learns about outside changes to it.
        @param libraryReference   What the pickers offer. Stated by every caller rather than defaulted:
                                  the shipping library is empty, so a test passing its own is the
                                  normal case rather than the exception.
        @param floatingLayer      Where a slot opens an expanded editor, or nullptr for a bar with
                                  nowhere to open one. Passed straight through to every slot.
    */
    EffectsStripComponent(ConfigKeys::EffectsStripType key,
                          ParameterRegistry& registryReference,
                          DomainStateRegistry& domainStateReference,
                          DomainStateWatcher& watcherReference,
                          const InsertLibrary& libraryReference,
                          FloatingLayerComponent* floatingLayer = nullptr,
                          ModulationUiState* modulation = nullptr);

    ~EffectsStripComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Starts, updates and ends a header drag. Registered on every slot and its children. */
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    /** The locked slot and the insert slots in on-screen order, since a reorder moves slots without reordering components. */
    [[nodiscard]] std::vector<Navigable*> getNavigationChildren() override;

    /**
        Which of the six screen slots block `block` currently occupies.

        The one place the two coordinate systems are converted between, and the conversion is not
        the identity: position 0 is FIRST in signal order and therefore RIGHTMOST, where slot 0 is
        the leftmost and is the locked slot. So a block at position `p` is drawn at slot
        `slotCount - 1 - p`.

        @param block The block's 0-based index.
    */
    [[nodiscard]] int slotIndexForBlock(int block) const;

    /**
        Which chain position screen slot `index` shows, or -1 for the locked slot.

        The inverse of slotIndexForBlock(), and stated separately rather than left to the reader
        because getting it backwards silently reverses the whole chain.

        @param index 0 .. slotCount - 1.
    */
    [[nodiscard]] static int positionForSlotIndex(int index) noexcept;

    /** Forwards the config's padding key, so the slots are laid out inside the strip's own band. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
    {
        return config.getPaddingKey();
    }

    /**
        Slot `index`'s rectangle, 0 (leftmost, locked) to slotCount - 1 (rightmost, first in signal
        order).

        The strip's whole outward surface. Valid once the component has been given bounds; before
        that it describes an empty content band rather than being undefined.

        **These are on-screen FOOTPRINTS, not the slots' own bounds.** The locked slot's width is
        multiplied by the editor-wide step here, plus sharedOutlineColumn, and that slot is placed by
        the same footprint rule layoutRow() uses -- so below a step of 1.0 its own getBounds() is
        LARGER than what this returns and it carries a transform. Anything comparing the two must compare
        getBoundsInParent(). The five insert slots declare no fixed size, carry no transform, and so
        are unaffected; they simply tile whatever the locked slot leaves, which is more of it as the
        editor shrinks.

        @param index 0 .. slotCount - 1. Out-of-range returns an empty rectangle.
    */
    [[nodiscard]] juce::Rectangle<int> getSlotBounds(int index) const;

    /**
        The overhang getSlotBounds() feeds slotBoundsIn(), derived from this strip's own two box
        bands.

        Derived rather than authored, and that matters twice over: it is exactly the padding the
        insert slots keep, so the two can never disagree, and LayoutParticipant's bands are already
        scaled by the editor-wide step -- an authored number would be a raw one and would drift at
        any scale but 1.0.

        Empty on every side before the strip has been given bounds, apart from the clipped row, which
        is a constant.
    */
    [[nodiscard]] LockedSlotOverhang lockedSlotOverhang() const;

    /**
        The rectangle the drawn flow occupies, in this component's coordinates.

        The gutter runs' own extent, and nothing more: a band a few pixels tall through the vertical
        centre, from what the entry slot draws on the right -- where the signal enters -- to the
        locked slot's right edge. It reaches INTO an empty slot as far as the square that slot draws,
        so it is wider than the gutters alone. It does NOT reach the strip's top edge, and it does
        not start left of the locked slot; it did both until 2026-09-06, when the exit arrow moved to
        OvertoneComponent, which is where a reader looking for the up-turn should go.

        Exposed because the flow is a painted path and nothing about it can be seen from slot bounds
        alone.

        Empty before the component has been given bounds.
    */
    [[nodiscard]] juce::Rectangle<int> getFlowBounds() const;

    /**
        Slot `index`'s rectangle within an arbitrary `content` band.

        Slot 0 is the LOCKED slot and takes `lockedWidth` off the left, ESCAPING `content` by
        `overhang` on its left, top and bottom. Slots 1..5 are the insert slots, ignore the overhang
        entirely, and tile whatever is left after the five gutters -- one between the locked slot and
        the first insert slot, four between the insert slots.

        Pure and static, so the division can be checked as arithmetic across every width the strip
        might be resized to rather than sampled at whatever width a component happened to be given
        -- the same split tunedSemitoneOffset() makes for the pitch rule.

        The five INSERT slots tile the remainder exactly: the last one's right edge is the content's
        right edge at every width. What that costs is exact equality between them -- five slots out
        of a width not divisible by five cannot both tile and match -- so their widths differ by at
        most ONE pixel and never accumulate: each edge is derived from the whole remainder rather
        than by subtracting a rounded-down width repeatedly, which is what puts the entire shortfall
        on the last slot.

        Never returns a negative width. A strip too narrow for the locked slot and its gutters
        collapses its insert slots to zero rather than inverting them, which matters because a layout
        pass runs before the first real setBounds(). The LOCKED slot keeps its full width even then,
        because it is the one slot whose width is not this function's to decide.

        @param content     The band the slots and gutters are laid out within.
        @param index       0 .. slotCount - 1. Out of range returns an empty rectangle.
        @param lockedWidth Pixels the locked slot occupies, measured from its own escaped left edge.
        @param gutterWidth Pixels between two neighbouring slots.
        @param overhang    How far slot 0 escapes `content` on its left, top and bottom. Slots 1..5
                           ignore it entirely.
    */
    [[nodiscard]] static juce::Rectangle<int> slotBoundsIn(juce::Rectangle<int> content, int index,
                                                           int lockedWidth, int gutterWidth,
                                                           LockedSlotOverhang overhang) noexcept;

    /**
        Whether the run between slot `index` and slot `index + 1` is drawn lit rather than dimmed.

        Lit when ANY slot right of it holds an effect, not only its immediate neighbour: the signal
        runs right to left, so once it has passed through one effect every run left of that effect
        carries a processed signal, all the way to the globals at the left end. Only the runs
        upstream of the rightmost effect are dim.

        Exposed because colour belongs to a painted path and nothing about it can be read off slot
        bounds.

        @param index 0 .. slotCount - 2. Out of range answers false.
    */
    [[nodiscard]] bool isFlowRunActive(int index) const;

private:
    /**
        Whether slot `index` does anything to the signal passing through it.

        The locked slot always does. An insert slot does when the block currently drawn there holds
        an effect. Which runs are lit is asked of isFlowRunActive() rather than of this directly,
        because a run is lit by anything upstream of it and not only by its neighbour.
    */
    [[nodiscard]] bool isSlotOccupied(int index) const;

    /**
        The slot whose header `event` originated on, or nullptr.

        A drag starts on a HEADER and nowhere else: the face below it is full of controls that own
        their own drags, and the header is the one part of a slot with nothing else to do. The
        header's own buttons are excluded, since a press on the remove button is not a grab.
    */
    [[nodiscard]] InsertSlotComponent* slotForHeaderEvent(const juce::MouseEvent& event) const;

    /** Which chain position `x`, in this component's coordinates, would drop a slot into. */
    [[nodiscard]] int positionAtX(int x) const;

    /** Lays every slot out, using the drag's preview order while one is in progress. */
    void layoutSlots();

    /** Ends a drag, committing `commit` or discarding it, and re-lays the bar out. */
    void endDrag(bool commit);

    /** Rebuilds both flow paths from the current slot bounds. Called from resized(), not paint(). */
    void rebuildFlowPaths();

    /**
        What slot `index` actually DRAWS, which is its whole rectangle unless it is an empty insert
        slot -- an empty slot draws only a fixed square in the middle of that rectangle.

        Exists because the flow has to meet the thing the user sees rather than the box the division
        handed it. Never the component's live position, so a dragged slot does not drag the flow.
    */
    [[nodiscard]] juce::Rectangle<int> drawnSlotBounds(int index) const;

    /**
        Adds a leftward arrowhead to `path`, tip at `tip`.

        Two strokes rather than a filled triangle, so an arrowhead belongs to the same stroked path
        as the run it sits on and cannot end up a different colour from it.
    */
    void addArrowhead(juce::Path& path, juce::Point<float> tip, bool pointingUp) const;

    const EffectsStripConfig& config;

    // Held so the references outlive the six slots built from them.
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    const InsertLibrary& library;

    /** Handed to every slot. Nullable, for a bar with nowhere to open an editor. */
    FloatingLayerComponent* layer = nullptr;

    /**
        The chain's topology, owned here rather than passed in.

        A plain facade over the two registries with no state of its own, so a second instance
        elsewhere costs nothing and cannot disagree with this one -- which is what lets each slot be
        handed the same object without anything having to own it above the bar.
    */
    HarmonicChainState chain;

    DomainStateRegistry::Handle orderHandle;
    DomainStateRegistry::Handle occupantHandle;

    std::unique_ptr<HarmonicGlobalsComponent> lockedSlot;

    /** One per block, built once and never rebuilt. Index is the BLOCK, not the screen position. */
    std::array<std::unique_ptr<InsertSlotComponent>, insertSlotCount> insertSlots;

    /**
        The drag in progress, if any.

        `block` is what is being dragged, `previewPosition` is where it would land, and `pointerX`
        is where the face is drawn. Kept together so "is a drag running" is one test rather than
        three fields that could disagree.
    */
    struct Drag
    {
        bool active = false;
        int block = 0;
        int previewPosition = 0;
        int pointerX = 0;
        int grabOffsetX = 0;
    };

    Drag drag;

    /**
        The flow, split in two by colour rather than by geometry.

        A gutter's segment is dimmed while nothing upstream of it holds an effect, so the run cannot
        be one stroked path -- a path carries no colour. The two are still collinear and meet at slot edges,
        so what is drawn reads as one gesture; the up-turn stays part of the active path rather than
        becoming a second glyph type, which was the reason for a single path in the first place.

        Rebuilt in resized(); paint() only strokes them.
    */
    juce::Path activeFlow;
    juce::Path inactiveFlow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectsStripComponent)
};
