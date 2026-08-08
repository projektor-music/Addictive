/*
  ==============================================================================

    MenuListComponent.cpp
    Created: 8 Aug 2026 5:22:10pm
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuListComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
// OutsideClickWatcher

MenuListComponent::OutsideClickWatcher::OutsideClickWatcher(MenuListComponent& owner)
    : owner(owner)
{
}

MenuListComponent::OutsideClickWatcher::~OutsideClickWatcher()
{
    stop();
}

void MenuListComponent::OutsideClickWatcher::start()
{
    if (listening) return;
    juce::Desktop::getInstance().addGlobalMouseListener(this);
    listening = true;
}

void MenuListComponent::OutsideClickWatcher::stop()
{
    if (!listening) return;
    juce::Desktop::getInstance().removeGlobalMouseListener(this);
    listening = false;
}

void MenuListComponent::OutsideClickWatcher::mouseDown(const juce::MouseEvent& event)
{
    // Compared in screen coordinates, because this fires for clicks anywhere on the desktop and
    // there is no shared parent to convert through. Two exclusions, both of which have their own
    // handler that would otherwise be fought with:
    auto screenPos = event.getScreenPosition();

    // A row's own click selects, which closes the list anyway.
    if (owner.getScreenBounds().contains(screenPos))
        return;

    // Whatever opened the list -- a trigger's own mouseUp toggles.
    if (owner.anchorComponent != nullptr && owner.anchorComponent->getScreenBounds().contains(screenPos))
        return;

    if (owner.onDismiss)
        owner.onDismiss();
}

//==============================================================================
// MenuListComponent

MenuListComponent::MenuListComponent(const MenuDropdownConfig& dropdownConfig)
    : dropdownConfig(dropdownConfig),
      itemConfig(ConfigFactory::getInstance().getMenuItemConfig(dropdownConfig.getItemKey())),
      outsideClickWatcher(*this)
{
}

MenuListComponent::~MenuListComponent()
{
    // Must run before member destruction: it detaches this list from whatever it was floating over,
    // which would otherwise be left holding a pointer to a destroyed child, and stops the global
    // mouse listener while this object is still a valid target for it.
    hide();
}

void MenuListComponent::rebuildRows(const std::vector<juce::String>& items,
                                    const std::function<void(int)>& rowClicked)
{
    // Safe to drop the rows without removing them as children first: each one detaches itself from
    // this component in its own destructor, which juce::Component's base does.
    rows.clear();
    for (int i = 0; i < (int) items.size(); ++i)
    {
        auto row = std::make_unique<MenuItemComponent>(dropdownConfig.getItemKey(), items[(size_t) i], i);
        row->onClick = [rowClicked, i]() { rowClicked(i); };
        addAndMakeVisible(row.get());
        rows.push_back(std::move(row));
    }
    resized();
}

int MenuListComponent::getPreferredHeight() const
{
    return itemConfig.getRowHeight() * (int) rows.size();
}

bool MenuListComponent::showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)
{
    auto* top = anchor.getTopLevelComponent();
    if (top == &anchor) return false;

    anchorComponent = &anchor;
    setBounds(top->getLocalArea(&anchor, anchorLocalArea));
    top->addAndMakeVisible(this);
    toFront(false);
    outsideClickWatcher.start();
    showing = true;
    return true;
}

void MenuListComponent::hide()
{
    if (!showing) return;
    outsideClickWatcher.stop();
    if (auto* parent = getParentComponent())
        parent->removeChildComponent(this);
    anchorComponent = nullptr;
    showing = false;
}

void MenuListComponent::updateBoundsFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)
{
    if (!showing) return;

    auto* top = anchor.getTopLevelComponent();
    if (top == &anchor) return;

    setBounds(top->getLocalArea(&anchor, anchorLocalArea));
}

void MenuListComponent::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(dropdownConfig.getListBackgroundKey()).getBase()));
    g.setColour(ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(dropdownConfig.getListOutlineKey()).getBase()));
    g.drawRect(getLocalBounds(), (int) dropdownConfig.getOutlineWidth());
}

void MenuListComponent::resized()
{
    int y = 0;
    for (auto& row : rows)
    {
        row->setBounds(0, y, getWidth(), itemConfig.getRowHeight());
        y += itemConfig.getRowHeight();
    }
}
