/*
  ==============================================================================

    ModulatorAddCardComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulatorAddCardComponent.h"

#include <vector>

#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/Navigable.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // Leaf ids rather than positional indices, for the reason the insert slot's menu uses them.
    const juce::String lfoId { "lfo" };
    const juce::String envelopeId { "env" };
    const juce::String wheelId { "wheel" };
}

//==============================================================================

ModulatorAddCardComponent::ModulatorAddCardComponent(ModulatorRoster& rosterToUse)
    : roster(rosterToUse),
      config(ConfigFactory::getInstance().getInsertSlotConfig(ConfigKeys::InsertSlotComponent))
{
    setNavigationRole(Role::Leaf);
    setTitle("Add Modulator");
    ManualAnchor::set(*this, ManualAnchors::modulatorAdd);

    menu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(config.getPickerKey()));
    menu->onDismiss = [this] { menu->hide(); };
}

void ModulatorAddCardComponent::paint(juce::Graphics& g)
{
    InsertSlotComponent::paintDummySquare(g, getSquareBounds(), config, isMouseOver());
}

bool ModulatorAddCardComponent::hitTest(const int x, const int y)
{
    return getSquareBounds().contains(x, y);
}

void ModulatorAddCardComponent::mouseEnter(const juce::MouseEvent&)
{
    repaint();
}

void ModulatorAddCardComponent::mouseExit(const juce::MouseEvent&)
{
    repaint();
}

void ModulatorAddCardComponent::mouseUp(const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        openMenu();
}

bool ModulatorAddCardComponent::activate()
{
    openMenu();

    return true;
}

void ModulatorAddCardComponent::openMenu()
{
    if (menu->isShowing())
    {
        menu->hide();
        return;
    }

    const auto nodeFor = [this](const juce::String& label, const juce::String& id, const ModulatorRoster::Type type)
    {
        MenuNode node { label, id, {} };
        node.enabled = roster.canAdd(type);

        return node;
    };

    const std::vector<MenuNode> nodes { nodeFor("LFO", lfoId, ModulatorRoster::Type::Lfo),
                                        nodeFor("Envelope", envelopeId, ModulatorRoster::Type::Envelope),
                                        nodeFor("Mod Wheel", wheelId, ModulatorRoster::Type::ModWheel) };

    menu->setNodes(nodes, [this](const juce::String& id, bool)
    {
        const auto type = id == lfoId ? ModulatorRoster::Type::Lfo
                        : id == envelopeId ? ModulatorRoster::Type::Envelope
                                           : ModulatorRoster::Type::ModWheel;

        menu->hide();

        const auto added = roster.add(type);

        if (onAdded)
            onAdded(added);
    });

    if (menu->showFor(*this, getSquareBounds()) && Navigable::isKeyboardActivationInProgress())
        menu->beginKeyboardNavigation();
}

juce::Rectangle<int> ModulatorAddCardComponent::getSquareBounds() const
{
    return getLocalBounds().withSizeKeepingCentre(config.getDummySquareSize(), config.getDummySquareSize());
}
