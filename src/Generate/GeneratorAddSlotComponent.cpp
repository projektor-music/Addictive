/*
  ==============================================================================

    GeneratorAddSlotComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorAddSlotComponent.h"

#include <vector>

#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Components/Interactive/CopyPasteMenu.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/Navigable.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // A leaf id rather than a positional index, for the reason the insert slot's menu uses them.
    const juce::String overtoneId { "overtone" };
}

//==============================================================================

GeneratorAddSlotComponent::GeneratorAddSlotComponent(const ConfigKeys::GeneratorAddSlotType key)
    : config(ConfigFactory::getInstance().getInsertSlotConfig(
          ConfigFactory::getInstance().getGeneratorAddSlotConfig(key).getInsertSlotKey()))
{
    setNavigationRole(Role::Leaf);
    setTitle("Add Generator");
    ManualAnchor::set(*this, ManualAnchors::generatorAdd);

    menu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(config.getPickerKey()));
    menu->onDismiss = [this] { menu->hide(); };
}

void GeneratorAddSlotComponent::paint(juce::Graphics& g)
{
    InsertSlotComponent::paintDummySquare(g, getSquareBounds(), config, isMouseOver());
}

bool GeneratorAddSlotComponent::hitTest(const int x, const int y)
{
    return getSquareBounds().contains(x, y);
}

void GeneratorAddSlotComponent::mouseEnter(const juce::MouseEvent&)
{
    repaint();
}

void GeneratorAddSlotComponent::mouseExit(const juce::MouseEvent&)
{
    repaint();
}

void GeneratorAddSlotComponent::mouseUp(const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        openMenu();
}

bool GeneratorAddSlotComponent::activate()
{
    openMenu();

    return true;
}

void GeneratorAddSlotComponent::openMenu()
{
    if (menu->isShowing())
    {
        menu->hide();
        return;
    }

    std::vector<MenuNode> nodes { MenuNode { "Overtone", overtoneId, {} } };

    // The two pastes and not Copy, since an empty slot has nothing to copy.
    if (canPaste && canPaste())
        for (const auto& node : CopyPasteMenu::nodes(true))
            if (node.id != CopyPasteMenu::copyId)
                nodes.push_back(node);

    menu->setNodes(nodes, [this](const juce::String& id, bool)
    {
        menu->hide();

        if (id == CopyPasteMenu::pasteId || id == CopyPasteMenu::pasteWithModulationId)
        {
            if (auto callback = onPasteChosen)
                callback(id == CopyPasteMenu::pasteWithModulationId);

            return;
        }

        if (onTypeChosen)
            onTypeChosen(GeneratorRoster::Type::Overtone);
    });

    if (menu->showFor(*this, getSquareBounds()) && Navigable::isKeyboardActivationInProgress())
        menu->beginKeyboardNavigation();
}

juce::Rectangle<int> GeneratorAddSlotComponent::getSquareBounds() const
{
    return getLocalBounds().withSizeKeepingCentre(config.getDummySquareSize(), config.getDummySquareSize());
}
