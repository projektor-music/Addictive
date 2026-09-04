/*
  ==============================================================================

    MenuListPlacementTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    Where an open menu puts itself horizontally, and what it does when its anchor is at a window edge.

    The sibling suite MenuListWidthTests covers how wide a list makes itself; this one covers the
    other half of the same rule, and exists because the two turned out to be one problem. A list that
    sizes from its content is far wider than the icon button it hangs from, and the main menu's button
    is the last thing on the header strip -- so most of the list opened past the right-hand edge of
    the plugin, with nothing clipping it and nothing failing.

    Every case anchors deliberately near an edge. The three existing menu suites all anchor at x = 0
    in an 800px window, which is exactly where both alignments agree and neither can be wrong.

    Positions are read back through getX()/getRight() against the anchor's own rectangle rather than
    against pixel constants, so the cases survive a font or config change and still say what they
    mean.

    Not covered: whether the chosen side reads as the natural one to a user -- that is feel, and only
    the developer can judge it.
*/
class MenuListPlacementTests  : public juce::UnitTest
{
public:
    MenuListPlacementTests() : juce::UnitTest("MenuListComponent placement", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();
        const auto& dropdownConfig = factory.getMenuDropdownConfig(ConfigKeys::WaveformDisplayMenuDropdown);

        // The real anchor from the real config: the main menu and the waveform display both hang
        // their list from an icon button this size, which is what makes the overflow so large.
        const int tinyAnchor = factory.getWaveformDisplayConfig(ConfigKeys::WaveformDisplayComponent)
                                      .getOptionsButtonSize();

        beginTest("a list anchored with room to its right opens left-aligned with its anchor");
        {
            // The default, and the case the fix must not break: MenuDropdownComponent relies on its
            // list lining up with the trigger it hangs from.
            Fixture f(dropdownConfig, 800, 600, tinyAnchor, 100);
            f.open({ leaf("Computed"), leaf("Measured"), leaf("Spectrum") });

            expectEquals(f.list.getX(), f.anchorX());
        }

        beginTest("a list anchored at the right edge opens leftward from the anchor's right edge");
        {
            // The developer's finding, stated as a test. Left-alignment would put the list's right
            // edge at the anchor's left edge plus a full column width, most of which is outside the
            // window.
            //
            // The anchor is held clear of the window's edge on purpose. Flush against it, aligning
            // to the anchor's right edge and merely clamping the list inside the window give the
            // SAME answer, and the case passes either way -- which it did, against a build with the
            // alignment rule removed. The margin is what separates the two.
            Fixture f(dropdownConfig, 800, 600, tinyAnchor, 800 - tinyAnchor - rightEdgeMargin);
            f.open({ leaf("Computed"), leaf("Measured"), leaf("Spectrum") });

            expectEquals(f.list.getRight(), f.anchorRight());
            expect(f.list.getWidth() > tinyAnchor);

            // Aligned, not clamped: a clamped list would sit hard against the window's edge.
            expect(f.list.getRight() < f.top.getWidth());
        }

        beginTest("no list is ever placed past either window edge");
        {
            // A sweep rather than two endpoints: the two alignments hand over somewhere in the
            // middle, and that hand-over is exactly where an off-by-one would hide.
            for (int anchorX = 0; anchorX <= 800 - tinyAnchor; anchorX += 7)
            {
                Fixture f(dropdownConfig, 800, 600, tinyAnchor, anchorX);
                f.open({ leaf("Computed"), leaf("Measured"), leaf("Spectrum") });

                expect(f.list.getX() >= 0);
                expect(f.list.getRight() <= f.top.getWidth());
            }
        }

        beginTest("a submenu of a leftward chain opens leftward too");
        {
            // Direction is inherited, not re-decided per level. A submenu that opened leftward has
            // the whole window to ITS right again, so deciding from room alone sends the next level
            // back rightward across the list that opened it.
            Fixture f(dropdownConfig, 800, 600, tinyAnchor, 800 - tinyAnchor - rightEdgeMargin);
            f.open({ folder("Outer", { folder("Inner", { leaf("Leaf") }) }) });

            auto* first = f.openFolder(f.list, 0);
            expect(first != nullptr);

            if (first != nullptr)
            {
                expectEquals(first->getRight(), f.list.getX());

                auto* second = f.openFolder(*first, 0);
                expect(second != nullptr);

                if (second != nullptr)
                {
                    expectEquals(second->getRight(), first->getX());
                    expect(second->getX() >= 0);
                }
            }
        }

        beginTest("a rightward chain still opens submenus to the right");
        {
            // The other half, restated so the stickiness cannot be implemented as "always leftward".
            Fixture f(dropdownConfig, 800, 600, tinyAnchor, 0);
            f.open({ folder("Outer", { folder("Inner", { leaf("Leaf") }) }) });

            auto* first = f.openFolder(f.list, 0);
            expect(first != nullptr);

            if (first != nullptr)
            {
                expectEquals(first->getX(), f.list.getRight());

                auto* second = f.openFolder(*first, 0);
                expect(second != nullptr);

                if (second != nullptr)
                    expectEquals(second->getX(), first->getRight());
            }
        }

        beginTest("updateBoundsFor places a list the way showFor would");
        {
            // The path a resize takes, and the one the fix is easiest to forget: it repeats showFor's
            // three positioning lines rather than calling into them.
            Fixture f(dropdownConfig, 800, 600, tinyAnchor, 100);
            f.open({ leaf("Computed"), leaf("Measured"), leaf("Spectrum") });

            f.moveAnchorTo(800 - tinyAnchor - rightEdgeMargin);
            f.list.updateBoundsFor(f.anchor, f.anchorLocalArea());

            expectEquals(f.list.getRight(), f.anchorRight());
            expect(f.list.getRight() < f.top.getWidth());
        }
    }

private:
    // How far the right-edge cases hold their anchor clear of the window. Any value that leaves the
    // anchor's right edge inside the window separates alignment from clamping; 30 is comfortably
    // more than the outline inset, so neither can be mistaken for the other.
    static constexpr int rightEdgeMargin = 30;

