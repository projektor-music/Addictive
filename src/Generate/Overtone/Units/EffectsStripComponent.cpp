/*
  ==============================================================================

    EffectsStripComponent.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EffectsStripComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <algorithm>
#include <cmath>
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** How often the order and occupant watches are polled, as a divisor of the watcher's rate. */
    constexpr int watchRateDivisor = 4;
}

// The two counts describe the same five things and are declared in different tiers, so nothing but
// this says they must agree.
static_assert(EffectsStripComponent::insertSlotCount == HarmonicChainState::slotCount,
              "the bar's insert slots and the chain's blocks have drifted apart");

EffectsStripComponent::EffectsStripComponent(const ConfigKeys::EffectsStripType key,
                                             ParameterRegistry& registryReference,
                                             DomainStateRegistry& domainStateReference,
                                             DomainStateWatcher& watcherReference,
                                             const InsertLibrary& libraryReference,
                                             FloatingLayerComponent* floatingLayer,
                                             ModulationUiState* modulation)
    : config(ConfigFactory::getInstance().getEffectsStripConfig(key)),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference),
      library(libraryReference),
      layer(floatingLayer),
      chain(domainStateReference, registryReference)
{
    ManualAnchor::set(*this, ManualAnchors::effectsStrip);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationRole(Role::Level);
    setTitle("Effects");

    orderHandle = domainState.resolve(DomainStateConfigs::chainOrderID);
    occupantHandle = domainState.resolve(DomainStateConfigs::chainOccupantID);

    lockedSlot = std::make_unique<HarmonicGlobalsComponent>(config.getLockedSlotKey(), registry, modulation);
    addAndMakeVisible(lockedSlot.get());

    // One slot per BLOCK, built once. A reorder moves them across the bar rather than rebuilding
    // them, which is what makes a face as durable as the parameters behind it.
    for (int block = 0; block < insertSlotCount; ++block)
    {
        auto slot = std::make_unique<InsertSlotComponent>(config.getInsertSlotKey(), block, chain,
                                                          registry, domainState, watcher, library,
                                                          layer, modulation);

        // Registered on the slot AND its children, because the press that starts a drag lands on a
        // header, which is a child of the slot rather than the slot itself.
        slot->addMouseListener(this, true);

        addAndMakeVisible(slot.get());
        insertSlots[(size_t) block] = std::move(slot);
    }

    // The order decides where every slot is drawn, and the occupants decide which gutters are dim.
    // Both change from outside this component -- a preset load, or a slot's own move-left.
    watcher.watch(this, orderHandle, watchRateDivisor, [this] { layoutSlots(); rebuildFlowPaths(); repaint(); });
    watcher.watch(this, occupantHandle, watchRateDivisor, [this] { rebuildFlowPaths(); repaint(); });
}

EffectsStripComponent::~EffectsStripComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component.
    watcher.unwatchAll(this);
}

int EffectsStripComponent::positionForSlotIndex(const int index) noexcept
{
    if (index <= lockedSlotIndex || index >= slotCount)
        return -1;

    // Position 0 is FIRST in signal order and therefore RIGHTMOST, where slot 0 is the leftmost and
    // is the locked slot. Reversing this reverses the whole chain, silently.
    return slotCount - 1 - index;
}

int EffectsStripComponent::slotIndexForBlock(const int block) const
{
    return slotCount - 1 - chain.getPositionOfBlock(block);
}

juce::Rectangle<int> EffectsStripComponent::slotBoundsIn(const juce::Rectangle<int> content,
                                                         const int index,
                                                         const int lockedWidth,
                                                         const int gutterWidth,
                                                         const LockedSlotOverhang overhang) noexcept
{
    if (index < 0 || index >= slotCount)
        return {};

    // The locked slot first and separately: its width is not this function's to decide, so it comes
    // back as given even where the strip is too narrow to hold it. Everything below divides only
    // what is left over.
    //
    // And it escapes `content` on three sides, so its outlines land on the strip's border box rather
    // than inside its padding -- which is what lines them up with the tuning column's, since the
    // strip's border box starts where that column does. The width is unchanged, so moving the left
    // edge out moves the right edge with it, and no second number decides where that edge lands.
    //
    // The top escape is one row further out than the padding, and that row is meant to be lost: the
    // strip clips its children, so the slot's top outline is never rasterised and the divider line
    // the row above already draws serves as the slot's visible top edge. See clippedOutlineRow.
    if (index == lockedSlotIndex)
        return { content.getX() - overhang.left,
                 content.getY() - overhang.top,
                 lockedWidth,
                 content.getHeight() + overhang.top + overhang.bottom };

    const int usable = juce::jmax(0, content.getWidth() - lockedWidth - (slotCount - 1) * gutterWidth);

    // Cumulative rather than repeated. `(usable * i) / insertSlotCount` derives each edge from the
    // whole remainder, so rounding error stays under a pixel everywhere; subtracting a rounded-down
    // width five times instead puts the entire accumulated shortfall on the last slot, which is the
    // ragged right edge this arrangement exists to rule out.
    const int insert    = index - 1;
    const int leftEdge  = (usable * insert)       / insertSlotCount;
    const int rightEdge = (usable * (insert + 1)) / insertSlotCount;

    const int origin = content.getX() + lockedWidth + index * gutterWidth;

    return { origin + leftEdge, content.getY(), rightEdge - leftEdge, content.getHeight() };
}

