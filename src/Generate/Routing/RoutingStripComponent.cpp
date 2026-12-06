/*
  ==============================================================================

    RoutingStripComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "RoutingStripComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/MixConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Util/CablePath.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Graphics/Util/CardShadow.h"

//==============================================================================

namespace
{
    /** How far from a cable a click or a hover still lands on it. */
    constexpr float cableReach = 6.0f;

    /** Divides the watcher's tick, as a toggle's watch does. */
    constexpr int watchRateDivisor = 4;

    /** The slots' label height in pixels. */
    constexpr float slotFontHeight = 11.0f;

    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

RoutingStripComponent::RoutingStripComponent(const ConfigKeys::RoutingStripType key, GeneratorCables& cablesToUse,
                                             DomainStateWatcher& watcherToUse)
    : config(ConfigFactory::getInstance().getRoutingStripConfig(key)), cables(cablesToUse), watcher(watcherToUse)
{
    ManualAnchor::set(*this, ManualAnchors::routingCables);
    setWantsKeyboardFocus(true);

    watcher.watch(this, cables.getHandle(), watchRateDivisor, [this] { refreshCables(); });
}

RoutingStripComponent::~RoutingStripComponent()
{
    watcher.unwatchAll(this);
}

void RoutingStripComponent::refreshCables()
{
    repaint();
}

void RoutingStripComponent::armFromKeyboard(const int generator)
{
    armedGenerator = generator;
    focusedSlot = 0;

    if (isShowing())
        grabKeyboardFocus();

    repaint();
}

juce::Rectangle<int> RoutingStripComponent::slotBounds(const int slot) const
{
    const int count = Constants::matrixSlotCount;

    // The authored gap until the tab is too short for it, and one pixel at the least.
    const int gap = juce::jlimit(1, config.getSlotGap(), (getHeight() - count * config.getSlotHeight()) / (count - 1));
    const int total = count * config.getSlotHeight() + (count - 1) * gap;
    const int x = getWidth() - config.getRightGap() - config.getSlotWidth();

    return { x, (getHeight() - total) / 2 + slot * (config.getSlotHeight() + gap), config.getSlotWidth(), config.getSlotHeight() };
}

juce::Point<float> RoutingStripComponent::dotCentre(const int slot, const int generator) const
{
    const auto feeding = cables.generatorsOn(slot);
    const auto found = std::find(feeding.begin(), feeding.end(), generator);
    const float index = (float) (found - feeding.begin());
    const float pitch = (float) (config.getDotSize() + config.getDotGap());
    const auto box = slotBounds(slot).toFloat();

    return { box.getX() - (float) config.getDotColumnWidth() * 0.5f,
             box.getCentreY() + (index - 0.5f * (float) ((int) feeding.size() - 1)) * pitch };
}

std::optional<std::pair<int, int>> RoutingStripComponent::cableAt(const juce::Point<float> point) const
{
    if (! nodePosition)
        return std::nullopt;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        const auto node = nodePosition(generator);

        if (! node.has_value())
            continue;

        for (const int slot : cables.slotsOf(generator))
        {
            juce::Point<float> nearest;
            CablePath::between(*node, dotCentre(slot, generator)).getNearestPoint(point, nearest);

            if (nearest.getDistanceFrom(point) <= cableReach)
                return std::pair { generator, slot };
        }
    }

    return std::nullopt;
}

std::optional<int> RoutingStripComponent::slotAt(const juce::Point<float> point) const
{
    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        if (slotBounds(slot).withLeft(slotBounds(slot).getX() - config.getDotColumnWidth()).toFloat().contains(point))
            return slot;

    return std::nullopt;
}

std::optional<int> RoutingStripComponent::nodeAt(const juce::Point<float> point) const
{
    if (! nodePosition)
        return std::nullopt;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        if (const auto node = nodePosition(generator); node.has_value() && node->getDistanceFrom(point) <= (float) config.getNodeSize())
            return generator;

    return std::nullopt;
}

std::optional<std::pair<int, int>> RoutingStripComponent::dotAt(const juce::Point<float> point) const
{
    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        for (const int generator : cables.generatorsOn(slot))
            if (dotCentre(slot, generator).getDistanceFrom(point) <= (float) config.getDotSize())
                return std::pair { generator, slot };

    return std::nullopt;
}

bool RoutingStripComponent::hitTest(const int x, const int y)
{
    const auto point = juce::Point<int>(x, y).toFloat();

    return slotAt(point).has_value() || nodeAt(point).has_value() || cableAt(point).has_value();
}

