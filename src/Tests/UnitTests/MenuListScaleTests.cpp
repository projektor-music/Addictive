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
            expectEquals(list.getNumChildComponents(), rowCount);
            // Plus the outline the list reserves on its top and bottom edges.
            const int inset = (int) dropdownConfig.getOutlineWidth();
            expectEquals(list.getPreferredHeight(), rowHeight * rowCount + inset * 2);
            expect(snapshot.isValid());

            logMessage("  rows                 : " + juce::String(rowCount));
            logMessage("  child components     : " + juce::String(list.getNumChildComponents()));
            logMessage("  setNodes()           : " + juce::String(buildMs, 2) + " ms");
            logMessage("  full off-screen paint: " + juce::String(paintMs, 2) + " ms (upper bound; a window clips)");
            logMessage("  list height          : " + juce::String(list.getPreferredHeight()) + " px");
            logMessage("  editor height        : " + juce::String(Constants::height) + " px");
            logMessage("  times taller than editor : "
                       + juce::String((double) list.getPreferredHeight() / (double) Constants::height, 1));
        }

        beginTest("the list has no scrolling, so height is the binding constraint");
        {
            // The finding this whole measurement produced: long before row count becomes a paint
            // cost, the list grows past the window and has no way to scroll. Nothing here can fail
            // -- it records the absence of a mechanism, so it reads as deliberate rather than as an
            // oversight nobody noticed.
            MenuListComponent list(dropdownConfig);
            list.setNodes(makeFlatMenu({ "A", "B", "C" }), [](const juce::String&, bool) {});

            const int rowsThatFitInTheEditor = Constants::height / rowHeight;
            logMessage("  rows that fit in a full-height editor : " + juce::String(rowsThatFitInTheEditor));

            expect(rowsThatFitInTheEditor > 0);
        }
    }
};

static MenuListScaleTests menuListScaleTests;
