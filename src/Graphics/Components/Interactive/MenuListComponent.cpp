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

    // A row's own click selects, which closes the list anyway. Checked across the whole open
    // chain, not just this list: a click on a submenu is outside the root's bounds but is very much
    // inside the menu.
    if (owner.chainContains(screenPos))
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
    // Vertical only: a menu that scrolls sideways would hide the very labels it exists to show.
    viewport.setScrollBarsShown(true, false);
    viewport.setViewedComponent(&rowHolder, false);
    addAndMakeVisible(viewport);
}

MenuListComponent::~MenuListComponent()
{
    // Must run before member destruction: it detaches this list from whatever it was floating over,
    // which would otherwise be left holding a pointer to a destroyed child, and stops the global
    // mouse listener while this object is still a valid target for it.
    hide();
}

void MenuListComponent::setNodes(const std::vector<MenuNode>& newNodes,
                                 std::function<void(const juce::String&, bool)> leafChosen)
{
    closeSubmenu();

    // Safe to drop the rows without removing them as children first: each one detaches itself from
    // this component in its own destructor, which juce::Component's base does.
    rows.clear();
    nodes = newNodes;
    onLeafChosen = std::move(leafChosen);

    for (int i = 0; i < (int) nodes.size(); ++i)
    {
        const auto& node = nodes[(size_t) i];

        if (node.isFolder())
        {
            auto row = std::make_unique<MenuFolderComponent>(dropdownConfig.getItemKey(), node.label, i);
            auto* rowPtr = row.get();

            // Captures the row rather than only its index, because the submenu is positioned against
            // the row's own bounds -- looking it back up by index would be the same pointer reached
            // the long way round.
            //
            // Hover opens, click toggles. Hover cannot toggle: re-entering a row whose submenu is
            // already open would close it, so pointing at an open folder would flicker it shut.
            row->onHoverEnter = [this, i, rowPtr]()
            {
                if (openFolderRow != rowPtr->getIndex())
                    openSubmenu(nodes[(size_t) i], *rowPtr);
            };
            row->onClick = [this, i, rowPtr]() { openSubmenu(nodes[(size_t) i], *rowPtr); };
            rowHolder.addAndMakeVisible(rowPtr);
            rows.push_back(std::move(row));
        }
        else
        {
            auto row = std::make_unique<MenuItemComponent>(dropdownConfig.getItemKey(), node.label, i,
                                                          node.keepOpenOnSelect);
            const auto id = node.id;
            const auto keepOpen = node.keepOpenOnSelect;
            row->onClick = [this, id, keepOpen]() { if (onLeafChosen) onLeafChosen(id, keepOpen); };
            rowHolder.addAndMakeVisible(row.get());
            rows.push_back(std::move(row));
        }
    }

    applyDepthToRows();
    resized();
}

void MenuListComponent::openSubmenu(const MenuNode& node, const MenuFolderComponent& folderRow)
{
    // A folder row toggles: clicking the one already open closes it rather than rebuilding it.
    if (openFolderRow == folderRow.getIndex())
    {
        closeSubmenu();
        return;
    }

    closeSubmenu();

    submenu = std::make_unique<MenuListComponent>(dropdownConfig);
    submenu->parentList = this;
    submenu->setNodes(node.children, onLeafChosen);

    auto* top = getTopLevelComponent();
    if (top == this) return;

    // Beside the row, not below it: the submenu's top aligns with its folder row so the connection
    // between the two is visible, and it takes this list's width so the chain stays a constant
    // width regardless of label lengths.
    const int width = getWidth();
    const int height = submenu->getPreferredHeight();
    // Converted from the ROW's own space, not from this list's. A row's bounds are relative to the
    // holder inside the viewport, so going through the list would drop the outline inset -- and,
    // worse, ignore the scroll offset, aiming the submenu at where the row would be if the list had
    // never been scrolled.
    const auto rowTopInTop = top->getLocalPoint(&folderRow, juce::Point<int>(0, 0));

    juce::Rectangle<int> area(getBounds().getRight(), rowTopInTop.getY(), width, height);

    // Flip to the left when there is no room on the right. When neither side fits, the flip still
    // happens and the result is clamped inside the top-level component -- a submenu overlapping its
    // parent is worse than one hanging off-window, but both are worse than one that is invisible.
    if (area.getRight() > top->getWidth())
        area.setX(getBounds().getX() - width);

    area.setX(juce::jlimit(0, juce::jmax(0, top->getWidth() - width), area.getX()));
    fitInside(area, *top);

    submenu->setBounds(area);
    top->addAndMakeVisible(submenu.get());
    submenu->toFront(false);
    submenu->showing = true;
    openFolderRow = folderRow.getIndex();

    // This list just stopped being the innermost one, and the new submenu became it.
    applyDepthToRows();
    submenu->applyDepthToRows();
}

