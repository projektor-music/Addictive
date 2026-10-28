/*
  ==============================================================================

    MenuDropdownComponent.cpp
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuDropdownComponent.h"
#include "Graphics/Components/BoxPainter.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================
// MenuDropdownComponent

MenuDropdownComponent::MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> labels,
                                             int initialSelectedIndex)
    : MenuDropdownComponent(key, makeFlatMenu(labels),
                            // Each label is its own id in a flat menu, so an index selects by naming
                            // the label at it. Out of range yields an empty id, which shows a blank
                            // trigger rather than asserting -- the same thing an empty menu does.
                            initialSelectedIndex >= 0 && initialSelectedIndex < (int) labels.size()
                                ? labels[(size_t) initialSelectedIndex] : juce::String())
{
}

MenuDropdownComponent::MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<MenuNode> nodes,
                                             juce::String initialSelectedId)
    : config(ConfigFactory::getInstance().getMenuDropdownConfig(key)),
      nodes(std::move(nodes)), selectedId(std::move(initialSelectedId))
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    setNavigationRole(Role::Leaf);

    onClick = [this] { toggle(); };

    list = std::make_unique<MenuListComponent>(config);
    list->setNodes(this->nodes, [this](const juce::String& id, bool keepOpen) { selectId(id, keepOpen); });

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

void MenuDropdownComponent::setNodes(std::vector<MenuNode> newNodes)
{
    nodes = std::move(newNodes);

    // Selection is kept only if it still exists. Clearing rather than falling back to the first leaf
    // is deliberate: a trigger showing something the user never chose is worse than a blank one.
    if (findLeafById(nodes, selectedId) == nullptr)
        selectedId = {};

    list->setNodes(nodes, [this](const juce::String& id, bool keepOpen) { selectId(id, keepOpen); });
    if (isOpened())
        updateListBounds();
    repaint();
}

void MenuDropdownComponent::setItems(std::vector<juce::String> labels)
{
    setNodes(makeFlatMenu(labels));
}

void MenuDropdownComponent::setSelectedId(const juce::String& id)
{
    if (id == selectedId || findLeafById(nodes, id) == nullptr)
        return;

    selectedId = id;

    // Told to the list as well, not only kept here. An open list positions and scrolls against the
    // selection, so a push arriving while it is open would otherwise be a trigger and a list
    // disagreeing about what is selected until the next open.
    list->setSelectedId(selectedId);

    repaint();
}

juce::String MenuDropdownComponent::getSelectedText() const
{
    if (const auto* node = findLeafById(nodes, selectedId))
        return node->label;
    return {};
}

bool MenuDropdownComponent::activate()
{
    toggle();

    if (isOpened())
        list->beginKeyboardNavigation();

    return true;
}

void MenuDropdownComponent::setTriggerText(std::optional<juce::String> text)
{
    triggerText = std::move(text);
    repaint();
}

juce::String MenuDropdownComponent::getTriggerText() const
{
    return triggerText.value_or(getSelectedText());
}

bool MenuDropdownComponent::isOpened() const
{
    return list->isShowing();
}

void MenuDropdownComponent::open()
{
    if (isOpened()) return;

    if (onBeforeOpen)
        onBeforeOpen();

    // Pushed on every open rather than kept in sync from every writer: this is the one moment the
    // list needs it, and reading it here means no path can change the selection without the next
    // opening seeing it -- including changes made while the menu was closed.
    list->setSelectedId(selectedId);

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

void MenuDropdownComponent::selectId(const juce::String& id, const bool keepOpen)
{
    selectedId = id;

    // Matters only for a keep-open leaf, which leaves the menu on screen: a submenu opened after
    // that would otherwise still be positioning against the previous selection. Nothing scrolls as
    // a result of this call -- the list only acts on the id when a list opens.
    list->setSelectedId(selectedId);

    // A keep-open leaf is an action meant to be repeated, so the menu stays put and the user can
    // click it again immediately. onSelect fires either way -- only the closing differs.
    if (! keepOpen)
        close();

    if (onSelect)
        onSelect(id);

    repaint();
}

juce::Rectangle<int> MenuDropdownComponent::listAreaInLocalSpace() const
{
    // Hung off the border box, not getLocalBounds(): the list must line up with the visible trigger
    // rather than with the margin band around it, or it would sit wider and lower than what the user
    // actually clicked. Returned in this component's own coordinates -- converting to the top level
    // is the list's job, since it is the thing that floats.
    const auto border = getBorderBounds();
    const int height = list->getPreferredHeight();

    if (config.isOpeningUpward())
        return { border.getX(), border.getY() - height, border.getWidth(), height };

    return { border.getX(), border.getBottom(), border.getWidth(), height };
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

    BoxPainter::paint(g, border.toFloat(), resolveColor(config.getBackgroundKey()),
                      resolveColor(config.getOutlineKey()), config.getOutlineWidth(), config.getOutlineRounding());

    // Read off this config, not the rows' MenuItemConfig, so the trigger's text and its rows' text
    // stay independently authorable.
    g.setColour(resolveColor(config.getTextKey()));
    g.setFont(getDrawnFont());
    g.drawText(getDrawnText(), getTextBox(), getTextJustification(), true);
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

std::unique_ptr<juce::AccessibilityHandler> MenuDropdownComponent::createAccessibilityHandler()
{
    return std::make_unique<DropdownAccessibilityHandler>(*this);
}

juce::String MenuDropdownComponent::getDrawnText() const
{
    return getTriggerText();
}

juce::Font MenuDropdownComponent::getDrawnFont() const
{
    return FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight()));
}

juce::Rectangle<int> MenuDropdownComponent::getTextBox() const
{
    return getContentBounds();
}

juce::Rectangle<int> MenuDropdownComponent::getOutlineBox() const
{
    return getBorderBounds();
}

float MenuDropdownComponent::getOutlineThickness() const
{
    return config.getOutlineWidth();
}

juce::Justification MenuDropdownComponent::getTextJustification() const
{
    return config.getJustification();
}