void RoutingStripComponent::paint(juce::Graphics& g)
{
    const float nodeRadius = (float) config.getNodeSize() * 0.5f;
    const float dotRadius = (float) config.getDotSize() * 0.5f;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        const auto node = nodePosition ? nodePosition(generator) : std::nullopt;

        if (! node.has_value())
            continue;

        for (const int slot : cables.slotsOf(generator))
        {
            const bool condemned = deleteHighlight == std::pair { generator, slot };

            g.setColour(colourOf(condemned ? config.getCableDeleteKey() : config.getCableKey()));
            g.strokePath(CablePath::between(*node, dotCentre(slot, generator)), juce::PathStrokeType(config.getCableWidth()));

            g.setColour(colourOf(config.getDotKey()));
            g.fillEllipse(juce::Rectangle<float>(2.0f * dotRadius, 2.0f * dotRadius).withCentre(dotCentre(slot, generator)));
        }

        g.setColour(colourOf(config.getNodeKey()));
        g.fillEllipse(juce::Rectangle<float>(2.0f * nodeRadius, 2.0f * nodeRadius).withCentre(*node));
    }

    if (pending.has_value() && nodePosition)
    {
        if (const auto node = nodePosition(pending->generator); node.has_value())
        {
            g.setColour(colourOf(config.getCableKey()));
            g.strokePath(CablePath::between(*node, pending->point), juce::PathStrokeType(config.getCableWidth()));
        }
    }

    g.setFont(FontManager::getInstance().get(FontManager::Mono).withHeight(slotFontHeight));

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
    {
        const auto box = slotBounds(slot);
        const auto outline = box.toFloat().reduced(config.getSlotOutlineWidth() * 0.5f);

        CardShadow::paint(g, box.toFloat(), 0.0f);

        g.setColour(colourOf(config.getSlotBackgroundKey()));
        g.fillRect(box);

        const bool focused = armedGenerator >= 0 && slot == focusedSlot;

        g.setColour(colourOf(focused ? config.getFocusKey() : config.getSlotOutlineKey()));
        g.drawRect(outline, config.getSlotOutlineWidth());

        g.setColour(colourOf(config.getSlotTextKey()));
        g.drawText(MixConfigs::slotName(slot), box, juce::Justification::centred, false);
    }
}

void RoutingStripComponent::resized()
{
    repaint();
}

void RoutingStripComponent::mouseDown(const juce::MouseEvent& e)
{
    const auto point = e.position;
    pressedSlot = -1;

    if (e.mods.isAltDown())
    {
        if (const auto cable = cableAt(point))
            cables.disconnect(cable->first, cable->second);

        return;
    }

    if (const auto generator = nodeAt(point))
        pending = PendingCable { *generator, -1, point };
    else if (const auto dot = dotAt(point))
        pending = PendingCable { dot->first, dot->second, point };
    else if (const auto slot = slotAt(point))
        pressedSlot = *slot;

    repaint();
}

void RoutingStripComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (pending.has_value())
    {
        pending->point = e.position;
        repaint();
    }
}

void RoutingStripComponent::mouseUp(const juce::MouseEvent& e)
{
    if (pending.has_value())
    {
        const auto slot = slotAt(e.position);

        if (pending->fromSlot >= 0 && slot != pending->fromSlot)
            cables.disconnect(pending->generator, pending->fromSlot);

        if (slot.has_value())
            cables.connect(pending->generator, *slot);

        // A dot clicked rather than dragged opens its slot, as the box does.
        if (pending->fromSlot >= 0 && ! e.mouseWasDraggedSinceMouseDown() && onSlotClicked)
            onSlotClicked(pending->fromSlot);

        pending.reset();
        repaint();
        return;
    }

    if (pressedSlot >= 0 && slotAt(e.position) == pressedSlot && ! e.mouseWasDraggedSinceMouseDown() && onSlotClicked)
        onSlotClicked(pressedSlot);

    pressedSlot = -1;
}

void RoutingStripComponent::mouseMove(const juce::MouseEvent& e)
{
    updateDeleteHighlight(e.position, e.mods.isAltDown());
}

void RoutingStripComponent::mouseExit(const juce::MouseEvent&)
{
    updateDeleteHighlight({}, false);
}

void RoutingStripComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (onWheel)
        onWheel(e, wheel);
}

void RoutingStripComponent::modifierKeysChanged(const juce::ModifierKeys& modifiers)
{
    updateDeleteHighlight(getMouseXYRelative().toFloat(), modifiers.isAltDown());
}

void RoutingStripComponent::updateDeleteHighlight(const juce::Point<float> point, const bool altDown)
{
    const auto cable = altDown ? cableAt(point) : std::nullopt;

    if (cable != deleteHighlight)
    {
        deleteHighlight = cable;
        repaint();
    }
}

bool RoutingStripComponent::keyPressed(const juce::KeyPress& key)
{
    if (armedGenerator < 0)
        return false;

    if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
    {
        const int step = key == juce::KeyPress::upKey ? -1 : 1;

        focusedSlot = (focusedSlot + step + Constants::matrixSlotCount) % Constants::matrixSlotCount;
        repaint();
        return true;
    }

    if (key == juce::KeyPress::returnKey)
    {
        cables.connect(armedGenerator, focusedSlot);
        armedGenerator = -1;
        repaint();
        return true;
    }

    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        for (const int generator : cables.generatorsOn(focusedSlot))
            cables.disconnect(generator, focusedSlot);

        repaint();
        return true;
    }

    if (key == juce::KeyPress::escapeKey)
    {
        armedGenerator = -1;
        repaint();
        return true;
    }

    return false;
}
