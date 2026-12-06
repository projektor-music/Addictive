/*
  ==============================================================================

    ManualModeOverlayComponent.cpp
    Created: 4 Oct 2026 11:02:55pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualModeOverlayComponent.h"

#include <map>

#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualModeController.h"

//==============================================================================

namespace
{
    const ManualConfig& manualConfig()
    {
        return ConfigFactory::getInstance().getManualConfig(ConfigKeys::Manual);
    }

    void collectDescendants(juce::Component& root, const juce::Component* excluded, std::vector<juce::Component*>& out)
    {
        for (auto* child : root.getChildren())
        {
            if (child == excluded)
                continue;

            out.push_back(child);
            collectDescendants(*child, excluded, out);
        }
    }

    using WindowList = std::vector<std::pair<const juce::Component*, juce::Rectangle<int>>>;

    /** The first FloatingLayerComponent under `root`, or nullptr. */
    FloatingLayerComponent* findFloatingLayer(juce::Component& root)
    {
        for (auto* child : root.getChildren())
        {
            if (auto* layer = dynamic_cast<FloatingLayerComponent*>(child))
                return layer;

            if (auto* found = findFloatingLayer(*child))
                return found;
        }

        return nullptr;
    }

    /** Every visible child of `layer` in back-to-front order, with its bounds in `editor`'s coordinates. */
    WindowList windowsOf(const FloatingLayerComponent* layer, juce::Component& editor)
    {
        WindowList windows;

        if (layer == nullptr)
            return windows;

        for (const auto* child : layer->getChildren())
            if (child->isVisible())
                windows.emplace_back(child, editor.getLocalArea(child, child->getLocalBounds()));

        return windows;
    }

    /** The bounds of every window in front of `component`: all of them when it is in none, else those after its own. */
    std::vector<juce::Rectangle<int>> occludersFor(const juce::Component& component, const WindowList& windows)
    {
        size_t first = 0;

        for (size_t index = 0; index < windows.size(); ++index)
        {
            if (windows[index].first == &component || windows[index].first->isParentOf(&component))
            {
                first = index + 1;
                break;
            }
        }

        std::vector<juce::Rectangle<int>> occluders;

        for (size_t index = first; index < windows.size(); ++index)
            occluders.push_back(windows[index].second);

        return occluders;
    }
}

//==============================================================================

ManualModeOverlayComponent::ManualModeOverlayComponent(ManualModeController& controllerToServe,
                                                       juce::Component& editorToCover)
    : controller(controllerToServe), editor(editorToCover)
{
}

void ManualModeOverlayComponent::setRefreshing(bool shouldRefresh)
{
    if (! shouldRefresh)
    {
        stopTimer();
        return;
    }

    refreshOutlines();
    startTimerHz(juce::jmax(1, manualConfig().getOverlayRefreshHz()));
}

void ManualModeOverlayComponent::refreshOutlines()
{
    const auto& library = controller.getLibrary();
    const auto level = controller.getLevel();

    std::vector<juce::Component*> components;
    collectDescendants(editor, this, components);

    const auto windows = windowsOf(findFloatingLayer(editor), editor);

    // Keyed by anchor and parent, so the elements of one array outline as one region.
    std::map<std::pair<juce::String, const juce::Component*>,
             std::pair<juce::Rectangle<int>, std::vector<juce::Rectangle<int>>>> merged;
    std::vector<std::pair<juce::String, const juce::Component*>> order;

    for (auto* component : components)
    {
        if (! FloatingLayerComponent::isVisibleThroughParents(component) || ManualAnchor::isWithinChrome(component))
            continue;

        const auto anchor = ManualAnchor::of(*component);
        if (anchor.isEmpty())
            continue;

        const auto* entry = library.find(anchor);
        // Chapters outline too, so a background that opens an overview shows where it does.
        if (entry == nullptr || ! entry->isDocumentedAt(level))
            continue;

        // Clipped by every ancestor, so an element scrolled out of a viewport draws no outline.
        auto area = editor.getLocalArea(component, component->getLocalBounds());
        for (auto* parent = component->getParentComponent(); parent != nullptr && parent != &editor;
             parent = parent->getParentComponent())
            area = area.getIntersection(editor.getLocalArea(parent, parent->getLocalBounds()));

        if (area.isEmpty())
            continue;

        const std::pair<juce::String, const juce::Component*> key { anchor, component->getParentComponent() };
        if (const auto it = merged.find(key); it != merged.end())
        {
            it->second.first = it->second.first.getUnion(area);
        }
        else
        {
            // Taken from the key's first component, since every member of a key shares a parent.
            merged.emplace(key, std::make_pair(area, occludersFor(*component, windows)));
            order.push_back(key);
        }
    }

    std::vector<Outline> fresh;
    fresh.reserve(order.size());
    for (const auto& key : order)
    {
        auto& [area, occluders] = merged[key];

        // Dropped when covered completely, so it cannot be hovered invisibly.
        juce::RectangleList<int> visible(area);
        for (const auto& occluder : occluders)
            visible.subtract(occluder);

        if (visible.isEmpty())
            continue;

        fresh.push_back({ key.first, area, std::move(occluders) });
    }

    if (fresh != outlines)
    {
        outlines = std::move(fresh);
        repaint();
    }
}

