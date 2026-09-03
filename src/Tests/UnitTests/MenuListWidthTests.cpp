/*
  ==============================================================================

    MenuListWidthTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    How wide an open menu makes itself, and what it refuses to take that answer from.

    Written for a bug the three existing menu suites could not have caught: every one of them opens
    its list on an anchor 180px wide, while the waveform display anchors on an 18px icon button. The
    list took its column width from the anchor, so every row rendered as an ellipsis and nothing
    failed. These cases anchor deliberately small.

    Widths are read back through getWidth() and getColumnCount() rather than from any internal, and
    the expected label width is measured with the same call the rows draw through -- a hardcoded
    pixel count would break on any font change and say nothing about why.

    Not covered: what the ellipsis looks like when a label really is longer than the ceiling. That is
    a painting question, and the ceiling binding at all is the mechanical half of it.
*/
class MenuListWidthTests  : public juce::UnitTest
{
public:
    MenuListWidthTests() : juce::UnitTest("MenuListComponent width", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();
        const auto& dropdownConfig = factory.getMenuDropdownConfig(ConfigKeys::WaveformDisplayMenuDropdown);
        const auto& itemConfig = factory.getMenuItemConfig(dropdownConfig.getItemKey());

        // The list reserves its outline on both side edges, so the column is the width minus that.
        const int inset = (int) dropdownConfig.getOutlineWidth();

        // The real anchor from the real config, not a stand-in: the bug is that this number reached
        // the column width at all, so the test should notice if it changes.
        const int tinyAnchor = factory.getWaveformDisplayConfig(ConfigKeys::WaveformDisplayComponent)
                                      .getOptionsButtonSize();

        beginTest("a list anchored on a tiny button still fits its labels");
        {
            // The developer's finding, stated as a test. These are the waveform display's own View
            // submenu labels, opened against its own options button.
            Fixture f(dropdownConfig, 800, 600, tinyAnchor);
            f.open({ leaf("Computed"), leaf("Measured"), leaf("Spectrum") });

            expectEquals(f.list.getColumnCount(), 1);
            expect(columnWidthOf(f.list, inset)
                       >= labelWidth(itemConfig, "Spectrum") + rowPaddingWidth(f.list));
        }

        beginTest("a folder row leaves room for its caret as well as its label");
        {
            // A folder reserves a square of the text height at its right edge, so its label has that
            // much less room than a leaf's at the same width. Measuring the label alone would size
            // the column one caret too narrow and put the ellipsis back on every folder.
            Fixture f(dropdownConfig, 800, 600, tinyAnchor);
            f.open({ folder("Normalised", { leaf("A") }) });

            expect(columnWidthOf(f.list, inset)
                       >= labelWidth(itemConfig, "Normalised") + itemConfig.getTextHeight()
                              + rowPaddingWidth(f.list));
        }

        beginTest("a submenu wider than its parent is not narrowed to it");
        {
            // A submenu inherits its parent's width so the chain never narrows going right. It must
            // not inherit it as a CEILING: the View submenu's labels are longer than the root's, so
            // an inherited width would just move the ellipsis one level down.
            const juce::String longChild = "An Extremely Long View Name";

            Fixture f(dropdownConfig, 1600, 600, tinyAnchor);
            f.open({ folder("V", { leaf(longChild) }) });

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);

            if (submenu != nullptr)
            {
                expect(columnWidthOf(*submenu, inset)
                           >= labelWidth(itemConfig, longChild) + rowPaddingWidth(*submenu));
                expect(submenu->getWidth() > f.list.getWidth());
            }
        }

        beginTest("a submenu narrower than its parent still takes the parent's width");
        {
            // The other half of the same rule, and the reason it is a jmax rather than a swap: the
            // chain widens going right or stays put, never steps back in.
            Fixture f(dropdownConfig, 1600, 600, tinyAnchor);
            f.open({ folder("An Extremely Long Group Name", { leaf("A") }) });

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);

