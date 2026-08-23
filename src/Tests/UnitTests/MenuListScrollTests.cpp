/*
  ==============================================================================

    MenuListScrollTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <limits>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    Where an opening menu is scrolled to: the selected row, centred, or the top when it holds none.

    The case this exists for is the one a preset library makes unavoidable -- opening the folder that
    holds the current preset and not finding that preset anywhere on screen. The selection normally
    lives in a *submenu*, not in the root list, so the root having nothing to scroll to is the
    ordinary case rather than an edge one, and both halves are asserted here.

    Nothing here can be seen by a screenshot: the baselines are idle-state, and an opened menu needs
    a real component hierarchy to float over. Positions are asserted through `getLocalPoint()` on the
    row itself rather than by recomputing the layout arithmetic, so a test failure means the row
    genuinely is not on screen rather than that a formula was copied wrong twice.
*/
class MenuListScrollTests  : public juce::UnitTest
{
public:
    MenuListScrollTests() : juce::UnitTest("MenuListComponent scroll position", "Graphics") {}

    void runTest() override
    {
        const auto& dropdownConfig = ConfigFactory::getInstance()
            .getMenuDropdownConfig(ConfigKeys::PresetBrowserMenuDropdown);
        const int rowHeight = ConfigFactory::getInstance()
            .getMenuItemConfig(dropdownConfig.getItemKey()).getRowHeight();
        const int inset = (int) dropdownConfig.getOutlineWidth();

        beginTest("with nothing selected, a list opens at the top");
        {
            Fixture f(dropdownConfig);
            f.open(manyLeaves(400), {});

            expectEquals(f.list.getScrollOffset(), 0);
        }

        beginTest("a list opens centred on its selected row");
        {
            Fixture f(dropdownConfig);
            f.open(manyLeaves(400), "preset/200");

            expect(f.list.getScrollOffset() > 0);
            expect(rowIsOnScreen(f.list, 200, rowHeight, inset));

            // Centred, not merely visible: the row's middle sits within half a row of the viewport's,
            // which is as exact as integer division allows.
            expect(rowCentreDistance(f.list, 200, rowHeight, inset) <= rowHeight / 2);
        }

        beginTest("the centring divides by the column count, not by nothing");
        {
            // A four-column grid puts row 200 at grid row 50, so a version that scrolled to
            // 200 * rowHeight would overshoot by a factor of four and clamp at the bottom -- which
            // still leaves the list "scrolled", and would pass any assertion weaker than this one.
            Fixture f(dropdownConfig);
            f.open(manyLeaves(400), "preset/200");

            expect(f.list.getColumnCount() > 1);
            expect(rowIsOnScreen(f.list, 200, rowHeight, inset));

            // The row one grid row below, in the same column, is on screen too.
            expect(rowIsOnScreen(f.list, 200 + f.list.getColumnCount(), rowHeight, inset));

            // And the tell that separates "centred correctly" from "overshot and clamped": an
            // overshoot lands at the bottom of the list, where the very last row is visible.
            expect(! rowIsOnScreen(f.list, 399, rowHeight, inset));
        }

        beginTest("a selection near the top does not leave a gap above the first row");
        {
            // Centring wants a negative offset here. The viewport clamps instead, so the row lands
            // off-centre rather than the list opening on empty space.
            Fixture f(dropdownConfig);
            f.open(manyLeaves(400), "preset/0");

            expectEquals(f.list.getScrollOffset(), 0);
            expect(rowIsOnScreen(f.list, 0, rowHeight, inset));
        }

        beginTest("a selection changed while the menu was closed opens on the new selection");
        {
            // The reason this beats remembering the last scroll offset: the selection can move by
            // next/prev, a preset load or host automation with the menu shut, and a remembered offset
            // would then open on a region unrelated to what is actually selected.
            Fixture f(dropdownConfig);
            f.open(manyLeaves(400), "preset/50");

            const int atFirstSelection = f.list.getScrollOffset();
            expect(rowIsOnScreen(f.list, 50, rowHeight, inset));

            f.list.hide();
            f.list.setSelectedId("preset/300");
            f.list.showFor(f.anchor, { 0, 28, anchorWidth, f.list.getPreferredHeight() });

            expect(f.list.getScrollOffset() != atFirstSelection);
            expect(rowIsOnScreen(f.list, 300, rowHeight, inset));
        }

        beginTest("a list holding no row for the selection opens at the top");
        {
            // The root list's ordinary state once presets live in folders: it has a folder row, not
            // the selected leaf, so there is nothing for it to scroll to.
            Fixture f(dropdownConfig);
            f.open({ leaf("Default", "default"), folder("Loads", manyLeaves(400)) }, "preset/237");

            expectEquals(f.list.getScrollOffset(), 0);
        }

        beginTest("opening the folder that holds the selection shows the selected row");
        {
            // The case the whole behaviour exists for. Before it, opening a 400-preset folder always
            // landed on entry 1 and the selected preset sat hundreds of rows below the visible band.
            Fixture f(dropdownConfig);
            f.open({ leaf("Default", "default"), folder("Loads", manyLeaves(400)) }, "preset/237");

            auto* submenu = f.clickRowAndFindSubmenu(1);
            expect(submenu != nullptr);

            if (submenu != nullptr)
            {
                expect(submenu->getScrollOffset() > 0);
                expect(rowIsOnScreen(*submenu, 237, rowHeight, inset));
                expect(rowCentreDistance(*submenu, 237, rowHeight, inset) <= rowHeight / 2);
            }
        }

        beginTest("a submenu holding no row for the selection still opens at the top");
        {
            Fixture f(dropdownConfig);
            f.open({ leaf("Default", "default"), folder("Loads", manyLeaves(400)) }, "preset/237");

            // Open it once against a selection it does contain, so there is a non-zero offset to
            // inherit, then reopen it against one it does not. A submenu is rebuilt on every open, so
            // the second visit must start at the top rather than anywhere the first one reached.
            expect(f.clickRowAndFindSubmenu(1) != nullptr);

            f.list.setSelectedId("nothing/at/all");

            auto* reopened = f.reopenSubmenu(1);
            expect(reopened != nullptr);

            if (reopened != nullptr)
                expectEquals(reopened->getScrollOffset(), 0);
        }
    }

private:
    static constexpr int anchorWidth = 180;