bool ManualModeOverlayComponent::hitTest(int x, int y)
{
    // The tooltip lives on this overlay, so a press on it always lands here.
    for (auto* child : getChildren())
        if (child->isVisible() && child->getBounds().contains(x, y))
            return true;

    auto* target = editorComponentAt({ x, y });
    return target == nullptr || ! ManualAnchor::isWithinChrome(target);
}

void ManualModeOverlayComponent::paint(juce::Graphics& g)
{
    const auto& config = manualConfig();
    const auto& colours = ConfigFactory::getInstance().getStateColorConfig(config.getOverlayOutlineKey());

    for (const auto& outline : outlines)
    {
        juce::Graphics::ScopedSaveState state(g);

        for (const auto& occluder : outline.occluders)
            g.excludeClipRegion(occluder);

        const bool hovered = outline.anchor == hoveredAnchor;
        g.setColour(colours.getColor(hovered ? std::optional(StateColorConfig::State::Hover) : std::nullopt));
        g.drawRect(outline.area.toFloat(), hovered ? config.getOverlayHoverOutlineWidth() : config.getOverlayOutlineWidth());
    }
}

void ManualModeOverlayComponent::mouseMove(const juce::MouseEvent& e)
{
    auto* target = editorComponentAt(e.getPosition());
    const auto anchor = target != nullptr ? controller.resolveAnchor(*target) : juce::String();

    if (anchor != hoveredAnchor)
    {
        const auto previous = hoveredAnchor;
        hoveredAnchor = anchor;
        repaintOutlinesFor(previous);
        repaintOutlinesFor(hoveredAnchor);
    }
}

void ManualModeOverlayComponent::mouseExit(const juce::MouseEvent&)
{
    if (hoveredAnchor.isNotEmpty())
    {
        const auto previous = hoveredAnchor;
        hoveredAnchor.clear();
        repaintOutlinesFor(previous);
    }
}

void ManualModeOverlayComponent::mouseDown(const juce::MouseEvent& e)
{
    // A right-click never opens an entry; it only closes the one showing.
    if (e.mods.isPopupMenu())
    {
        controller.closeTooltip();
        return;
    }

    if (auto* target = editorComponentAt(e.getPosition()))
        controller.toggleEntryFor(*target);
    else
        controller.closeTooltip();
}

void ManualModeOverlayComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (auto* target = editorComponentAt(e.getPosition()))
        target->mouseWheelMove(e.getEventRelativeTo(target), wheel);
}

juce::Component* ManualModeOverlayComponent::editorComponentAt(juce::Point<int> position) const
{
    return componentBeneath(editor, editor.getLocalPoint(this, position), this);
}

void ManualModeOverlayComponent::repaintOutlinesFor(const juce::String& anchor)
{
    // A full repaint here repaints the whole editor beneath the overlay on every hover change.
    const auto grow = juce::roundToInt(std::ceil(manualConfig().getOverlayHoverOutlineWidth())) + 1;

    for (const auto& outline : outlines)
        if (outline.anchor == anchor)
            repaint(outline.area.expanded(grow));
}

juce::Component* ManualModeOverlayComponent::componentBeneath(juce::Component& root, juce::Point<int> point,
                                                              const juce::Component* excluded)
{
    // Front to back, which is reverse child order; hitTest() is where JUCE applies getInterceptsMouseClicks().
    for (int i = root.getNumChildComponents(); --i >= 0;)
    {
        auto* child = root.getChildComponent(i);

        if (child == excluded || ! child->isVisible())
            continue;

        const auto local = child->getLocalPoint(&root, point);
        if (child->getLocalBounds().contains(local) && child->hitTest(local.x, local.y))
            return componentBeneath(*child, local, excluded);
    }

    return &root;
}
