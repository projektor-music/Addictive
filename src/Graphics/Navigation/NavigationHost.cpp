/*
  ==============================================================================

    NavigationHost.cpp
    Created: 4 Oct 2026 8:54:46pm
    Author:  Projektor

  ==============================================================================
*/

#include "NavigationHost.h"

//==============================================================================

NavigationHost::~NavigationHost()
{
}

NavigationHost* NavigationHost::findFor(juce::Component& component)
{
    for (auto* c = &component; c != nullptr; c = c->getParentComponent())
        if (auto* host = dynamic_cast<NavigationHost*>(c))
            return host;

    return nullptr;
}
