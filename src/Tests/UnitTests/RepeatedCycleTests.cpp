/*
  ==============================================================================

    RepeatedCycleTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <array>

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

#include "Tests/AllocationCounter.h"

//==============================================================================
/**
    One property, asserted across every component that carries show/hide or open/close state:
    doing the same cycle again must leave the same state behind, and must not accumulate anything.

    Organised by property rather than by system -- the exception to one-test-class-per-system --
    because the failure it looks for is not specific to any of these components. It is what
    PanelComponent's one-way-hide bug was (fixed 2026-07-10): a state transition that worked once
    and then could not be undone, invisible to every test that only ran the cycle a single time.
    A per-system test would have to be written to look for it three times over, and a fourth
    stateful component would silently not be covered.

    Two distinct failures are asserted separately, because one can happen without the other:
    **state corruption** (the cycle stops being reversible) and **accumulation** (each cycle leaves
    a child, a registration or a heap allocation behind, which is a leak rather than a wrong
    picture). Accumulation is measured as *stability between cycles*, not as zero: opening a menu
    legitimately allocates rows, and what would be a bug is the second identical cycle costing more
    than the first.

    **Listener counts are deliberately not asserted.** MenuListComponent registers itself as a JUCE
    global mouse listener while showing and removes itself on hide, and a leak there is exactly this
    file's subject -- but `juce::Desktop::mouseListeners` is private with no public count, so there
    is nothing to read. Recorded as a gap rather than approximated by something that would not
    actually see the leak.

    **Also not covered: the "nth instance in a row" case** from the original worry -- the 3rd
    OvertoneGenerator with no others in between. There is one generator lane today and the "+" slot
    does not exist yet, so there is nothing to instantiate repeatedly.
*/
class RepeatedCycleTests  : public juce::UnitTest
{
public:
    RepeatedCycleTests() : juce::UnitTest("Repeated open/close cycles", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();

        beginTest("PanelComponent: hiding and re-showing a child is repeatable, not one-way");
        {
            // OscillatorPanel has a header, so there is a real "above the content top" zone a
            // child's bounds can transiently land in -- the situation the one-way-hide bug needed.
            const auto key = ConfigKeys::OscillatorPanel;
            const int lowerY = contentTopOf(key);

            PanelComponent panel(key);
            panel.setBounds(0, 0, 300, 300);

            juce::Component child;
            panel.addAndMakeVisible(child);

            const int childCountAfterFirstCycle = [&]
            {
                starveThenRestore(panel, child, lowerY);
                return panel.getNumChildComponents();
            }();

            for (int cycle = 2; cycle <= cycles; ++cycle)
            {
                starveThenRestore(panel, child, lowerY);
                expect(child.isVisible(), "the child stopped coming back on cycle " + juce::String(cycle));
                expectEquals(panel.getNumChildComponents(), childCountAfterFirstCycle,
                             "the panel grew a child across repeated hide/show cycles");
            }
        }

        beginTest("MenuDropdownComponent: open/close leaves no state and no children behind");
        {
            constexpr auto dropdownKey = ConfigKeys::PresetBrowserMenuDropdown;

            juce::Component top;
            top.setSize(800, 600);
            MenuDropdownComponent dropdown(dropdownKey, folderMenu());
            top.addAndMakeVisible(dropdown);
            dropdown.setBounds(0, 0, 180, 28);

            const int childrenWhileClosed = top.getNumChildComponents();

            dropdown.open();
            expect(dropdown.isOpened(), "the list did not open at all, so nothing below is meaningful");
            const int childrenWhileOpen = top.getNumChildComponents();
            expect(childrenWhileOpen > childrenWhileClosed, "the open list never reached the top level");
            dropdown.close();

            for (int cycle = 2; cycle <= cycles; ++cycle)
            {
                dropdown.open();
                expect(dropdown.isOpened(), "the list refused to reopen on cycle " + juce::String(cycle));
                expectEquals(top.getNumChildComponents(), childrenWhileOpen,
                             "each open left another list on the top-level component");

                dropdown.close();
                expect(! dropdown.isOpened(), "the list stayed open after close on cycle " + juce::String(cycle));
                expectEquals(top.getNumChildComponents(), childrenWhileClosed,
                             "closing did not detach the list from the top-level component");
            }
        }

        beginTest("MenuListComponent: a folder toggles open and shut indefinitely");
        {
            const auto& config = factory.getMenuDropdownConfig(ConfigKeys::PresetBrowserMenuDropdown);

            juce::Component top;
            juce::Component anchor;
            top.setSize(800, 600);
            top.addAndMakeVisible(anchor);
            anchor.setBounds(0, 0, 180, 28);

            MenuListComponent list(config);
            list.setNodes(folderMenu(), [](const juce::String&, bool) {});
            expect(list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() }),
                   "the list did not show, so nothing below is meaningful");

            const int rowCount = rowsIn(list);