void MenuListComponent::closeSubmenu()
{
    if (submenu != nullptr)
    {
        submenu->hide();
        submenu.reset();
    }
    openFolderRow = -1;

    // With nothing below it any more, this list may have become the innermost one.
    applyDepthToRows();
}

void MenuListComponent::applyDepthToRows()
{
    const bool deepest = isDeepestOpenList();

    for (auto& row : rows)
    {
        if (auto* item = dynamic_cast<MenuItemComponent*>(row.get()))
            item->setDeepest(deepest);
        else if (auto* folder = dynamic_cast<MenuFolderComponent*>(row.get()))
            folder->setDeepest(deepest);
    }
}

bool MenuListComponent::chainContains(const juce::Point<int> screenPos) const
{
    if (getScreenBounds().contains(screenPos))
        return true;

    return submenu != nullptr && submenu->chainContains(screenPos);
}

juce::Component* MenuListComponent::rowAt(const int index) const
{
    if (index < 0 || index >= (int) rows.size())
        return nullptr;

    return rows[(size_t) index].get();
}

int MenuListComponent::outlineInset() const
{
    return (int) dropdownConfig.getOutlineWidth();
}

int MenuListComponent::getPreferredHeight() const
{
    // The outline is part of the height, not something the rows overlap. Before this the rows were
    // laid out across the full bounds, so they painted over all four edges and the outline drawn in
    // paint() was never visible -- the menu had no discernible end.
    return itemConfig.getRowHeight() * (int) rows.size() + outlineInset() * 2;
}

void MenuListComponent::fitInside(juce::Rectangle<int>& area, const juce::Component& top)
{
    // Move first: a list that has been slid up is still whole, where one that has been shortened has
    // lost rows behind a scrollbar. Only what still overflows after the slide gets trimmed.
    area.setY(juce::jlimit(0, juce::jmax(0, top.getHeight() - area.getHeight()), area.getY()));

    if (area.getBottom() > top.getHeight())
        area.setHeight(juce::jmax(0, top.getHeight() - area.getY()));
}

bool MenuListComponent::showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)
{
    auto* top = anchor.getTopLevelComponent();
    if (top == &anchor) return false;

    anchorComponent = &anchor;

    auto area = top->getLocalArea(&anchor, anchorLocalArea);
    fitInside(area, *top);
    setBounds(area);
    top->addAndMakeVisible(this);
    toFront(false);

    // Only a root list watches. A submenu doing so too would fire on every click inside its own
    // parent, and dismissal is a whole-chain decision the root already makes.
    if (parentList == nullptr)
        outsideClickWatcher.start();

    showing = true;
    return true;
}

void MenuListComponent::hide()
{
    if (!showing) return;
    closeSubmenu();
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

    auto area = top->getLocalArea(&anchor, anchorLocalArea);
    fitInside(area, *top);
    setBounds(area);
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
    // The viewport sits inside the outline, never across it.
    const int inset = outlineInset();
    viewport.setBounds(getLocalBounds().reduced(inset));

    // The holder keeps its full, uncapped height -- that is what there is to scroll through. Its
    // width comes from the viewport's visible area, so rows narrow when a scrollbar appears rather
    // than sliding underneath it.
    const int rowWidth = juce::jmax(0, viewport.getMaximumVisibleWidth());
    rowHolder.setSize(rowWidth, itemConfig.getRowHeight() * (int) rows.size());

    int y = 0;
    for (auto& row : rows)
    {
        row->setBounds(0, y, rowWidth, itemConfig.getRowHeight());
        y += itemConfig.getRowHeight();
    }

    // A submenu is positioned against a row, so a re-layout invalidates where it sits. Closing is
    // the honest response: re-deriving the position would silently move a menu under the cursor.
    closeSubmenu();
}
