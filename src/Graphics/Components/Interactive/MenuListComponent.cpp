/*
  ==============================================================================

    MenuListComponent.cpp
    Created: 8 Aug 2026 5:22:10pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuListComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** How strongly a row that cannot be chosen draws. */
    constexpr float disabledRowAlpha = 0.4f;
}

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

    // Whatever opened the list -- a trigger's own mouseUp toggles. A context menu spares only the
    // point it opened at, since its anchor is the whole surface a dismissing press lands on.
    if (owner.contextPointOnScreen.has_value())
    {
        if (owner.contextPointOnScreen->contains(screenPos))
            return;
    }
    else if (owner.anchorComponent != nullptr && owner.anchorComponent->getScreenBounds().contains(screenPos))
    {
        return;
    }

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
    // Vertical only. The grid is as wide as the window allows and no wider, so overflow goes
    // downward -- and a menu that scrolled sideways would hide the labels it exists to show.
    viewport.setScrollBarsShown(true, false);
    viewport.setViewedComponent(&rowHolder, false);
    addAndMakeVisible(viewport);
}

MenuListComponent::~MenuListComponent()
{
    // Must run before member destruction: it detaches this list from whatever it was floating over,
    // which would otherwise be left holding a pointer to a destroyed child, and stops the global
    // mouse listener while this object is still a valid target for it. A list being destroyed hands
    // focus to nothing, since whatever destroys it decides where focus goes.
    focusToRestore = nullptr;
    hide();
}

void MenuListComponent::setNodes(const std::vector<MenuNode>& newNodes,
                                 std::function<void(const juce::String&, bool)> leafChosen)
{
    closeSubmenu();

    // Safe to drop the rows without removing them as children first: each one detaches itself from
    // this component in its own destructor, which juce::Component's base does.
    rows.clear();
    highlightedRow = -1;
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
                                                          node.keepOpenOnSelect, node.checked);
            const auto id = node.id;
            const auto keepOpen = node.keepOpenOnSelect;
            // Dispatched through the root rather than through this list's own callback: a handler
            // may rebuild the menu, which destroys this list and the callback with it. rootList()
            // is resolved at click time rather than captured, because a list's parent is set after
            // construction and a captured root would be stale for any list built before parenting.
            row->onClick = [this, id, keepOpen]() { rootList().dispatchLeaf(id, keepOpen); };
            row->setEnabled(node.enabled);
            row->setAlpha(node.enabled ? 1.0f : disabledRowAlpha);

            // A leaf has no submenu of its own, so pointing at one means the pointer has left every
            // folder -- and a chain left open under it claims rows the pointer is nowhere near.
            row->onHoverEnter = [this] { closeSubmenu(); };

            rowHolder.addAndMakeVisible(row.get());
            rows.push_back(std::move(row));
        }
    }

    // After the rows exist, since the measurement asks one of them for its padding, and once per
    // build rather than once per open -- see measureColumnWidth().
    measuredColumn = measureColumnWidth();

    applyDepthToRows();
    resized();
}

int MenuListComponent::rowPaddingWidth() const
{
    // Every row shares one MenuItemConfig, so the first one answers for all of them.
    if (const auto* participant = dynamic_cast<const LayoutParticipant*>(rowAt(0)))
        return participant->getTotalPaddingWidth();

    return 0;
}

int MenuListComponent::measureColumnWidth() const
{
    const auto font = FontManager::getInstance().get(itemConfig.getFont())
                          .withHeight((float) itemConfig.getTextHeight());

    const int padding = rowPaddingWidth();
    int widest = 0;

    for (const auto& node : nodes)
    {
        // getStringWidthInt rather than Font::getStringWidth, which JUCE 8's own header documents as
        // the less accurate of the two -- and it is the call the rest of the codebase measures with.
        int width = juce::GlyphArrangement::getStringWidthInt(font, node.label);

        // A folder reserves a square of the text height at its right edge for its caret, so its
        // label has that much less room than a leaf's at the same column width.
        if (node.isFolder())
            width += itemConfig.getTextHeight();

        // A checkable row reserves its box and half a box of gap at its left edge.
        if (node.checked.has_value())
            width += itemConfig.getTextHeight() + itemConfig.getTextHeight() / 2;

        widest = juce::jmax(widest, width);
    }

    return juce::jlimit(dropdownConfig.getMinColumnWidth(),
                        juce::jmax(dropdownConfig.getMinColumnWidth(), dropdownConfig.getMaxColumnWidth()),
                        widest + padding);
}