juce::Rectangle<int> EffectsStripComponent::getSlotBounds(const int index) const
{
    // The locked slot's own fixed width, asked of the slot rather than authored on the strip. That
    // number's job is to line the slot up with the tuning column above it, so it belongs to the slot;
    // a copy here would be a second owner of a number whose whole point is agreement. value_or(0) is
    // the honest answer for a slot declaring no fixed width -- it collapses rather than guessing.
    const int authored = lockedSlot != nullptr ? lockedSlot->getFixedWidth().value_or(0) : 0;

    // The editor-wide step is applied HERE and not inside slotBoundsIn(). That function is a pure
    // static so the division can be swept across every width rather than sampled at whatever width
    // the strip happened to be given; reading global state inside it would end that. Every caller of
    // this function therefore gets on-screen footprints without knowing the step exists.
    //
    // Rounded rather than truncated, so the slot's right edge tracks the tuning column's under the
    // same rounding layoutRow() applies to that column.
    const float step = GlobalScaleManager::getInstance().getScale();
    const int lockedWidth = (int) std::round((float) authored * step);

    auto bounds = slotBoundsIn(getContentBounds(), index, lockedWidth, config.getGutterWidth(),
                               lockedSlotOverhang());

    // Then one column that does NOT scale, added to the locked slot's rectangle AFTER the division
    // rather than to the width handed into it. See sharedOutlineColumn: it is an outline pixel
    // judged by eye, and the division uses the locked width to place the five insert slots as well
    // -- passing it in would push all five right and leave the gutter after the locked slot at the
    // 24px this column exists to take to 23. The slot draws one column wider than the width it is
    // given; nothing else moves.
    if (index == lockedSlotIndex)
        bounds.setWidth(bounds.getWidth() + sharedOutlineColumn);

    return bounds;
}

EffectsStripComponent::LockedSlotOverhang EffectsStripComponent::lockedSlotOverhang() const
{
    const auto border = getBorderBounds();
    const auto content = getContentBounds();

    return { content.getX() - border.getX(),
             content.getY() - border.getY() + clippedOutlineRow,
             border.getBottom() - content.getBottom() };
}

juce::Rectangle<int> EffectsStripComponent::getFlowBounds() const
{
    const auto combined = activeFlow.getBounds().getUnion(inactiveFlow.getBounds());

    return combined.isEmpty() ? juce::Rectangle<int>() : combined.getSmallestIntegerContainer();
}

bool EffectsStripComponent::isSlotOccupied(const int index) const
{
    if (index == lockedSlotIndex)
        return true;

    const int position = positionForSlotIndex(index);

    if (position < 0)
        return false;

    return chain.getOccupant(chain.getBlockAtPosition(position)) != HarmonicChainState::emptyOccupant;
}

bool EffectsStripComponent::isFlowRunActive(const int index) const
{
    // Every slot to the RIGHT of the run, not just the one beside it. The signal enters at the right
    // and leaves at the left, so a run is carrying a processed signal as soon as ANYTHING upstream
    // of it has done something -- lighting only the neighbour reads as the effect's output stopping
    // one gutter later. The locked slot is index 0 and is never right of a run, so its
    // always-occupied answer cannot reach this loop.
    for (int slot = index + 1; slot < slotCount; ++slot)
        if (isSlotOccupied(slot))
            return true;

    return false;
}

std::vector<Navigable*> EffectsStripComponent::getNavigationChildren()
{
    std::vector<Navigable*> children { lockedSlot.get() };
    std::vector<InsertSlotComponent*> visibleSlots;

    for (auto& slot : insertSlots)
        if (slot != nullptr && slot->isVisible())
            visibleSlots.push_back(slot.get());

    std::sort(visibleSlots.begin(), visibleSlots.end(),
              [](const InsertSlotComponent* a, const InsertSlotComponent* b) { return a->getX() < b->getX(); });

    children.insert(children.end(), visibleSlots.begin(), visibleSlots.end());
    return children;
}

