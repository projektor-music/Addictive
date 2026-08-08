/*
  ==============================================================================

    MenuListNestingTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    Geometry coverage for the nested menu: where a submenu lands, when it flips, and what closes it.

    Written because nothing else can see any of this. Screenshot baselines are idle-state, and an
    open menu needs a real component hierarchy -- so a pixel diff could not reach a submenu even if
    one were captured. These assert bounds directly instead, which also says *why* something moved
    rather than only that it did.

    Rows are reached through getChildComponent() and driven through their public onClick, which is
    the same surface a real click goes through. Nothing here reaches into private state.

    Not covered: painting, hover states, and keyboard navigation, none of which exist for this
    component yet.
*/
class MenuListNestingTests  : public juce::UnitTest
{
public:
    MenuListNestingTests() : juce::UnitTest("MenuListComponent nesting", "Graphics") {}

    void runTest() override
    {
        const auto key = ConfigKeys::PresetBrowserMenuDropdown;
        const auto& dropdownConfig = ConfigFactory::getInstance().getMenuDropdownConfig(key);
        const int rowHeight = ConfigFactory::getInstance().getMenuItemConfig(dropdownConfig.getItemKey()).getRowHeight();

        beginTest("a parentless anchor cannot open a menu");
        {
            // The documented refusal, and the reason an open menu cannot be screenshotted without
            // wrapping the anchor in a parent first.
            juce::Component lonelyAnchor;
            lonelyAnchor.setSize(180, 28);

            MenuListComponent list(dropdownConfig);
            list.setNodes(makeFlatMenu({ "A", "B" }), [](const juce::String&) {});

            expect(! list.showFor(lonelyAnchor, { 0, 28, 180, 40 }));
            expect(! list.isShowing());
        }

        beginTest("preferred height counts every row, folders included");
        {
            MenuListComponent list(dropdownConfig);
            list.setNodes({ leaf("One"), folder("Two", { leaf("Nested") }), leaf("Three") },
                          [](const juce::String&) {});

            expectEquals(list.getPreferredHeight(), rowHeight * 3);
        }

        beginTest("a folder row opens a submenu beside the list, aligned to that row");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ leaf("One"), folder("Folder", { leaf("Nested") }) });

            auto* submenu = f.clickRowAndFindSubmenu(1);
            expect(submenu != nullptr);

            // Beside, not below: left edge meets the parent's right edge.
            expectEquals(submenu->getX(), f.list.getRight());
            // Top-aligned with its own row, which is the second one.
            expectEquals(submenu->getY(), f.list.getY() + rowHeight);
            expectEquals(submenu->getWidth(), f.list.getWidth());
        }

        beginTest("clicking the same folder again closes its submenu");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            expect(f.clickRowAndFindSubmenu(0) != nullptr);
            expect(f.clickRowAndFindSubmenu(0) == nullptr);
        }

        beginTest("a submenu with no room on the right flips to the left of its parent");
        {
            // Anchored hard against the right edge, so the submenu cannot fit beside it.
            Fixture f(dropdownConfig, 800, 600, 800 - 180);
            f.open({ folder("Folder", { leaf("Nested") }) });

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            expect(submenu->getX() < f.list.getX());
            expectEquals(submenu->getRight(), f.list.getX());
        }

        beginTest("a submenu is always clamped inside the window, even when neither side fits");
        {
            // A window narrower than two lists: the flip cannot help, so the clamp is what keeps the
            // submenu on screen at all. Overlapping its parent is the accepted outcome.
            Fixture f(dropdownConfig, 200, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            expect(submenu->getX() >= 0);
            expect(submenu->getRight() <= f.top.getWidth());
        }

        beginTest("hiding the list cascades to its submenu");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            expect(f.clickRowAndFindSubmenu(0) != nullptr);
            f.list.hide();

            expect(! f.list.isShowing());
            expect(f.findSubmenu() == nullptr);
        }
    }

private:
    static MenuNode leaf(const juce::String& label) { return { label, label, {} }; }
    static MenuNode folder(const juce::String& label, std::vector<MenuNode> children)
    {
        return { label, {}, std::move(children) };
    }

    /** A real hierarchy: a top-level component, an anchor inside it, and a list floating over it. */
    struct Fixture
    {
        Fixture(const MenuDropdownConfig& config, int topWidth, int topHeight, int anchorX = 0)
            : list(config)
        {
            top.setSize(topWidth, topHeight);
            top.addAndMakeVisible(anchor);
            anchor.setBounds(anchorX, 0, 180, 28);
        }

        void open(const std::vector<MenuNode>& nodes)
        {
            list.setNodes(nodes, [](const juce::String&) {});
            list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() });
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

        /** Clicks row `index` through its public onClick, then reports the resulting submenu. */
        MenuListComponent* clickRowAndFindSubmenu(int index)
        {
            if (auto* row = dynamic_cast<MenuFolderComponent*>(list.getChildComponent(index)))
                if (row->onClick)
                    row->onClick();

            return findSubmenu();
        }

        juce::Component top;
        juce::Component anchor;
        MenuListComponent list;
    };
};

static MenuListNestingTests menuListNestingTests;
