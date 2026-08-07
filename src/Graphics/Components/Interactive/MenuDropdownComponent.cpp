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
    // Safe to drop the rows without removing them as children first: each one detaches itself from
    // this component in its own destructor, which juce::Component's base does.
    rows.clear();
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
    // Compared in screen coordinates, because this fires for clicks anywhere on the desktop and
    // there is no shared parent to convert through. Two exclusions, both of which have their own
    // handler that would otherwise be fought with:
    auto screenPos = event.getScreenPosition();

    // The trigger's own mouseUp toggles.
    if (owner.getScreenBounds().contains(screenPos))
        return;

    // A row's own click selects, which closes the list anyway.
    if (owner.list != nullptr && owner.list->getScreenBounds().contains(screenPos))
        return;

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

    onClick = [this] { toggle(); };

    list = std::make_unique<ListHolder>(config);
    list->rebuildRows(this->items, [this](int index) { selectItem(index); });
}

MenuDropdownComponent::~MenuDropdownComponent()
{
    // Must run before member destruction: it detaches `list` from the top-level component, which
    // would otherwise be left holding a pointer to a destroyed child, and stops the global mouse
    // listener while this object is still a valid target for it.
    close();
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
    // getTopLevelComponent() returns `this` when the component has no parent, which is the normal
    // state during construction. There is nothing to reparent the list onto in that case, and
    // attaching it to ourselves would put it right back inside the clipping we are escaping.
    auto* top = getTopLevelComponent();
    if (top == this) return;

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

    // Hung off the border box, not getLocalBounds(): the list must line up with the visible trigger
    // rather than with the margin band around it, or it would sit wider and lower than what the user
    // actually clicked.
    const auto border = getBorderBounds();
    juce::Rectangle<int> localListArea(border.getX(), border.getBottom(),
                                       border.getWidth(), list->getPreferredHeight());
    list->setBounds(top->getLocalArea(this, localListArea));
}

void MenuDropdownComponent::paint(juce::Graphics& g)
{
    // Drawn inside the border box rather than getLocalBounds(), so the margin band stays empty --
    // fillAll() would flood it, which is the one call that silently defeats the box model.
    const auto border = getBorderBounds();

    g.setColour(resolveColor(config.getBackgroundKey()));
    g.fillRect(border);

    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(border.toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    // Read off this config, not the rows' MenuItemConfig, so the trigger's text and its rows' text
    // stay independently authorable.
    g.setColour(resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText(getSelectedText(), border.withTrimmedLeft(config.getTextOffset()),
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
