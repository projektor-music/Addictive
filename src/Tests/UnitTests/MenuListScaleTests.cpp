/*
  ==============================================================================

    MenuListScaleTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Util/Constants.h"

namespace
{
    //==============================================================================
    /**
        Counts how many times JUCE paints one row, without changing anything about what is painted.

        `juce::CachedComponentImage` is JUCE's per-component paint hook: with one installed, a
        parent's paint calls it instead of the component's own `paintEntireComponent()`. This one
        counts and then makes that exact call, so the pixels drawn and the work done match an
        uninstrumented run. What it reports is therefore paints JUCE actually *decided* to perform,
        which is the question -- not paints a test asked for.

        Preferred over a counter inside `MenuItemComponent::paint()`: it keeps test-only state out
        of production code, and it counts item rows and folder rows through one mechanism rather
        than needing the same field added to both.

        Holds both references for this object's lifetime. The row owns this probe so it cannot
        outlive it, but `sharedCount` must be declared *before* the list whose rows carry the
        probes, or it dies first.
    */
    class RowPaintCounter  : public juce::CachedComponentImage
    {
    public:
        /** Counts every paint of `rowToWatch` into `sharedCount`. */
        RowPaintCounter(juce::Component& rowToWatch, int& sharedCount)
            : row(rowToWatch), count(sharedCount)
        {
        }

        void paint(juce::Graphics& g) override
        {
            ++count;
            row.paintEntireComponent(g, false);
        }

        /** True, so invalidation propagates exactly as it would with no probe installed. */
        bool invalidateAll() override { return true; }

        /** True, so invalidation propagates exactly as it would with no probe installed. */
        bool invalidate(const juce::Rectangle<int>&) override { return true; }

        void releaseResources() override {}

    private:
        juce::Component& row;
        int& count;

        JUCE_DECLARE_NON_COPYABLE (RowPaintCounter)
    };
}

