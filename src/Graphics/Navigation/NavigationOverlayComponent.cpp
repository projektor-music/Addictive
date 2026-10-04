/*
  ==============================================================================

    NavigationOverlayComponent.cpp
    Created: 4 Oct 2026 5:15:25pm
    Author:  Projektor

  ==============================================================================
*/

#include "NavigationOverlayComponent.h"

#include <cmath>

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"

//==============================================================================

NavigationOverlayComponent::NavigationOverlayComponent(NavigationController& controllerToDraw)
    : controller(controllerToDraw)
{
    setInterceptsMouseClicks(false, false);
    controller.onChanged = [this] { refresh(); };
}

NavigationOverlayComponent::~NavigationOverlayComponent()
{
    controller.onChanged = nullptr;
}

void NavigationOverlayComponent::refresh()
{
    auto* target = controller.getSelection().navigable;
    auto* component = target != nullptr ? &target->asNavigableComponent() : nullptr;

    if (component != watched.getComponent() || (component != nullptr && watcher == nullptr))
    {
        watcher.reset();
        watched = component;

        if (component != nullptr)
            watcher = std::make_unique<TargetWatcher>(*component, *this);
    }

    repaint();
}

void NavigationOverlayComponent::paint(juce::Graphics& g)
{
    if (! controller.isRingVisible())
        return;

    const auto selection = controller.getSelection();

    if (selection.navigable == nullptr)
        return;

    auto& component = selection.navigable->asNavigableComponent();

    if (! component.isShowing() || &component == getParentComponent())
        return;

    const auto bounds = getLocalArea(&component, NavigationController::localBoundsOf(selection)).toFloat();
    const float gap = (float) Constants::navigationRingGap;

    // A root region reaches the window's edge, where a ring drawn outside it would be cut off.
    const auto area = controller.isRootChild(selection) ? bounds.reduced(gap) : bounds.expanded(gap);

    const bool adjusting = controller.getMode() == NavigationController::Mode::Adjusting;

    // Clipped to every viewport above the target, widened by the ring's reach, so a stop scrolled
    // out of view never draws its ring over its neighbours.
    const int reach = Constants::navigationRingGap + (int) std::ceil(Constants::navigationRingAdjustWidth);

    for (auto* parent = component.getParentComponent(); parent != nullptr; parent = parent->getParentComponent())
        if (auto* viewport = dynamic_cast<juce::Viewport*>(parent))
            g.reduceClipRegion(getLocalArea(viewport, juce::Rectangle<int>(viewport->getMaximumVisibleWidth(),
                                                                           viewport->getMaximumVisibleHeight()))
                                   .expanded(reach));

    g.setColour(ColorManager::getInstance().get(adjusting ? ColorManager::Color_2 : ColorManager::Color_1));
    g.drawRoundedRectangle(area, Constants::navigationRingCornerRadius,
                           adjusting ? Constants::navigationRingAdjustWidth : Constants::navigationRingWidth);
}

NavigationOverlayComponent::TargetWatcher::TargetWatcher(juce::Component& target, NavigationOverlayComponent& ownerToRepaint)
    : juce::ComponentMovementWatcher(&target), owner(ownerToRepaint)
{
}

void NavigationOverlayComponent::TargetWatcher::componentMovedOrResized(bool, bool)
{
    owner.repaint();
}

void NavigationOverlayComponent::TargetWatcher::componentVisibilityChanged()
{
    owner.repaint();
}