            if (submenu != nullptr)
                expectEquals(submenu->getWidth(), f.list.getWidth());
        }

        beginTest("the configured floor and ceiling both bind");
        {
            // Without the floor a menu of one-character labels renders as a sliver; without the
            // ceiling one long entry drags the whole list across the window.
            Fixture floored(dropdownConfig, 800, 600, tinyAnchor);
            floored.open({ leaf("A") });
            expectEquals(columnWidthOf(floored.list, inset), dropdownConfig.getMinColumnWidth());

            Fixture capped(dropdownConfig, 800, 600, tinyAnchor);
            capped.open({ leaf(juce::String::repeatedString("wide ", 60)) });
            expectEquals(columnWidthOf(capped.list, inset), dropdownConfig.getMaxColumnWidth());
        }

        beginTest("a wide anchor is still a floor, so a dropdown's list matches its trigger");
        {
            // The other caller: MenuDropdownComponent passes its own full width, and its list is
            // expected to line up with the visible trigger. Content sizing must only ever widen that
            // -- a list narrower than the trigger it hangs from reads as broken.
            const int wideAnchor = dropdownConfig.getMaxColumnWidth() + 120;

            Fixture f(dropdownConfig, 1600, 600, wideAnchor);
            f.open({ leaf("A") });

            expectEquals(columnWidthOf(f.list, inset), wideAnchor - inset * 2);
        }
    }

private:
    static MenuNode leaf(const juce::String& label) { return { label, label, {} }; }
    static MenuNode folder(const juce::String& label, std::vector<MenuNode> children)
    {
        return { label, {}, std::move(children) };
    }

    /** One column's width, which is all a single-column list's width carries besides its outline. */
    static int columnWidthOf(const MenuListComponent& list, int inset)
    {
        return list.getWidth() - inset * 2;
    }

    /** The label's drawn width, measured through the same call the rows draw with. */
    static int labelWidth(const MenuItemConfig& itemConfig, const juce::String& text)
    {
        const auto font = FontManager::getInstance().get(itemConfig.getFont())
                              .withHeight((float) itemConfig.getTextHeight());

        return juce::GlyphArrangement::getStringWidthInt(font, text);
    }

    /**
        The horizontal padding a row actually insets its label by.

        Asked of the row rather than resolved from the config, because edge sizes are scaled by the
        global step and the row is the thing that knows whether it was transformed. Returns 0 for an
        empty list, which has no row to ask and no label to fit either.
    */
    static int rowPaddingWidth(const MenuListComponent& list)
    {
        if (const auto* participant = dynamic_cast<const LayoutParticipant*>(list.rowAt(0)))
            return participant->getTotalPaddingWidth();

        return 0;
    }

    /** A real hierarchy: a top-level component, an anchor inside it, and a list floating over it. */
    struct Fixture
    {
        Fixture(const MenuDropdownConfig& config, int topWidth, int topHeight, int anchorWidth)
            : list(config), anchorWidth(anchorWidth)
        {
            top.setSize(topWidth, topHeight);
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, anchorWidth, 28);
        }

        void open(const std::vector<MenuNode>& nodes)
        {
            list.setNodes(nodes, [](const juce::String&, bool) {});
            list.showFor(anchor, { 0, 28, anchorWidth, list.getPreferredHeight() });
        }

        /** Clicks row `index` through its public onClick, then reports the resulting submenu. */
        MenuListComponent* clickRowAndFindSubmenu(int index)
        {
            if (auto* row = dynamic_cast<MenuFolderComponent*>(list.rowAt(index)))
                if (row->onClick)
                    row->onClick();

            for (int i = 0; i < top.getNumChildComponents(); ++i)
                if (auto* candidate = dynamic_cast<MenuListComponent*>(top.getChildComponent(i)))
                    if (candidate != &list)
                        return candidate;

            return nullptr;
        }

        juce::Component top;
        juce::Component anchor;
        MenuListComponent list;
        int anchorWidth;
    };
};

static MenuListWidthTests menuListWidthTests;
