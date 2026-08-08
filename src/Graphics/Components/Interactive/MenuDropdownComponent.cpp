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
// MenuDropdownComponent

MenuDropdownComponent::MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items,
                                             int initialSelectedIndex)
    : config(ConfigFactory::getInstance().getMenuDropdownConfig(key)),
      items(std::move(items)), selectedIndex(initialSelectedIndex)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);

    onClick = [this] { toggle(); };

    list = std::make_unique<MenuListComponent>(config);
    list->setNodes(makeFlatMenu(this->items), [this](const juce::String& id) { selectById(id); });

    // The list reports an outside click rather than closing itself, because closing is only half of
    // what has to happen here -- the trigger repaints too.
    list->onDismiss = [this] { close(); };
}

MenuDropdownComponent::~MenuDropdownComponent()
{
    // Must run before member destruction, so `onDismiss` cannot fire into a half-destroyed
    // dropdown. The list's own destructor detaches it from the top-level component and stops the
    // global mouse listener; this only has to make sure it happens while `this` is still valid.
    close();
}

void MenuDropdownComponent::setItems(std::vector<juce::String> newItems)
{
    items = std::move(newItems);
    if (selectedIndex >= (int) items.size())
        selectedIndex = items.empty() ? -1 : 0;
    list->setNodes(makeFlatMenu(items), [this](const juce::String& id) { selectById(id); });
    if (isOpened())
        updateListBounds();
    repaint();
}

juce::String MenuDropdownComponent::getSelectedText() const
{
    if (selectedIndex < 0 || selectedIndex >= (int) items.size())
        return {};
    return items[(size_t) selectedIndex];
}

bool MenuDropdownComponent::isOpened() const
{
    return list->isShowing();
}

void MenuDropdownComponent::open()
{
    if (isOpened()) return;

    // showFor() refuses when this trigger has no parent -- see MenuListComponent. Only repaint if it
    // actually opened, so a refused open cannot leave the trigger drawn as though it had.
    if (list->showFor(*this, listAreaInLocalSpace()))
        repaint();
}

void MenuDropdownComponent::close()
{
    if (!isOpened()) return;
    list->hide();
    repaint();
}

void MenuDropdownComponent::toggle()
{
    if (isOpened()) close(); else open();
}

void MenuDropdownComponent::selectById(const juce::String& id)
{
    // The list reports the id it was given, and makeFlatMenu() uses each label as its own id -- so
    // for this flat menu the id is the label, and the index is where that label sits. Temporary:
    // once this class's own onSelect carries an id, there is nothing left to map.
    for (int i = 0; i < (int) items.size(); ++i)
    {
        if (items[(size_t) i] == id)
        {
            selectItem(i);
            return;
        }
    }
}

void MenuDropdownComponent::selectItem(int index)
{
    selectedIndex = index;
    close();
    if (onSelect)
        onSelect(index);
    repaint();
}

juce::Rectangle<int> MenuDropdownComponent::listAreaInLocalSpace() const
{
    // Hung off the border box, not getLocalBounds(): the list must line up with the visible trigger
    // rather than with the margin band around it, or it would sit wider and lower than what the user
    // actually clicked. Returned in this component's own coordinates -- converting to the top level
    // is the list's job, since it is the thing that floats.
    const auto border = getBorderBounds();
    return { border.getX(), border.getBottom(), border.getWidth(), list->getPreferredHeight() };
}

void MenuDropdownComponent::updateListBounds()
{
    list->updateBoundsFor(*this, listAreaInLocalSpace());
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
    g.drawText(getSelectedText(), getContentBounds(), juce::Justification::centredLeft, true);
}

void MenuDropdownComponent::resized()
{
    if (isOpened())
        updateListBounds();
}

void MenuDropdownComponent::moved()
{
    if (isOpened())
        updateListBounds();
}
