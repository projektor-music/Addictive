/*
  ==============================================================================

    PanelComponentTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    Regression coverage for the one-way-hide bug (fixed 2026-07-10), and for which edge a minimized
    panel keeps.

    A child the panel hid *itself* -- because a transient starvation put it above getContentTop() --
    must be re-shown once its bounds are valid again on a later routine, non-forced resize. A child
    hidden by external logic, an inactive tab say, must stay hidden through that same resize. The two
    cases exist because those two situations were once indistinguishable from isVisible() alone,
    which is what made the starvation permanent.

    The minimize cases pin a direction rather than a size. Until 2026-09-06 every panel kept its TOP
    edge, which is backwards for a dock pinned to the bottom of the window -- its header floated up
    to where the panel's top used to be. Both directions are asserted, so making one work cannot
    silently invert the other.
*/
class PanelComponentTests  : public juce::UnitTest
{
public:
    PanelComponentTests() : juce::UnitTest("PanelComponent", "Graphics") {}

    void runTest() override
    {
        // OscillatorPanel has a header, so getContentTop() > 0 and there is a real
        // "above the header" zone a child's Y can transiently land in.
        const auto key = ConfigKeys::OscillatorPanel;
        const int headerHeight = ConfigFactory::getInstance()
            .getHeaderConfig(ConfigFactory::getInstance().getPanelConfig(key).getHeaderKey())
            .getHeight();
        // Read from the same key the panel reads, rather than restated here. This used to duplicate
        // a private lowerOffset member with no accessor, so changing that constant silently stopped
        // this test probing the boundary it means to.
        const int lowerY = headerHeight + ConfigFactory::getInstance()
            .getEdgeConfig(*ConfigFactory::getInstance().getPanelConfig(key).getPaddingKey()).getTop();

        beginTest("a child the panel hid itself is re-shown on a later routine resize");
        {
            PanelComponent panel(key);
            panel.setBounds(0, 0, 300, 300);

            juce::Component child;
            panel.addAndMakeVisible(child);

            // Valid position: routine layout should show it.
            child.setBounds(0, lowerY, 50, 50);
            panel.resized();
            expect(child.isVisible(), "child within content bounds should be visible");

            // Transient starvation: bounds move above the header threshold.
            child.setBounds(0, 0, 50, 50);
            panel.resized();
            expect(!child.isVisible(), "child above content top should be hidden by the panel");

            // Recovery: bounds return to a valid position on a routine (non-forced) resize.
            child.setBounds(0, lowerY, 50, 50);
            panel.resized();
            expect(child.isVisible(), "child must be re-shown once its bounds are valid again, "
                                       "even on a routine (non-forced) resize");
        }

        beginTest("a child hidden by external logic stays hidden through a routine resize");
        {
            PanelComponent panel(key);
            panel.setBounds(0, 0, 300, 300);

            juce::Component child;
            panel.addAndMakeVisible(child);
            child.setBounds(0, lowerY, 50, 50);
            panel.resized();
            expect(child.isVisible());

            // External logic (e.g. a parent managing inactive tabs) hides the child directly --
            // its bounds never left the valid zone, so the panel itself never hid it.
            child.setVisible(false);

            panel.resized();
            expect(!child.isVisible(), "a routine resize must not resurrect a child hidden externally");
        }

        beginTest("a top-minimizing panel keeps its top edge");
        {
            // The default, and every panel's behaviour before 2026-09-06. Asserted so that teaching
            // the dock to minimize downward cannot quietly invert it.
            PanelComponent panel(key);
            panel.setBounds(0, 40, 300, 300);

            panel.minimize();

            expectEquals(panel.getY(), 40);
            expectEquals(panel.getHeight(), lowerY);
        }

        beginTest("a bottom-minimizing panel keeps its bottom edge");
        {
            PanelComponent panel(ConfigKeys::ModulationPanel);
            panel.setBounds(0, 40, 300, 300);

            panel.minimize();

            expectEquals(panel.getBottom(), 340);
            expect(panel.getY() > 40, "a bottom-anchored panel's top edge must move down");
        }

        beginTest("restoring returns to the captured height");
        {
            for (const auto panelKey : { key, ConfigKeys::ModulationPanel })
            {
                PanelComponent panel(panelKey);
                panel.setBounds(0, 40, 300, 300);

                panel.minimize();
                panel.minimize();

                // Y as well as height: a bottom-anchored panel that restored its height without its
                // position would sit one header strip lower every time it was toggled.
                expectEquals(panel.getY(), 40);
                expectEquals(panel.getHeight(), 300);
            }
        }

        beginTest("getEffectiveHeight reports the header strip when minimized");
        {
            PanelComponent panel(key);
            panel.setBounds(0, 0, 300, 300);

            expectEquals(panel.getEffectiveHeight(400), 400);

            panel.minimize();
            expectEquals(panel.getEffectiveHeight(400), lowerY);

            panel.minimize();
            expectEquals(panel.getEffectiveHeight(400), 400);
        }

        beginTest("getEffectiveHeight answers before the panel has any bounds");
        {
            // The case a real owner hits on its FIRST layout pass. Reporting the panel's own height
            // there asked for zero, was given zero, and stayed at zero for the editor's whole life --
            // the modulator dock simply never appeared.
            PanelComponent panel(key);

            expectEquals(panel.getEffectiveHeight(270), 270);
        }

        beginTest("onMinimizeChanged fires after the bounds are settled");
        {
            // An owner laying out from a stale height is invisible until the frame after, so what is
            // asserted is what the callback SEES, not merely that it ran.
            PanelComponent panel(ConfigKeys::ModulationPanel);
            panel.setBounds(0, 40, 300, 300);

            int calls = 0;
            int seenHeight = 0;
            panel.onMinimizeChanged = [&] { ++calls; seenHeight = panel.getEffectiveHeight(300); };

            panel.minimize();

            expectEquals(calls, 1);
            expectEquals(seenHeight, panel.getEffectiveHeight(300));
        }

        beginTest("a headerless panel is unaffected");
        {
            // minimize() is only reachable from a header's button, but it has always handled a
            // headerless panel and must keep doing so rather than starting to divide by a header.
            PanelComponent panel(ConfigKeys::AhdsrPanel);
            panel.setBounds(0, 40, 300, 300);

            panel.minimize();

            expectEquals(panel.getEffectiveHeight(300), 0);
            expectEquals(panel.getY(), 40);

            panel.minimize();
            expectEquals(panel.getHeight(), 300);
        }
    }
};

static PanelComponentTests panelComponentTests;