            for (int cycle = 1; cycle <= cycles; ++cycle)
            {
                clickFolderRow(list);
                expect(submenuOver(top, list) != nullptr,
                       "the folder stopped opening its submenu on cycle " + juce::String(cycle));

                clickFolderRow(list);
                expect(submenuOver(top, list) == nullptr,
                       "the folder stopped closing its submenu on cycle " + juce::String(cycle));

                expectEquals(rowsIn(list), rowCount,
                             "the list grew rows across repeated submenu cycles");
            }
        }

        beginTest("repeated open/close cycles allocate nothing at all");
        {
            // The accumulate-forever class of bug, which correct-looking state hides: a cycle that
            // retains an object still ends with everything visible in the right place. The bar was
            // going to be *stability* between cycles, on the assumption that opening a menu builds
            // rows -- it does not. MenuDropdownComponent builds its list and every row once, in its
            // constructor, and open()/close() only reparent and toggle visibility. So a steady-state
            // cycle allocates exactly zero, which is a stronger and simpler claim than stability.
            constexpr auto dropdownKey = ConfigKeys::PresetBrowserMenuDropdown;

            juce::Component top;
            top.setSize(800, 600);
            MenuDropdownComponent dropdown(dropdownKey, folderMenu());
            top.addAndMakeVisible(dropdown);
            dropdown.setBounds(0, 0, 180, 28);

            // Warm-up outside every counter: the first open populates one-off caches (fonts,
            // colours) a steady-state cycle never pays for again.
            dropdown.open();
            dropdown.close();

            std::array<int, cycles> perCycle {};
            for (auto& allocations : perCycle)
            {
                AllocationCounting::ScopedCounter counter;
                dropdown.open();
                dropdown.close();
                allocations = counter.getCount();
            }

            // A zero here is also what a broken counter reports, so the run needs proof the
            // instrument can still see an allocation at all before the zeros above mean anything.
            int selfCheck = 0;
            int forcedLength = 0;
            {
                AllocationCounting::ScopedCounter counter;
                forcedLength = (juce::String("menu") + juce::String(cycles)).length();
                selfCheck = counter.getCount();
            }

            // Asserted outside every counter scope: expectEquals builds juce::Strings, which the
            // counter would otherwise attribute to the cycle being measured.
            expect(forcedLength > 0, "the forced allocation did not happen");
            expect(selfCheck > 0,
                   "the counter saw no allocation while building a juce::String, so the global "
                   "operator new replacement is not in effect and every count here is meaningless");

            for (int cycle = 0; cycle < cycles; ++cycle)
                expectEquals(perCycle[(size_t) cycle], 0,
                             "open/close cycle " + juce::String(cycle + 1) + " allocated, so "
                             "something is being rebuilt or retained per cycle");
        }
    }

private:
    // Enough repetitions to show a per-cycle leak as a real difference, few enough to stay instant.
    static constexpr int cycles = 5;

    /** Menu content with one folder, so a submenu exists to toggle. */
    static std::vector<MenuNode> folderMenu()
    {
        return { { "Default", "default", {} },
                 { "Bass", {}, { { "Deep Sub", "bass/deep", {} }, { "Reese", "bass/reese", {} } } } };
    }

    /** The first Y a child can occupy without the panel hiding it: header height plus its padding. */
    static int contentTopOf(ConfigKeys::PanelType key)
    {
        auto& factory = ConfigFactory::getInstance();
        const auto& panel = factory.getPanelConfig(key);
        return factory.getHeaderConfig(panel.getHeaderKey()).getHeight()
             + factory.getEdgeConfig(*panel.getPaddingKey()).getTop();
    }

    /** Drives one full hide/show cycle: starve the child above the content top, then bring it back. */
    static void starveThenRestore(PanelComponent& panel, juce::Component& child, int lowerY)
    {
        child.setBounds(0, 0, 50, 50);
        panel.resized();

        child.setBounds(0, lowerY, 50, 50);
        panel.resized();
    }

    /** How many rows the list currently holds, counted through its public row accessor. */
    static int rowsIn(const MenuListComponent& list)
    {
        int count = 0;
        while (list.rowAt(count) != nullptr)
            ++count;
        return count;
    }

    /** Clicks the list's first folder row through its public onClick, as a real click does. */
    static void clickFolderRow(const MenuListComponent& list)
    {
        for (int i = 0; auto* row = list.rowAt(i); ++i)
            if (auto* folder = dynamic_cast<MenuFolderComponent*>(row))
            {
                if (folder->onClick)
                    folder->onClick();
                return;
            }
    }

    /** The submenu floating over `top`, which is a sibling of `list` there rather than its child. */
    static MenuListComponent* submenuOver(const juce::Component& top, const MenuListComponent& list)
    {
        for (int i = 0; i < top.getNumChildComponents(); ++i)
            if (auto* candidate = dynamic_cast<MenuListComponent*>(top.getChildComponent(i)))
                if (candidate != &list)
                    return candidate;
        return nullptr;
    }
};

static RepeatedCycleTests repeatedCycleTests;