    static MenuNode leaf(const juce::String& label, const juce::String& id) { return { label, id, {} }; }

    static MenuNode folder(const juce::String& label, std::vector<MenuNode> children)
    {
        return { label, {}, std::move(children) };
    }

    /** `count` leaves whose ids run `preset/0` upward, so any one of them can be selected by index. */
    static std::vector<MenuNode> manyLeaves(int count)
    {
        std::vector<MenuNode> leaves;
        leaves.reserve((size_t) count);

        for (int i = 0; i < count; ++i)
            leaves.push_back(leaf("Preset " + juce::String(i), "preset/" + juce::String(i)));

        return leaves;
    }

    /**
        Whether row `index` is fully inside `list`'s visible band.

        Asked of the row's own component rather than recomputed from the scroll offset: a row lives
        inside the viewport's holder, so converting its origin into the list's space is the same
        journey a user's eye makes, and it stays honest if the layout arithmetic ever changes.
    */
    static bool rowIsOnScreen(const MenuListComponent& list, int index, int rowHeight, int inset)
    {
        const auto* row = list.rowAt(index);
        if (row == nullptr) return false;

        const int y = list.getLocalPoint(row, juce::Point<int>(0, 0)).getY();
        return y >= inset && y + rowHeight <= list.getHeight() - inset;
    }

    /**
        How far row `index`'s middle sits from the middle of `list`'s visible band, in pixels.

        Always positive, and deliberately huge when the row does not exist, so a missing row fails a
        closeness assertion rather than passing one with a distance of zero.
    */
    static int rowCentreDistance(const MenuListComponent& list, int index, int rowHeight, int inset)
    {
        const auto* row = list.rowAt(index);
        if (row == nullptr) return std::numeric_limits<int>::max();

        const int y = list.getLocalPoint(row, juce::Point<int>(0, 0)).getY();
        const int delta = (y + rowHeight / 2) - (inset + (list.getHeight() - inset * 2) / 2);
        return juce::jmax(delta, -delta);
    }

    /** A real hierarchy: a top-level component, an anchor inside it, and a list floating over it. */
    struct Fixture
    {
        explicit Fixture(const MenuDropdownConfig& config)
            : list(config)
        {
            top.setSize(800, 600);
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, anchorWidth, 28);
        }

        /** Builds the rows, names the selection, then opens -- the order a dropdown uses. */
        void open(const std::vector<MenuNode>& nodes, const juce::String& selectedId)
        {
            list.setNodes(nodes, [](const juce::String&, bool) {});
            list.setSelectedId(selectedId);
            list.showFor(anchor, { 0, 28, anchorWidth, list.getPreferredHeight() });
        }

        /** The submenu currently floating over `top`, if any -- it is a sibling of `list` there. */
        [[nodiscard]] MenuListComponent* findSubmenu() const
        {
            for (int i = 0; i < top.getNumChildComponents(); ++i)
                if (auto* candidate = dynamic_cast<MenuListComponent*>(top.getChildComponent(i)))
                    if (candidate != &list)
                        return candidate;
            return nullptr;
        }

        /** Clicks folder row `index` through its public onClick, then reports the resulting submenu. */
        MenuListComponent* clickRowAndFindSubmenu(int index)
        {
            if (auto* row = dynamic_cast<MenuFolderComponent*>(list.rowAt(index)))
                if (row->onClick)
                    row->onClick();

            return findSubmenu();
        }

        /** Closes folder row `index`'s submenu and opens it again, which a folder row's click toggles. */
        MenuListComponent* reopenSubmenu(int index)
        {
            clickRowAndFindSubmenu(index);
            return clickRowAndFindSubmenu(index);
        }

        juce::Component top;
        juce::Component anchor;
        MenuListComponent list;
    };
};

static MenuListScrollTests menuListScrollTests;
