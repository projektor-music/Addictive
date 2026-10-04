/*
  ==============================================================================

    NavigationRegionComponent.h
    Created: 4 Oct 2026 5:15:26pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    A mouse-transparent level over components that share no common parent of their own, such as the
    tab row's buttons and the preset browser.

    Its children are whatever `members` returns at the moment of asking, each resolved through
    Navigable::appendResolved(), so a member hidden later simply drops out.
    Threading: message thread only.
*/
class NavigationRegionComponent  : public BaseComponent
{
public:
    /** `members` is asked afresh on every query; the components it returns must outlive this. */
    explicit NavigationRegionComponent(std::function<std::vector<juce::Component*>()> members);

    /** Every visible member, resolved to its stops. */
    [[nodiscard]] std::vector<Navigable*> getNavigationChildren() override;

private:
    std::function<std::vector<juce::Component*>()> members;
};
