/*
  ==============================================================================

    MenuDropdownComponent.cpp
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuDropdownComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================
// ListHolder

MenuDropdownComponent::ListHolder::ListHolder(const MenuDropdownConfig& dropdownConfig)
    : dropdownConfig(dropdownConfig),
      itemConfig(ConfigFactory::getInstance().getMenuItemConfig(dropdownConfig.getItemKey()))
{
}

MenuDropdownComponent::ListHolder::~ListHolder()
{
}

void MenuDropdownComponent::ListHolder::rebuildRows(const std::vector<juce::String>& newItems,
                                                     const std::function<void(int)>& rowClicked)
{
    rows.clear(); // each MenuItemComponent detaches itself from this in its own destructor
    for (int i = 0; i < (int) newItems.size(); ++i)
    {
        auto row = std::make_unique<MenuItemComponent>(dropdownConfig.getItemKey(), newItems[(size_t) i], i);
        row->onClick = [rowClicked, i]() { rowClicked(i); };
        addAndMakeVisible(row.get());
        rows.push_back(std::move(row));
    }
    resized();
}

int MenuDropdownComponent::ListHolder::getPreferredHeight() const
{
    return itemConfig.getRowHeight() * (int) rows.size();
}

void MenuDropdownComponent::ListHolder::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(dropdownConfig.getListBackgroundKey()).getBase()));
    g.setColour(ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(dropdownConfig.getListOutlineKey()).getBase()));
    g.drawRect(getLocalBounds(), (int) dropdownConfig.getOutlineWidth());
}

void MenuDropdownComponent::ListHolder::resized()
{
    int y = 0;
    for (auto& row : rows)
    {
        row->setBounds(0, y, getWidth(), itemConfig.getRowHeight());
        y += itemConfig.getRowHeight();
    }
}

//==============================================================================
// OutsideClickWatcher

MenuDropdownComponent::OutsideClickWatcher::OutsideClickWatcher(MenuDropdownComponent& owner)
    : owner(owner)
{
}

MenuDropdownComponent::OutsideClickWatcher::~OutsideClickWatcher()
{
    stop();
}

void MenuDropdownComponent::OutsideClickWatcher::start()
{
    if (listening) return;
    juce::Desktop::getInstance().addGlobalMouseListener(this);
    listening = true;
}

void MenuDropdownComponent::OutsideClickWatcher::stop()
{
    if (!listening) return;
    juce::Desktop::getInstance().removeGlobalMouseListener(this);
    listening = false;
}

void MenuDropdownComponent::OutsideClickWatcher::mouseDown(const juce::MouseEvent& event)
{
    auto screenPos = event.getScreenPosition();
    if (owner.getScreenBounds().contains(screenPos))
        return; // click landed on the trigger itself — its own mouseUp handles toggling
    if (owner.list != nullptr && owner.list->getScreenBounds().contains(screenPos))
        return; // click landed inside the open list — row handling manages selection
    owner.close();
}

//==============================================================================
// MenuDropdownComponent

MenuDropdownComponent::MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items,
                                             int initialSelectedIndex)
    : config(ConfigFactory::getInstance().getMenuDropdownConfig(key)),
      items(std::move(items)), selectedIndex(initialSelectedIndex),
      outsideClickWatcher(*this)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);

    list = std::make_unique<ListHolder>(config);
    list->rebuildRows(this->items, [this](int index) { selectItem(index); });
}

MenuDropdownComponent::~MenuDropdownComponent()
{
    close(); // detaches `list` from the top-level component and stops the global listener
             // before member destruction runs.
}

void MenuDropdownComponent::setItems(std::vector<juce::String> newItems)
{
    items = std::move(newItems);
    if (selectedIndex >= (int) items.size())
        selectedIndex = items.empty() ? -1 : 0;
    list->rebuildRows(items, [this](int index) { selectItem(index); });
    if (opened)
        updateListBounds();
    repaint();
}

juce::String MenuDropdownComponent::getSelectedText() const
{
    if (selectedIndex < 0 || selectedIndex >= (int) items.size())
        return {};
    return items[(size_t) selectedIndex];
}

void MenuDropdownComponent::open()
{
    if (opened) return;
    auto* top = getTopLevelComponent();
    if (top == this) return; // not yet placed in a real component hierarchy — nothing to reparent onto

    updateListBounds();
    top->addAndMakeVisible(list.get());
    list->toFront(false);
    outsideClickWatcher.start();
    opened = true;
    repaint();
}

void MenuDropdownComponent::close()
{
    if (!opened) return;
    outsideClickWatcher.stop();
    if (auto* parent = list->getParentComponent())
        parent->removeChildComponent(list.get());
    opened = false;
    repaint();
}

void MenuDropdownComponent::toggle()
{
    if (opened) close(); else open();
}

void MenuDropdownComponent::selectItem(int index)
{
    selectedIndex = index;
    close();
    if (onSelect)
        onSelect(index);
    repaint();
}

void MenuDropdownComponent::updateListBounds()
{
    auto* top = getTopLevelComponent();
    if (top == this) return;

    juce::Rectangle<int> localListArea(0, getHeight(), getWidth(), list->getPreferredHeight());
    list->setBounds(top->getLocalArea(this, localListArea));
}

juce::Colour MenuDropdownComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    const auto& stateColors = ConfigFactory::getInstance().getStateColorConfig(key);
    switch (currentState())
    {
        case State::Select: return ColorManager::getInstance().get(stateColors.getSelect());
        case State::Hover:  return ColorManager::getInstance().get(stateColors.getHover());
        default:            return ColorManager::getInstance().get(stateColors.getBase());
    }
}

void MenuDropdownComponent::mouseDown(const juce::MouseEvent& event) { pressed = true; repaint(); }

void MenuDropdownComponent::mouseUp(const juce::MouseEvent& event)
{
    pressed = false;
    toggle();
    repaint();
}

void MenuDropdownComponent::mouseEnter(const juce::MouseEvent& event) { hovering = true; repaint(); }
void MenuDropdownComponent::mouseExit(const juce::MouseEvent& event)  { hovering = false; repaint(); }

void MenuDropdownComponent::paint(juce::Graphics& g)
{
    g.fillAll(resolveColor(config.getBackgroundKey()));

    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    g.setColour(resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText(getSelectedText(), getLocalBounds().withTrimmedLeft(config.getTextOffset()),
               juce::Justification::centredLeft, true);
}

void MenuDropdownComponent::resized()
{
    if (opened)
        updateListBounds();
}

void MenuDropdownComponent::moved()
{
    if (opened)
        updateListBounds();
}
