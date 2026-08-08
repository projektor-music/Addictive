/*
  ==============================================================================

    MenuListScaleTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Util/Constants.h"

//==============================================================================
/**
    Measures what a few hundred rows actually costs, rather than assuming it is too many.

    This is the "does the dropdown hitch with hundreds of presets" question, answered with numbers.
    It logs build time, row count and total list height, and asserts only the structural facts --
    timings are logged, never asserted, because a threshold tuned on one machine in a Debug build is
    a false failure waiting to happen.

    Read the logged output rather than only the pass/fail: a green run here means "still measurable",
    not "still fast".
*/
class MenuListScaleTests  : public juce::UnitTest
{
public:
    MenuListScaleTests() : juce::UnitTest("MenuListComponent scale", "Graphics") {}

    void runTest() override
    {
        const auto& dropdownConfig = ConfigFactory::getInstance()
            .getMenuDropdownConfig(ConfigKeys::PresetBrowserMenuDropdown);
        const int rowHeight = ConfigFactory::getInstance()
            .getMenuItemConfig(dropdownConfig.getItemKey()).getRowHeight();

        beginTest("a few hundred rows: build cost, component count, and resulting height");
        {
            constexpr int rowCount = 500;

            std::vector<MenuNode> many;
            many.reserve(rowCount);
            for (int i = 0; i < rowCount; ++i)
                many.push_back({ "Preset " + juce::String(i), "preset/" + juce::String(i), {} });

            MenuListComponent list(dropdownConfig);

            const auto buildStart = juce::Time::getMillisecondCounterHiRes();
            list.setNodes(many, [](const juce::String&, bool) {});
            const auto buildMs = juce::Time::getMillisecondCounterHiRes() - buildStart;

            list.setSize(180, list.getPreferredHeight());

            // Renders the ENTIRE list, including the ~94% of it that no window could show. A real
            // window clips to its own bounds, so this is an upper bound nobody actually pays -- it is
            // measured to show that the cost scales with total height rather than visible height,
            // which is what a virtualized list would change.
            const auto paintStart = juce::Time::getMillisecondCounterHiRes();
            const auto snapshot = list.createComponentSnapshot(list.getLocalBounds());
            const auto paintMs = juce::Time::getMillisecondCounterHiRes() - paintStart;

            // One live component per row, which is the thing virtualization would remove.
            // Rows are children of the viewport-held holder now, so they are counted through rowAt().
            expect(list.rowAt(rowCount - 1) != nullptr);
            expect(list.rowAt(rowCount) == nullptr);
            // Plus the outline the list reserves on its top and bottom edges.
            const int inset = (int) dropdownConfig.getOutlineWidth();
            expectEquals(list.getPreferredHeight(), rowHeight * rowCount + inset * 2);
            expect(snapshot.isValid());

            logMessage("  rows                 : " + juce::String(rowCount));
            logMessage("  live row components  : " + juce::String(rowCount));
            logMessage("  setNodes()           : " + juce::String(buildMs, 2) + " ms");
            logMessage("  full off-screen paint: " + juce::String(paintMs, 2) + " ms (upper bound; a window clips)");
            logMessage("  list height          : " + juce::String(list.getPreferredHeight()) + " px");
            logMessage("  editor height        : " + juce::String(Constants::height) + " px");
            logMessage("  times taller than editor : "
                       + juce::String((double) list.getPreferredHeight() / (double) Constants::height, 1));
        }

        beginTest("rows wrap into columns before anything scrolls, up to the configured maximum");
        {
            // The whole point of columns: a window is far wider than it is tall, so spending width
            // keeps options visible where spending a scrollbar hides them.
            const int maxColumns = dropdownConfig.getMaxColumns();

            juce::Component top;
            // Wide enough that the config's maximum is the binding limit, not the window.
            top.setSize(2000, 300);

            juce::Component anchor;
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, 180, 28);

            std::vector<MenuNode> many;
            for (int i = 0; i < 400; ++i)
                many.push_back({ "Preset " + juce::String(i), "p/" + juce::String(i), {} });

            MenuListComponent list(dropdownConfig);
            list.setNodes(many, [](const juce::String&, bool) {});
            expect(list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() }));

            // Grew sideways, not down: far wider than one column, and no taller than the window.
            expect(list.getWidth() > 180);
            expect(list.getBottom() <= top.getHeight());

            // Asked for rather than derived: the list's width also carries its outline and, when it
            // scrolls, a scrollbar -- so back-computing the count from pixels reports one too few.
            const int columnsShown = list.getColumnCount();
            logMessage("  columns shown : " + juce::String(columnsShown));
            logMessage("  max columns   : " + juce::String(maxColumns));
            logMessage("  list width    : " + juce::String(list.getWidth()) + " px");

            expect(columnsShown <= maxColumns);
            expect(columnsShown > 1);
        }

        beginTest("the grid fills row by row, and its height is a whole number of rows");
        {
            juce::Component top;
            top.setSize(2000, 300);

            juce::Component anchor;
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, 180, 28);

            std::vector<MenuNode> many;
            for (int i = 0; i < 400; ++i)
                many.push_back({ "Preset " + juce::String(i), "p/" + juce::String(i), {} });

            MenuListComponent list(dropdownConfig);
            list.setNodes(many, [](const juce::String&, bool) {});
            expect(list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() }));

            const int columns = list.getColumnCount();
            const int rowHeight = ConfigFactory::getInstance()
                .getMenuItemConfig(dropdownConfig.getItemKey()).getRowHeight();
            const int inset = (int) dropdownConfig.getOutlineWidth();

            expect(columns > 1);

            // Row-major: the second entry sits beside the first, not beneath it.
            auto* first  = list.rowAt(0);
            auto* second = list.rowAt(1);
            expect(first != nullptr && second != nullptr);
            expectEquals(second->getY(), first->getY());
            expect(second->getX() > first->getX());

            // And the entry one full row along drops down by exactly one row.
            auto* nextRow = list.rowAt(columns);
            expect(nextRow != nullptr);
            expectEquals(nextRow->getX(), first->getX());
            expectEquals(nextRow->getY(), first->getY() + rowHeight);

            // No sliced row at the bottom edge: the visible height is whole rows plus the outline.
            expectEquals((list.getHeight() - inset * 2) % rowHeight, 0);
        }

        beginTest("a narrow window overrides the column maximum");
        {
            // Six columns are worth nothing if only one fits: the window has the final say, and what
            // it refuses is what the horizontal scroll reaches instead.
            juce::Component top;
            top.setSize(220, 300);

            juce::Component anchor;
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, 180, 28);

            std::vector<MenuNode> many;
            for (int i = 0; i < 400; ++i)
                many.push_back({ "Preset " + juce::String(i), "p/" + juce::String(i), {} });

            MenuListComponent list(dropdownConfig);
            list.setNodes(many, [](const juce::String&, bool) {});
            expect(list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() }));

            expect(list.getRight() <= top.getWidth());
            expect(list.rowAt(399) != nullptr);
        }

        beginTest("a floating list caps itself to the window instead of running off it");
        {
            // Replaces an earlier case asserting the opposite. Until 2026-08-08 the list took its
            // full preferred height, so a folder of 100 presets simply extended past the window and
            // every row below the edge was unreachable.
            juce::Component top;
            top.setSize(400, 300);

            juce::Component anchor;
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, 180, 28);

            std::vector<MenuNode> many;
            for (int i = 0; i < 100; ++i)
                many.push_back({ "Preset " + juce::String(i), "p/" + juce::String(i), {} });

            MenuListComponent list(dropdownConfig);
            list.setNodes(many, [](const juce::String&, bool) {});
            expect(list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() }));

            // The ideal is far taller than the window; what renders is not.
            expect(list.getPreferredHeight() > top.getHeight());
            expect(list.getBottom() <= top.getHeight());
            expect(list.getY() >= 0);

            logMessage("  ideal height  : " + juce::String(list.getPreferredHeight()) + " px");
            logMessage("  actual height : " + juce::String(list.getHeight()) + " px");
            logMessage("  window height : " + juce::String(top.getHeight()) + " px");

            // Every row still exists and is reachable -- through the scroll, not on screen at once.
            expect(list.rowAt(99) != nullptr);
        }
    }
};

static MenuListScaleTests menuListScaleTests;
