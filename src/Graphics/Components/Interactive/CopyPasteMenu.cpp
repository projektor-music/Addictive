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

    menu->setNodes(nodes(canPaste && canPaste()), [this](const juce::String& id, bool)
    {
        menu->hide();
        dispatch(id);
    });

    if (menu->showFor(anchor, area) && Navigable::isKeyboardActivationInProgress())
        menu->beginKeyboardNavigation();
}