void EffectsStripComponent::resized()
{
    // Through the shared footprint rule rather than setBounds(), because the locked slot declares a
    // fixed width: a plain setBounds() would leave its interior laying out at whatever the shrunken
    // footprint is, where the tuning column above it keeps laying out at its authored 200 and lets a
    // transform do the shrinking. The two have to agree, so they have to shrink the same way.
    // FootprintFit::exact, not the default: this footprint is deliberately one column wider than
    // round(fixedWidth * step), and the default would snap the fixed axis back to the authored
    // constant and swallow that column at every step below 1.0 while getSlotBounds() went on
    // claiming it. The cost is that the slot lays its three columns out across one extra logical
    // pixel below full scale, which is what the extra column is worth.
    applyScaledFootprint(*lockedSlot, getSlotBounds(lockedSlotIndex),
                         GlobalScaleManager::getInstance().getScale(), FootprintFit::exact);

    layoutSlots();

    // Rebuilt here rather than in paint(), so a repaint costs a stroke and not a rebuild. The paths
    // depend only on the bounds, which is exactly what has just changed.
    rebuildFlowPaths();
}

void EffectsStripComponent::layoutSlots()
{
    for (int block = 0; block < insertSlotCount; ++block)
    {
        auto* slot = insertSlots[(size_t) block].get();

        if (slot == nullptr)
            continue;

        if (drag.active && block == drag.block)
        {
            // The dragged face follows the pointer horizontally and keeps its own row, so the bar
            // still reads as a row of slots rather than as one loose tile.
            auto bounds = getSlotBounds(slotIndexForBlock(block));
            bounds.setX(drag.pointerX - drag.grabOffsetX);
            slot->setBounds(bounds);
            slot->toFront(false);
            continue;
        }

        int position = chain.getPositionOfBlock(block);

        // While a drag is running the others shuffle to show the gap. The dragged block is lifted
        // out of the order and re-inserted at the preview position, and everything between the two
        // slides by one -- which is the same rotation the drop will actually perform.
        if (drag.active)
        {
            const int from = chain.getPositionOfBlock(drag.block);

            if (from < drag.previewPosition && position > from && position <= drag.previewPosition)
                --position;
            else if (from > drag.previewPosition && position >= drag.previewPosition && position < from)
                ++position;
        }

        slot->setBounds(getSlotBounds(slotCount - 1 - position));
    }
}

InsertSlotComponent* EffectsStripComponent::slotForHeaderEvent(const juce::MouseEvent& event) const
{
    // The press has to land on the header ITSELF. Its own buttons are children of it, and a press on
    // the remove button is not a grab.
    if (dynamic_cast<HeaderComponent*>(event.originalComponent) == nullptr)
        return nullptr;

    for (const auto& slot : insertSlots)
        if (slot != nullptr && slot->isParentOf(event.originalComponent))
            return slot.get();

    return nullptr;
}

int EffectsStripComponent::positionAtX(const int x) const
{
    // Targeted by the POINTER, not by the dragged face's centre. Reconstructing that centre needs a
    // grab offset and a slot width, and the two round in opposite directions -- which put a drop
    // made exactly on a slot's centre one position out. The pointer needs no reconstruction, and
    // "the slot I am pointing at" is the easier rule to predict anyway.
    //
    // Walked right to left, returning the first slot whose left edge the pointer has reached. A
    // pointer in a GUTTER therefore targets the slot to its left, which is the slot that gutter
    // carries the output of.
    for (int index = slotCount - 1; index > lockedSlotIndex; --index)
        if (x >= getSlotBounds(index).getX())
            return positionForSlotIndex(index);

    // Left of every insert slot, which is the leftmost insert position -- never the locked slot's,
    // which cannot be moved into.
    return positionForSlotIndex(lockedSlotIndex + 1);
}

void EffectsStripComponent::mouseDown(const juce::MouseEvent& event)
{
    auto* slot = slotForHeaderEvent(event);

    // An EMPTY slot's header is not visible, so this can only ever start on an occupied one -- but
    // the check is stated rather than relied on, since visibility is not the same claim as state.
    if (slot == nullptr || slot->isEmpty())
        return;

    const auto inStrip = event.getEventRelativeTo(this);

    drag.active = true;
    drag.block = slot->getBlockIndex();
    drag.previewPosition = chain.getPositionOfBlock(drag.block);
    drag.pointerX = inStrip.x;
    drag.grabOffsetX = inStrip.x - slot->getX();
}

void EffectsStripComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (! drag.active)
        return;

    const auto inStrip = event.getEventRelativeTo(this);

    drag.pointerX = inStrip.x;
    drag.previewPosition = positionAtX(inStrip.x);

    layoutSlots();
    repaint();
}

void EffectsStripComponent::mouseUp(const juce::MouseEvent& event)
{
    if (! drag.active)
        return;

    // Released outside the bar cancels, which is the standard escape from a drag begun by accident.
    // Tested against the strip's own bounds rather than the content band, so the padding still
    // counts as inside -- a release a pixel above a slot is not an abandonment.
    endDrag(getLocalBounds().contains(event.getEventRelativeTo(this).getPosition()));
}

void EffectsStripComponent::endDrag(const bool commit)
{
    const int block = drag.block;
    const int position = drag.previewPosition;

    drag.active = false;

    if (commit)
        chain.moveBlockToPosition(block, position);

    // Unconditional, because a cancelled drag still has to put the lifted face back where it was.
    layoutSlots();
    rebuildFlowPaths();
    repaint();
}

juce::Rectangle<int> EffectsStripComponent::drawnSlotBounds(const int index) const
{
    const auto bounds = getSlotBounds(index);

    // The locked slot reports itself occupied, so it needs no case of its own here: it always fills
    // its rectangle.
    if (isSlotOccupied(index))
        return bounds;

    return InsertSlotComponent::dummyBoundsIn(
        bounds,
        ConfigFactory::getInstance().getInsertSlotConfig(config.getInsertSlotKey()).getDummySquareSize());
}

void EffectsStripComponent::rebuildFlowPaths()
{
    activeFlow.clear();
    inactiveFlow.clear();

    const auto content = getContentBounds();

    if (content.isEmpty())
        return;

    const float centreY = (float) content.getCentreY();

    // The five gutters between the six slots. A gutter carries the output of everything to its
    // RIGHT, because the signal runs right to left -- so an empty slot shows as an unbroken run
    // passing straight through it, in whichever colour the slots beyond it have already earned.
    for (int index = 0; index + 1 < slotCount; ++index)
    {
        // What each slot DRAWS, not the rectangle the division gave it: an empty slot draws a small
        // square in the middle of its rectangle, so a run ending at that rectangle stops half a slot
        // short of the square it points at.
        const auto leftSlot = drawnSlotBounds(index);
        const auto rightSlot = drawnSlotBounds(index + 1);

        auto& path = isFlowRunActive(index) ? activeFlow : inactiveFlow;

        const float from = (float) rightSlot.getX();
        const float to   = (float) leftSlot.getRight();

        path.startNewSubPath(from, centreY);
        path.lineTo(to, centreY);

        // One arrowhead per gutter rather than at a fixed spacing along the whole run. A fixed
        // spacing puts most of them under a slot, where they are covered by that slot's own
        // painting -- the gutter is the only place any of this is visible at all.
        addArrowhead(path, { (from + to) * 0.5f, centreY }, false);
    }

    // No up-turn here. It left the strip on 2026-09-06 along with the left gutter it was drawn in:
    // it was STATIC -- it never dimmed and nothing in the chain could change it -- so it had no
    // business among paths whose two colours exist entirely to express occupancy. OvertoneComponent
    // draws it now, over both the children it spans.
}

void EffectsStripComponent::addArrowhead(juce::Path& path, const juce::Point<float> tip,
                                         const bool pointingUp) const
{
    const float length = (float) config.getArrowLength();
    const float halfWidth = (float) config.getArrowWidth();

    path.startNewSubPath(tip);

    if (pointingUp)
    {
        path.lineTo(tip.x - halfWidth, tip.y + length);
        path.startNewSubPath(tip);
        path.lineTo(tip.x + halfWidth, tip.y + length);
    }
    else
    {
        path.lineTo(tip.x + length, tip.y - halfWidth);
        path.startNewSubPath(tip);
        path.lineTo(tip.x + length, tip.y + halfWidth);
    }
}

void EffectsStripComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colors = ColorManager::getInstance();

    // Only the flow. Every slot draws its own box and its own empty state now, where this used to
    // paint five placeholders -- so a placeholder here would be a second drawing of the same thing.
    const juce::PathStrokeType stroke(config.getPathThickness(),
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded);

    g.setColour(colors.get(factory.getStateColorConfig(config.getPathInactiveKey()).getBase()));
    g.strokePath(inactiveFlow, stroke);

    g.setColour(colors.get(factory.getStateColorConfig(config.getPathKey()).getBase()));
    g.strokePath(activeFlow, stroke);
}
