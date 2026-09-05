/*
  ==============================================================================

    EffectsStripComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ParameterRegistry.h"

#include "Generate/Overtone/Units/EffectsStripConfig.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    The generator's lower bar: six slots laid right to left, with the signal flow drawn through the
    gaps between them and turning up at the left end into the tuning panel and harmonic editor.

    Six is the FRAME, not the library. Only one or two harmonic effects will ship, but a bar that
    changes shape later is a layout re-decided after it has already been judged -- so all six slots
    exist from the start and five of them are empty. Slot 0 is the leftmost and holds the locked
    slot; slots 1..5 are drawn as placeholders here and become real inserts later.

    **Right to left, so slot 5 is FIRST in signal order and slot 0 is last.** That is the arrangement
    a reader is most likely to reverse, and it follows from where the locked slot has to sit: two of
    its controls are per-note and are therefore applied after everything the inserts do.

    **This class does not know what an insert is.** It owns the arithmetic that turns a width into
    six slot rectangles, it owns the flow drawing, and it holds the locked slot. Everything it
    exposes is bounds. Keeping that boundary is what lets the insert work be about inserts rather
    than about the bar.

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
        Resolves `key`'s config and builds the locked slot. The other five slots are painted rather
        than built, so there is nothing to remove before real inserts can take their place.

        Throws if `key` was never registered.
    */
    EffectsStripComponent(ConfigKeys::EffectsStripType key, ParameterRegistry& registryReference);

    void paint(juce::Graphics& g) override;
    void resized() override;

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

        @param index 0 .. slotCount - 1. Out-of-range returns an empty rectangle.
    */
    [[nodiscard]] juce::Rectangle<int> getSlotBounds(int index) const;

    /**
        The rectangle the drawn flow occupies, in this component's coordinates.

        Its top is the strip's top edge, because the flow leaves upward; its right is the rightmost
        slot's right edge, where the signal enters. Exposed because those two are the claims worth
        holding -- "the up-turn actually turns up" cannot be seen from slot bounds alone.

        Empty before the component has been given bounds.
    */
    [[nodiscard]] juce::Rectangle<int> getFlowBounds() const;

    /**
        Slot `index`'s rectangle within an arbitrary `content` band, given the two authored gutters.

        Pure and static, so the division can be checked as arithmetic across every width the strip
        might be resized to rather than sampled at whatever width a component happened to be given
        -- the same split tunedSemitoneOffset() makes for the pitch rule.

        The six slots TILE `content` exactly: the leftmost starts at `leftGutter` and the rightmost
        ends on the content's right edge, at every width. What that costs is exact equality between
        them -- six slots out of a width not divisible by six cannot both tile and match -- so widths
        differ by at most ONE pixel and never accumulate: each slot's edges are derived from the
        content width rather than by subtracting a rounded-down width repeatedly, which is what puts
        the whole shortfall on the last slot.

        Never returns a negative width. A strip too narrow for its own gutters collapses its slots to
        zero rather than inverting them, which matters because a layout pass runs before the first
        real setBounds().

        @param content     The band the slots and gutters are laid out within.
        @param index       0 .. slotCount - 1. Out of range returns an empty rectangle.
        @param leftGutter  Pixels reserved left of the first slot, for the flow's up-turn.
        @param gutterWidth Pixels between two neighbouring slots.
    */
    [[nodiscard]] static juce::Rectangle<int> slotBoundsIn(juce::Rectangle<int> content, int index,
                                                           int leftGutter, int gutterWidth) noexcept;

private:
    /**
        Whether slot `index` does anything to the signal passing through it.

        Today this is exactly "is it the locked slot", because no insert exists yet -- the other five
        are empty by construction rather than by state. It decides two things: whether the slot is
        painted as a placeholder, and whether the gutter carrying its OUTPUT is drawn dimmed. Both
        follow from the same answer, which is why they read it from one place.
    */
    [[nodiscard]] bool isSlotOccupied(int index) const;

    /** Rebuilds both flow paths from the current slot bounds. Called from resized(), not paint(). */
    void rebuildFlowPaths();

    /**
        Adds a leftward arrowhead to `path`, tip at `tip`.

        Two strokes rather than a filled triangle, so an arrowhead belongs to the same stroked path
        as the run it sits on and cannot end up a different colour from it.
    */
    void addArrowhead(juce::Path& path, juce::Point<float> tip, bool pointingUp) const;

    /** Draws one empty slot: its outline and the plus inside it. */
    void paintPlaceholder(juce::Graphics& g, juce::Rectangle<int> bounds) const;

    const EffectsStripConfig& config;

    /** Held so the reference outlives the locked slot built from it. Unread after construction. */
    ParameterRegistry& registry;

    std::unique_ptr<HarmonicGlobalsComponent> lockedSlot;

    /**
        The flow, split in two by colour rather than by geometry.

        A gutter's segment is dimmed when the slot feeding it is empty, so the run cannot be one
        stroked path -- a path carries no colour. The two are still collinear and meet at slot edges,
        so what is drawn reads as one gesture; the up-turn stays part of the active path rather than
        becoming a second glyph type, which was the reason for a single path in the first place.

        Rebuilt in resized(); paint() only strokes them.
    */
    juce::Path activeFlow;
    juce::Path inactiveFlow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectsStripComponent)
};
