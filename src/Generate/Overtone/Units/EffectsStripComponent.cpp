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
#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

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
                                             FloatingLayerComponent* floatingLayer)
    : config(ConfigFactory::getInstance().getEffectsStripConfig(key)),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference),
      library(libraryReference),
      layer(floatingLayer),
      chain(domainStateReference, registryReference)
{
    orderHandle = domainState.resolve(DomainStateConfigs::chainOrderID);
    occupantHandle = domainState.resolve(DomainStateConfigs::chainOccupantID);

    lockedSlot = std::make_unique<HarmonicGlobalsComponent>(config.getLockedSlotKey(), registry);
    addAndMakeVisible(lockedSlot.get());

    // One slot per BLOCK, built once. A reorder moves them across the bar rather than rebuilding
    // them, which is what makes a face as durable as the parameters behind it.
    for (int block = 0; block < insertSlotCount; ++block)
    {
        auto slot = std::make_unique<InsertSlotComponent>(config.getInsertSlotKey(), block, chain,
                                                          registry, domainState, watcher, library,
                                                          layer);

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
                                                         const int leftGutter,
                                                         const int gutterWidth) noexcept
{
    if (index < 0 || index >= slotCount)
        return {};

    // What is left for the slots themselves once the left gutter and the five between them are
    // taken. Clamped at zero rather than allowed negative: a layout pass runs before the first real
    // setBounds(), and a negative width turns a small picture into an assertion inside JUCE.
    const int usable = juce::jmax(0, content.getWidth() - leftGutter - (slotCount - 1) * gutterWidth);

    // Cumulative rather than repeated. `(usable * i) / slotCount` derives each edge from the whole
    // width, so the rounding error at every edge is bounded by one pixel and none of it carries
    // forward -- where subtracting a rounded-down width six times puts the entire shortfall on the
    // last slot. It is also what makes the six tile `content` exactly: the last edge is `usable`.
    const int leftEdge  = (usable * index)       / slotCount;
    const int rightEdge = (usable * (index + 1)) / slotCount;

    return { content.getX() + leftGutter + leftEdge + index * gutterWidth,
             content.getY(),
             rightEdge - leftEdge,
             content.getHeight() };
}

juce::Rectangle<int> EffectsStripComponent::getSlotBounds(const int index) const
{
    return slotBoundsIn(getContentBounds(), index, config.getLeftGutter(), config.getGutterWidth());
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

void EffectsStripComponent::resized()
{
    lockedSlot->setBounds(getSlotBounds(lockedSlotIndex));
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

void EffectsStripComponent::rebuildFlowPaths()
{
    activeFlow.clear();
    inactiveFlow.clear();

    const auto content = getContentBounds();

    if (content.isEmpty())
        return;

    const float centreY = (float) content.getCentreY();

    // The five gutters between the six slots. A gutter carries the OUTPUT of the slot to its RIGHT,
    // because the signal runs right to left -- so its colour is decided by that slot's occupancy,
    // and an empty slot shows as an unbroken dim run passing straight through it.
    for (int index = 0; index + 1 < slotCount; ++index)
    {
        const auto leftSlot = getSlotBounds(index);
        const auto rightSlot = getSlotBounds(index + 1);

        auto& path = isSlotOccupied(index + 1) ? activeFlow : inactiveFlow;

        const float from = (float) rightSlot.getX();
        const float to   = (float) leftSlot.getRight();

        path.startNewSubPath(from, centreY);
        path.lineTo(to, centreY);

        // One arrowhead per gutter rather than at a fixed spacing along the whole run. A fixed
        // spacing puts most of them under a slot, where they are covered by that slot's own
        // painting -- the gutter is the only place any of this is visible at all.
        addArrowhead(path, { (from + to) * 0.5f, centreY }, false);
    }

    // The up-turn, which is the whole reason this is one gesture rather than a row of arrows: it
    // leaves the locked slot, runs into the left gutter, and turns up out of the bar towards the
    // tuning panel and harmonic editor above. Always active, because slot 0 is never empty.
    const auto firstSlot = getSlotBounds(lockedSlotIndex);
    const float turnX = (float) content.getX() + (float) config.getLeftGutter() * 0.5f;
    const float radius = (float) config.getPathCornerRadius();

    activeFlow.startNewSubPath((float) firstSlot.getX(), centreY);
    activeFlow.lineTo(turnX + radius, centreY);

    if (radius > 0.0f)
        activeFlow.quadraticTo(turnX, centreY, turnX, centreY - radius);

    // To the component's own top edge rather than the content's: the flow is leaving the bar, so
    // stopping inside the padding would read as an arrow that gives up short of the border.
    activeFlow.lineTo(turnX, 0.0f);
    addArrowhead(activeFlow, { turnX, 0.0f }, true);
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
