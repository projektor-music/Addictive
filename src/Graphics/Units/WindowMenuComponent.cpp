/*
  ==============================================================================

    WindowMenuComponent.cpp
    Created: 18 Oct 2026 10:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "WindowMenuComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The list glyph the console's and preset browser's menu buttons already use. */
    constexpr juce::juce_wchar iconList = 0xE2F0;
}

WindowMenuComponent::WindowMenuComponent(const ConfigKeys::ButtonIconType buttonKey,
                                         const ConfigKeys::MenuDropdownType menuKey)
{
    button = std::make_unique<ButtonIconComponent>(buttonKey, juce::String::charToString(iconList));
    button->setTitle("Window Menu");
    ManualAnchor::set(*button, ManualAnchors::windowMenu);
    button->onClick = [this] { toggleMenu(); };
    addAndMakeVisible(button.get());

    menu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(menuKey));
    menu->onDismiss = [this] { menu->hide(); };
}

WindowMenuComponent::~WindowMenuComponent()
{
    menu->hide();
}

void WindowMenuComponent::setEntries(std::vector<MenuNode> newEntries,
                                     std::function<void(const juce::String& id)> newChosen)
{
    entries = std::move(newEntries);
    chosen = std::move(newChosen);

    menu->setNodes(entries, [this](const juce::String& id, bool)
    {
        // Hidden first and called through a copy, because a chosen action may destroy this menu.
        menu->hide();

        if (const auto handler = chosen)
            handler(id);
    });
}

void WindowMenuComponent::resized()
{
    button->setBounds(getLocalBounds());
}

void WindowMenuComponent::toggleMenu()
{
    if (menu->isShowing())
    {
        menu->hide();
        return;
    }

    menu->showBelow(*button, button->getLocalBounds());
}