//==============================================================================
/**
    Measures what a few hundred rows actually costs, rather than assuming it is too many.

    This is the "does the dropdown hitch with hundreds of presets" question, answered with numbers.
    It logs build time, row count and total list height, and asserts only the structural facts --
    timings are logged, never asserted, because a threshold tuned on one machine in a Debug build is
    a false failure waiting to happen.

    Read the logged output rather than only the pass/fail: a green run here means "still measurable",
    not "still fast".

    Two different costs are measured and must not be confused, because conflating them produced a
    wrong conclusion once already. **Opening** a menu pays a clipped paint once; **scrolling** an
    open one pays it every frame. A ruling that virtualization was unnecessary was drawn from the
    first and quietly applied to the second, so the scroll case exists to hold that distinction open.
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

        beginTest("a scroll step paints the rows on screen, not the rows in the list");
        {
            // The case beside it measures OPENING a menu; this one measures SCROLLING an open one.
            // Conflating the two produced the wrong conclusion once already: a snapshot pays a
            // clipped paint once, where scrolling pays it every frame.
            //
            // The claim asserted is a COUNT, never a duration. This binary is Debug, so a
            // millisecond figure from it is unoptimised and comparing it to a frame budget would
            // pass or fail for reasons that have nothing to do with the code. Times are logged for
            // orientation and asserted on by nothing.
            /** What one run of the scroll measurement produced, for one row count and window size. */
            struct ScrollCost
            {
                /** The most rows any single scroll step painted -- the figure the claim rests on. */
                int worstRowPaints = 0;

                /** The most rows that could be on screen at once, which the count above must not exceed. */
                int bound = 0;

                int columns = 0;
                int rowsPerColumn = 0;

                /** Debug-build timing, logged for orientation. Never a pass condition. */
                double worstStepMs = 0.0;
            };

            auto measure = [this, &dropdownConfig, rowHeight] (const int rowCount,
                                                               const int topWidth,
                                                               const int topHeight,
                                                               const int anchorWidth)
            {
                juce::Component top;
                top.setSize(topWidth, topHeight);

                juce::Component anchor;
                top.addAndMakeVisible(anchor);
                anchor.setBounds(0, 0, anchorWidth, 28);

                std::vector<MenuNode> many;
                many.reserve((size_t) rowCount);
                for (int i = 0; i < rowCount; ++i)
                    many.push_back({ "Preset " + juce::String(i), "p/" + juce::String(i), {} });

                // Declared before the list on purpose: the rows own the probes that write to it, so
                // it has to outlive them.
                int rowPaints = 0;

                MenuListComponent list(dropdownConfig);
                list.setNodes(many, [](const juce::String&, bool) {});
                expect(list.showFor(anchor, { 0, 28, anchorWidth, list.getPreferredHeight() }));

                for (int i = 0; i < rowCount; ++i)
                    if (auto* row = list.rowAt(i))
                        row->setCachedComponentImage(new RowPaintCounter(*row, rowPaints));

                const int inset = (int) dropdownConfig.getOutlineWidth();
                const int viewportHeight = list.getHeight() - inset * 2;

                ScrollCost cost;
                cost.columns = list.getColumnCount();

                // A band of this height crosses at most this many rows wherever it starts: the whole
                // rows inside it, plus the partial one it clips at each edge.
                cost.rowsPerColumn = (viewportHeight + rowHeight - 1) / rowHeight + 1;
                cost.bound = cost.columns * cost.rowsPerColumn;

                // Half a row per step, which is the awkward size: every step leaves a partial row at
                // both edges, so no step can come out cheap by landing on a row boundary.
                const int stepPx = juce::jmax(1, rowHeight / 2);

                for (int step = 1; step <= 8; ++step)
                {
                    list.setScrollOffset(step * stepPx);

                    rowPaints = 0;
                    const auto start = juce::Time::getMillisecondCounterHiRes();
                    // Clipped to the list's own bounds, which is what a window does. The unclipped
                    // paint above is an upper bound nobody pays; this is the frame a scroll costs.
                    const auto frame = list.createComponentSnapshot(list.getLocalBounds());
                    const auto ms = juce::Time::getMillisecondCounterHiRes() - start;

                    expect(frame.isValid());
                    cost.worstRowPaints = juce::jmax(cost.worstRowPaints, rowPaints);
                    cost.worstStepMs = juce::jmax(cost.worstStepMs, ms);
                }

                // The list has to have actually scrolled, or all eight steps measured the same frame
                // and the comparison below is between two numbers that were never in question.
                expect(list.getScrollOffset() > 0);

                // A probe that stopped firing reports zero, which is indistinguishable from a pass.
                // Any scrolled list paints several rows, so a count of one or fewer means the
                // instrument broke rather than that the list got cheap.
                expect(cost.worstRowPaints > 1);
                expect(cost.worstRowPaints <= cost.bound);

                return cost;
            };

            auto report = [this] (const juce::String& label, const ScrollCost& cost, int rowCount)
            {
                logMessage("  " + label + ":");
                logMessage("    rows in list        : " + juce::String(rowCount));
                logMessage("    columns             : " + juce::String(cost.columns));
                logMessage("    rows on screen      : " + juce::String(cost.rowsPerColumn)
                           + " per column, " + juce::String(cost.bound) + " total");
                logMessage("    row paints per step : " + juce::String(cost.worstRowPaints) + " (worst of 8)");
                logMessage("    per-step paint      : " + juce::String(cost.worstStepMs, 2)
                           + " ms (Debug build -- orientation only, never a threshold)");
            };

            // One column, so the two row counts differ in nothing but their length. A narrow window
            // is what forces that: the grid would otherwise spend width first and the wide case
            // below would be measuring two different geometries.
            const auto narrowShort = measure(50,  220, 300, 180);
            const auto narrowLong  = measure(400, 220, 300, 180);

            report("narrow window, 50 rows",  narrowShort, 50);
            report("narrow window, 400 rows", narrowLong,  400);

            // The whole diagnostic in one line: eight times the rows, same cost per step.
            expectEquals(narrowLong.worstRowPaints, narrowShort.worstRowPaints);

            // And again at the real editor's size, where the grid runs several columns wide and a
            // "screenful" is a hundred rows rather than a dozen. Both counts scroll: below roughly
            // 350 presets the grid fits four columns of thirty and never scrolls at all.
            const auto wideShort = measure(400,  Constants::width, Constants::height, 300);
            const auto wideLong  = measure(1200, Constants::width, Constants::height, 300);

            report("editor-sized window, 400 rows",  wideShort,  400);
            report("editor-sized window, 1200 rows", wideLong,   1200);

            expectEquals(wideLong.worstRowPaints, wideShort.worstRowPaints);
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
