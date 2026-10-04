/*
  ==============================================================================

    NavigationRegionComponent.cpp
    Created: 4 Oct 2026 5:15:26pm
    Author:  Projektor

  ==============================================================================
*/

#include "NavigationRegionComponent.h"

//==============================================================================

NavigationRegionComponent::NavigationRegionComponent(std::function<std::vector<juce::Component*>()> membersToList)
    : members(std::move(membersToList))
{
    setInterceptsMouseClicks(false, false);
    setNavigationRole(Role::Level);
}

std::vector<Navigable*> NavigationRegionComponent::getNavigationChildren()
{
    std::vector<Navigable*> children;

    for (auto* member : members())
        if (member != nullptr && member->isVisible())
            appendResolved(*member, children);

    return children;
}