    static MenuNode leaf(const juce::String& label) { return { label, label, {} }; }
    static MenuNode folder(const juce::String& label, std::vector<MenuNode> children)
    {
        return { label, {}, std::move(children) };
    }

    /** A real hierarchy: a top-level component, an anchor placed inside it, and a floating list. */
    struct Fixture
    {
        Fixture(const MenuDropdownConfig& config, int topWidth, int topHeight,
                int anchorWidth, int anchorX)
            : list(config), anchorWidth(anchorWidth)
        {
            top.setSize(topWidth, topHeight);
            top.addAndMakeVisible(anchor);
            anchor.setBounds(anchorX, 0, anchorWidth, 28);
        }

        void open(const std::vector<MenuNode>& nodes)
        {
            list.setNodes(nodes, [](const juce::String&, bool) {});
            list.showFor(anchor, anchorLocalArea());
        }

        /** The area the callers pass: directly below the anchor, as wide as the anchor itself. */
        [[nodiscard]] juce::Rectangle<int> anchorLocalArea() const
        {
            return { 0, 28, anchorWidth, list.getPreferredHeight() };
        }

        void moveAnchorTo(int x) { anchor.setBounds(x, 0, anchorWidth, 28); }

        [[nodiscard]] int anchorX() const { return anchor.getX(); }
        [[nodiscard]] int anchorRight() const { return anchor.getRight(); }

        /**
            Clicks folder row `index` on `parent` and reports the list that appeared as a result.

            Every list in a chain is a child of `top`, so "the submenu" cannot be found by identity
            alone past the first level. This diffs the children instead: whichever list was not there
            before the click is the one the click opened.
        */
        MenuListComponent* openFolder(MenuListComponent& parent, int index)
        {
            const auto before = openLists();

            if (auto* row = dynamic_cast<MenuFolderComponent*>(parent.rowAt(index)))
                if (row->onClick)
                    row->onClick();

            for (auto* candidate : openLists())
                if (std::find(before.begin(), before.end(), candidate) == before.end())
                    return candidate;

            return nullptr;
        }

        /** Every menu list currently floating over `top`, in child order. */
        [[nodiscard]] std::vector<MenuListComponent*> openLists() const
        {
            std::vector<MenuListComponent*> found;

            for (int i = 0; i < top.getNumChildComponents(); ++i)
                if (auto* candidate = dynamic_cast<MenuListComponent*>(top.getChildComponent(i)))
                    found.push_back(candidate);

            return found;
        }

        juce::Component top;
        juce::Component anchor;
        MenuListComponent list;
        int anchorWidth;
    };
};

static MenuListPlacementTests menuListPlacementTests;
