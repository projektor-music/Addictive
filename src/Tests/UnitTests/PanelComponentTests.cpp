#include <JuceHeader.h>

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/*
    Regression coverage for the one-way-hide bug fixed in resizes-implementation
    plan Chapter 4.1: a child the panel itself hid (because a transient starvation
    put it above getContentTop()) must be re-shown once its bounds become valid
    again on a later routine (non-forced) resize -- as opposed to a child hidden by
    external logic (e.g. an inactive tab), which must stay hidden through a routine
    resize.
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
        const int lowerY = headerHeight + 3; // matches PanelComponent's own lowerOffset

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
    }
};

static PanelComponentTests panelComponentTests;