void MenuListComponent::setLeafChecked(const juce::String& id, const bool isChecked)
{
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        if (nodes[i].isFolder() || nodes[i].id != id || ! nodes[i].checked.has_value())
            continue;

        nodes[i].checked = isChecked;

        if (auto* row = dynamic_cast<MenuItemComponent*>(rows[i].get()))
            row->setChecked(isChecked);
    }
}

MenuListComponent& MenuListComponent::rootList() noexcept
{
    return parentList != nullptr ? parentList->rootList() : *this;
}

void MenuListComponent::dispatchLeaf(juce::String id, const bool keepOpen)
{
    // Both copies are load-bearing rather than defensive style. `id` arrives by value because the
    // row that owned the original is destroyed by any handler that rebuilds the menu; `callback` is
    // a copy because setNodes() reassigns the member this would otherwise be called through, and
    // destroying a std::function while its own body runs is undefined behaviour.
    auto callback = onLeafChosen;

    if (callback)
        callback(id, keepOpen);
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

    // Carried down before the rows exist, so the submenu can position itself the moment it is sized.
    // The chain shares one id rather than each list asking an owner, which is what lets a submenu
    // three levels deep still know which of its rows is the selected one.
    submenu->setSelectedId(selectedId);
    submenu->setNodes(node.children, onLeafChosen);

    auto* top = getTopLevelComponent();
    if (top == this) return;

    // Beside the row, not below it: the submenu's top aligns with its folder row so the connection
    // between the two is visible.
    //
    // The inherited width is a floor rather than the answer, for the same reason the anchor's is in
    // showFor(): the chain never narrows going right, but a submenu whose own labels are longer than
    // its parent's -- which is the normal case, since a folder's name is usually shorter than what it
    // holds -- would otherwise just move the ellipsis one level down.
    submenu->columnWidth = juce::jmax(columnWidth, submenu->measuredColumn);

    const int width = getWidth();
    const int height = submenu->getPreferredHeight();
    // Converted from the ROW's own space, not from this list's. A row's bounds are relative to the
    // holder inside the viewport, so going through the list would drop the outline inset -- and,
    // worse, ignore the scroll offset, aiming the submenu at where the row would be if the list had
    // never been scrolled.
    const auto rowTopInTop = top->getLocalPoint(&folderRow, juce::Point<int>(0, 0));

    // Opening upward, the submenu's bottom aligns with the folder row's bottom instead.
    const int areaTop = dropdownConfig.isOpeningUpward() ? rowTopInTop.getY() + folderRow.getHeight() - height
                                                         : rowTopInTop.getY();

    juce::Rectangle<int> area(getBounds().getRight(), areaTop, width, height);

    // Sized against the roomier side rather than the chosen one: narrowing a submenu to fit a side
    // it might not even open on would spend a scrollbar for nothing.
    const int roomRight = top->getWidth() - getBounds().getRight();
    const int roomLeft  = getBounds().getX();
    submenu->layOutColumns(area, *top, juce::jmax(roomRight, roomLeft));

    // Inherited first, re-decided second. A chain that has turned leftward stays leftward however
    // much room reappears -- a submenu that flipped has the whole window to its right again, so
    // deciding from room alone would send this level back across the list that opened it. When
    // neither side fits, fitInside() clamps the result: a submenu overlapping its parent is worse
    // than one hanging off-window, but both are worse than one that is invisible.
    const bool leftward = openedLeftward || area.getWidth() > roomRight;
    area.setX(leftward ? getBounds().getX() - area.getWidth() : getBounds().getRight());

    fitInside(area, *top);

    submenu->openedLeftward = leftward;
    submenu->setBounds(area);

    // After setBounds, never before: the scroll is measured against the viewport, and the viewport
    // only gets its size from the resized() that setBounds triggers.
    submenu->scrollToSelectedRow();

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

void MenuListComponent::applyHighlightToRows()
{
    for (int i = 0; i < (int) rows.size(); ++i)
    {
        if (auto* item = dynamic_cast<MenuItemComponent*>(rows[(size_t) i].get()))
            item->setKeyboardHighlighted(i == highlightedRow);
        else if (auto* folder = dynamic_cast<MenuFolderComponent*>(rows[(size_t) i].get()))
            folder->setKeyboardHighlighted(i == highlightedRow);
    }
}

void MenuListComponent::beginKeyboardNavigation()
{
    focusToRestore = juce::Component::getCurrentlyFocusedComponent();
    setWantsKeyboardFocus(true);

    const int selectedRow = indexOfSelectedRow();
    highlightedRow = selectedRow >= 0 ? selectedRow : (rows.empty() ? -1 : 0);
    applyHighlightToRows();

    if (juce::Component::isShowing())
        grabKeyboardFocus();
}

bool MenuListComponent::keyPressed(const juce::KeyPress& key)
{
    const int code = key.getKeyCode();
    const int columns = juce::jmax(1, columnCount);

    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
    {
        moveHighlight(code == juce::KeyPress::upKey ? -columns : columns);
        return true;
    }

    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
    {
        const int neighbour = highlightedRow + (code == juce::KeyPress::leftKey ? -1 : 1);

        if (columns > 1 && highlightedRow >= 0 && neighbour >= 0 && neighbour < (int) rows.size()
            && neighbour / columns == highlightedRow / columns)
            moveHighlight(neighbour - highlightedRow);

        return true;
    }

    if (code == juce::KeyPress::pageDownKey || code == juce::KeyPress::returnKey || code == juce::KeyPress::spaceKey)
    {
        // Choosing may rebuild or destroy this list, so nothing touches it afterwards.
        if (! openHighlightedFolder())
            chooseHighlighted();

        return true;
    }

    if (code == juce::KeyPress::pageUpKey && parentList != nullptr)
    {
        // Closing destroys this list, so the parent is held in a local and nothing touches `this` after.
        auto* parent = parentList;
        parent->closeSubmenu();
        return true;
    }

    if (code == juce::KeyPress::pageUpKey || code == juce::KeyPress::escapeKey)
    {
        // Copied first: the owner may destroy the whole chain, this list and its callback included.
        auto dismiss = rootList().onDismiss;

        if (dismiss)
            dismiss();

        return true;
    }

    return code == juce::KeyPress::tabKey;
}

bool MenuListComponent::openHighlightedFolder()
{
    if (highlightedRow < 0 || highlightedRow >= (int) rows.size())
        return false;

    auto* folder = dynamic_cast<MenuFolderComponent*>(rows[(size_t) highlightedRow].get());

    if (folder == nullptr)
        return false;

    // openSubmenu() toggles, so a folder already open is entered rather than closed.
    if (openFolderRow != folder->getIndex())
        openSubmenu(nodes[(size_t) highlightedRow], *folder);

    if (submenu != nullptr)
        submenu->beginKeyboardNavigation();

    return true;
}

void MenuListComponent::moveHighlight(const int delta)
{
    const int count = (int) rows.size();

    if (count == 0 || delta == 0)
        return;

    highlightedRow = highlightedRow < 0 ? (delta < 0 ? count - 1 : 0)
                                        : juce::jlimit(0, count - 1, highlightedRow + delta);
    applyHighlightToRows();

    const int rowHeight = itemConfig.getRowHeight();
    const int rowTop = (highlightedRow / juce::jmax(1, columnCount)) * rowHeight;
    const int visibleHeight = viewport.getMaximumVisibleHeight();

    if (rowTop < getScrollOffset())
        setScrollOffset(rowTop);
    else if (rowTop + rowHeight > getScrollOffset() + visibleHeight)
        setScrollOffset(rowTop + rowHeight - visibleHeight);
}

bool MenuListComponent::chooseHighlighted()
{
    if (highlightedRow < 0 || highlightedRow >= (int) nodes.size() || nodes[(size_t) highlightedRow].isFolder())
        return false;

    const auto& node = nodes[(size_t) highlightedRow];

    if (! node.enabled)
        return false;

    rootList().dispatchLeaf(node.id, node.keepOpenOnSelect);
    return true;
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

void MenuListComponent::setSelectedId(juce::String id)
{
    selectedId = std::move(id);
}

int MenuListComponent::indexOfSelectedRow() const
{
    if (selectedId.isEmpty())
        return -1;

    for (int i = 0; i < (int) nodes.size(); ++i)
    {
        const auto& node = nodes[(size_t) i];

        if (! node.isFolder() && node.id == selectedId)
            return i;
    }

    return -1;
}

void MenuListComponent::scrollToSelectedRow()
{
    const int index = indexOfSelectedRow();

    if (index < 0)
    {
        // Not merely "leave it alone": this object outlives any one opening, so without the reset a
        // reopened menu would resume wherever the previous visit was scrolled to.
        setScrollOffset(0);
        return;
    }

    const int rowHeight = itemConfig.getRowHeight();

    // The grid is row-major, so a row index maps to a grid ROW by dividing out the columns -- the
    // selected entry may be in any column, but every column scrolls together.
    const int rowTop = (index / juce::jmax(1, columnCount)) * rowHeight;

    setScrollOffset(rowTop + rowHeight / 2 - viewport.getMaximumVisibleHeight() / 2);
}

void MenuListComponent::setScrollOffset(const int offsetY)
{
    // The x position is read back rather than zeroed: the grid can be wider than the window on a
    // narrow editor, and resetting the horizontal scroll here would yank the view sideways on every
    // vertical step.
    viewport.setViewPosition(viewport.getViewPositionX(), offsetY);
}

int MenuListComponent::getScrollOffset() const
{
    return viewport.getViewPositionY();
}

void MenuListComponent::setMaxVisibleRows(const int rows)
{
    maxVisibleRows = rows;
}

int MenuListComponent::getHeightForRows(const int rowCount) const
{
    return rowCount * itemConfig.getRowHeight() + outlineInset() * 2;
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

void MenuListComponent::layOutColumns(juce::Rectangle<int>& area, const juce::Component& top, const int availableWidth)
{
    const int rowHeight = itemConfig.getRowHeight();
    const int inset = outlineInset();
    const int rowCount = (int) rows.size();

    if (rowCount == 0) return;

    const bool upward = dropdownConfig.isOpeningUpward();
    const int bottomBefore = area.getBottom();

    // An upward list has the room above its bottom edge, not below its top.
    const int availableHeight = upward ? juce::jmax(rowHeight, bottomBefore - inset * 2)
                                       : juce::jmax(rowHeight, top.getHeight() - area.getY() - inset * 2);
    int rowsThatFit = juce::jmax(1, availableHeight / rowHeight);

    if (maxVisibleRows > 0)
        rowsThatFit = juce::jmin(rowsThatFit, maxVisibleRows);

    // Columns are capped by the window as well as by the config: six are worth nothing if only three
    // fit on screen, and a menu wider than its window would be clamped to the edge and overflow.
    const int fitsAcross = juce::jmax(1, (availableWidth - inset * 2) / juce::jmax(1, columnWidth));
    const int allowed = juce::jmax(1, juce::jmin(dropdownConfig.getMaxColumns(), fitsAcross));

    // Only as many columns as there are rows to justify them: a five-entry menu stays one column wide
    // however much room the window has.
    const int needed = (rowCount + rowsThatFit - 1) / rowsThatFit;
    columnCount = juce::jlimit(1, allowed, needed);

    const int gridRows = (rowCount + columnCount - 1) / columnCount;

    // Snapped to whole rows, never a fraction: a menu whose bottom row is sliced in half reads as
    // broken rather than as scrollable.
    const int visibleRows = juce::jmin(gridRows, rowsThatFit);

    // A vertical scrollbar takes width from the grid, so it has to be paid for in the outer size or
    // the last column ends up underneath it.
    const int scrollbar = gridRows > visibleRows ? viewport.getScrollBarThickness() : 0;

    area.setSize(columnWidth * columnCount + inset * 2 + scrollbar,
                 visibleRows * rowHeight + inset * 2);

    if (upward)
        area.setY(bottomBefore - area.getHeight());
}

void MenuListComponent::fitInside(juce::Rectangle<int>& area, const juce::Component& top)
{
    // Move first on both axes: a list that has been slid is still whole, where one that has been
    // shortened has lost rows behind a scrollbar. Only what still overflows after the slide gets
    // trimmed.
    area.setX(juce::jlimit(0, juce::jmax(0, top.getWidth()  - area.getWidth()),  area.getX()));
    area.setY(juce::jlimit(0, juce::jmax(0, top.getHeight() - area.getHeight()), area.getY()));

    if (area.getRight() > top.getWidth())
        area.setWidth(juce::jmax(0, top.getWidth() - area.getX()));

    if (area.getBottom() > top.getHeight())
        area.setHeight(juce::jmax(0, top.getHeight() - area.getY()));
}

bool MenuListComponent::placeAgainstAnchor(juce::Rectangle<int>& area,
                                           const juce::Rectangle<int> anchorArea,
                                           const juce::Component& top)
{
    const bool leftward = anchorArea.getX() + area.getWidth() > top.getWidth();

    if (leftward)
        area.setX(anchorArea.getRight() - area.getWidth());
    else
        area.setX(anchorArea.getX());

    return leftward;
}

bool MenuListComponent::showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)
{
    contextPointOnScreen.reset();

    auto* top = anchor.getTopLevelComponent();
    if (top == &anchor) return false;

    anchorComponent = &anchor;

    // Kept apart from the rectangle being sized: placement needs the anchor's own edges back once
    // the columns have settled, and `area` has stopped being the anchor's rectangle by then.
    const auto anchorArea = top->getLocalArea(&anchor, anchorLocalArea);
    auto area = anchorArea;

    // The anchor is a FLOOR, not the answer. Taking the width from it is what made this menu render
    // every row as an ellipsis when the anchor was an 18px icon button; ignoring it entirely would
    // let a dropdown's list come out narrower than the trigger it hangs from, which reads as broken.
    // The floor sits outside the config clamp deliberately, so a trigger wider than maxColumnWidth
    // still gets a list that lines up with it.
    columnWidth = juce::jmax(1, area.getWidth() - outlineInset() * 2, measuredColumn);

    layOutColumns(area, *top, top->getWidth());

    // After the columns, never before: the decision needs the width they actually settled on, not
    // the single-column guess the anchor gave.
    openedLeftward = placeAgainstAnchor(area, anchorArea, *top);

    fitInside(area, *top);
    setBounds(area);

    // After setBounds for the same reason the submenu path is, and on every open rather than only
    // the first: opening is exactly when the answer can have changed without this list hearing.
    scrollToSelectedRow();

    top->addAndMakeVisible(this);
    toFront(false);

    // Only a root list watches. A submenu doing so too would fire on every click inside its own
    // parent, and dismissal is a whole-chain decision the root already makes.
    if (parentList == nullptr)
        outsideClickWatcher.start();

    showing = true;
    return true;
}

bool MenuListComponent::showBelow(juce::Component& anchor, const juce::Rectangle<int> anchorLocalArea)
{
    if (! showFor(anchor, anchorLocalArea.withTrimmedTop(anchorLocalArea.getHeight())))
        return false;

    // fitInside() slides a list that overflows the bottom back up over its anchor; above is the side with room then.
    const auto anchorArea = getParentComponent()->getLocalArea(&anchor, anchorLocalArea);

    if (getY() < anchorArea.getBottom() && anchorArea.getY() >= getHeight())
        setTopLeftPosition(getX(), anchorArea.getY() - getHeight());

    return true;
}

void MenuListComponent::hide()
{
    contextPointOnScreen.reset();
    if (!showing) return;
    closeSubmenu();
    highlightedRow = -1;
    outsideClickWatcher.stop();
    if (auto* parent = getParentComponent())
        parent->removeChildComponent(this);
    anchorComponent = nullptr;
    showing = false;

    setWantsKeyboardFocus(false);

    if (auto* restore = focusToRestore.getComponent(); restore != nullptr && restore->isShowing())
        restore->grabKeyboardFocus();

    focusToRestore = nullptr;
}

bool MenuListComponent::showAt(juce::Component& within, juce::Point<int> localPoint)
{
    if (!showFor(within, juce::Rectangle<int>(1, 1).withPosition(localPoint)))
        return false;

    contextPointOnScreen = juce::Rectangle<int>(1, 1).withPosition(within.localPointToGlobal(localPoint));
    return true;
}

void MenuListComponent::updateBoundsFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)
{
    if (!showing) return;

    auto* top = anchor.getTopLevelComponent();
    if (top == &anchor) return;

    const auto anchorArea = top->getLocalArea(&anchor, anchorLocalArea);
    auto area = anchorArea;

    layOutColumns(area, *top, top->getWidth());
    openedLeftward = placeAgainstAnchor(area, anchorArea, *top);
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

    const int rowHeight = itemConfig.getRowHeight();
    const int width = columnWidth > 0 ? columnWidth : juce::jmax(1, viewport.getMaximumVisibleWidth());
    const int columns = juce::jmax(1, columnCount);

    // Row-major: fill left to right, then drop to the next row. The holder is exactly as wide as the
    // grid and as tall as the rows need, so anything beyond the visible height scrolls downward.
    const int gridRows = ((int) rows.size() + columns - 1) / columns;
    rowHolder.setSize(width * columns, gridRows * rowHeight);

    for (int i = 0; i < (int) rows.size(); ++i)
        rows[(size_t) i]->setBounds((i % columns) * width,
                                    (i / columns) * rowHeight,
                                    width, rowHeight);

    // A submenu is positioned against a row, so a re-layout invalidates where it sits. Closing is
    // the honest response: re-deriving the position would silently move a menu under the cursor.
    closeSubmenu();
}
