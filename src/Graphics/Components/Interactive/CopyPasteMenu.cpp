/*
  ==============================================================================

    CopyPasteMenu.cpp
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "CopyPasteMenu.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/Navigable.h"

//==============================================================================
std::vector<MenuNode> CopyPasteMenu::nodes(const bool canPaste)
{
    MenuNode copy { "Copy", copyId, {} };
    MenuNode paste { "Paste", pasteId, {} };
    MenuNode pasteWithModulation { "Paste with modulation", pasteWithModulationId, {} };

    paste.enabled = canPaste;
    pasteWithModulation.enabled = canPaste;

    return { copy, paste, pasteWithModulation };
}

bool CopyPasteMenu::dispatch(const juce::String& id) const
{
    if (id == copyId)
    {
        if (auto callback = onCopy)
            callback();

        return true;
    }

    if (id == pasteId || id == pasteWithModulationId)
    {
        if (auto callback = onPaste)
            callback(id == pasteWithModulationId);

        return true;
    }

    return false;
}

void CopyPasteMenu::toggleFor(juce::Component& anchor, const juce::Rectangle<int> area)
{
    if (menu == nullptr)
    {
        menu = std::make_unique<MenuListComponent>(
            ConfigFactory::getInstance().getMenuDropdownConfig(ConfigKeys::CardMenuDropdown));
        menu->onDismiss = [this] { menu->hide(); };
    }

    if (menu->isShowing())
    {
        menu->hide();
        return;
    }

    auto entries = showsClipboard ? nodes(canPaste && canPaste()) : std::vector<MenuNode> {};

    if (extraNodes)
        for (auto& node : extraNodes())
            entries.push_back(std::move(node));

    menu->setNodes(entries, [this](const juce::String& id, const bool keepOpen)
    {
        if (! keepOpen)
            menu->hide();

        if (! dispatch(id) && onExtraChosen)
            onExtraChosen(id);
    });

    if (menu->showBelow(anchor, area) && Navigable::isKeyboardActivationInProgress())
        menu->beginKeyboardNavigation();
}
