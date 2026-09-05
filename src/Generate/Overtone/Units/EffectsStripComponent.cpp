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
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

EffectsStripComponent::EffectsStripComponent(const ConfigKeys::EffectsStripType key,
                                             ParameterRegistry& registryReference)
    : config(ConfigFactory::getInstance().getEffectsStripConfig(key)),
      registry(registryReference)
{
    lockedSlot = std::make_unique<HarmonicGlobalsComponent>(config.getLockedSlotKey(), registry);
    addAndMakeVisible(lockedSlot.get());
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
    return index == lockedSlotIndex;
}

void EffectsStripComponent::resized()
{
    lockedSlot->setBounds(getSlotBounds(lockedSlotIndex));

    // Rebuilt here rather than in paint(), so a repaint costs a stroke and not a rebuild. The paths
    // depend only on the bounds, which is exactly what has just changed.
    rebuildFlowPaths();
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

    // The placeholders first. They and the flow do not actually overlap -- the run lives in the
    // gutters only, because everything it would cross is covered by a slot -- so this order is not
    // load-bearing today. It is the order that stays correct if the stroke ever widens.
    for (int index = 0; index < slotCount; ++index)
        if (! isSlotOccupied(index))
            paintPlaceholder(g, getSlotBounds(index));

    const juce::PathStrokeType stroke(config.getPathThickness(),
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded);

    g.setColour(colors.get(factory.getStateColorConfig(config.getPathInactiveKey()).getBase()));
    g.strokePath(inactiveFlow, stroke);

    g.setColour(colors.get(factory.getStateColorConfig(config.getPathKey()).getBase()));
    g.strokePath(activeFlow, stroke);
}

void EffectsStripComponent::paintPlaceholder(juce::Graphics& g, const juce::Rectangle<int> bounds) const
{
    if (bounds.isEmpty())
        return;

    auto& factory = ConfigFactory::getInstance();
    auto& colors = ColorManager::getInstance();

    g.setColour(colors.get(factory.getStateColorConfig(config.getPlaceholderOutlineKey()).getBase()));
    g.drawRect(bounds);

    // Two strokes rather than a "+" glyph, so the mark does not depend on a font's plus being
    // centred in its advance width -- at 12px an off-centre glyph is visibly off-centre.
    g.setColour(colors.get(factory.getStateColorConfig(config.getPlaceholderIconKey()).getBase()));

    const auto centre = bounds.getCentre().toFloat();
    const float arm = (float) config.getPlaceholderIconSize() * 0.5f;

    g.drawLine(centre.x - arm, centre.y, centre.x + arm, centre.y, 1.0f);
    g.drawLine(centre.x, centre.y - arm, centre.x, centre.y + arm, 1.0f);
}
