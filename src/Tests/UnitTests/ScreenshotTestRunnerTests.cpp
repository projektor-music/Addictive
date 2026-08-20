/*
  ==============================================================================

    ScreenshotTestRunnerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Tests/ScreenshotTestRunner.h"

//==============================================================================
/**
    Coverage for the harness's own image comparison, driven directly through its two static helpers.

    The size-mismatch case is the reason this file exists. buildDiffOverlay() used to size its loop
    from the baseline and index straight into both bitmaps, and JUCE's pixel accessors do no bounds
    checking -- so a smaller render was an out-of-bounds read. That path is ordinary rather than
    exotic: percentPixelsDiffering() reports a mismatch as a full 100%, the entry fails, and a
    failing entry under --details is exactly what calls for an overlay.
*/
class ScreenshotTestRunnerTests  : public juce::UnitTest
{
public:
    ScreenshotTestRunnerTests() : juce::UnitTest("ScreenshotTestRunner comparison", "Graphics") {}

    void runTest() override
    {
        beginTest("differently sized images produce no overlay rather than an out-of-bounds read");
        {
            const juce::Image baseline = filled(40, 20, juce::Colours::red);

            // Smaller in both axes, then in one axis each way: the original defect only read out of
            // bounds when the render was the smaller of the two, so a single case could pass while
            // the guard was wrong in the direction that mattered.
            for (const auto renderedSize : { juce::Point<int>(20, 10),
                                             juce::Point<int>(20, 20),
                                             juce::Point<int>(40, 10),
                                             juce::Point<int>(80, 40) })
            {
                const juce::Image rendered = filled(renderedSize.x, renderedSize.y, juce::Colours::red);
                expect(! ScreenshotTestRunner::buildDiffOverlay(baseline, rendered).isValid());
                expectEquals(ScreenshotTestRunner::percentPixelsDiffering(baseline, rendered), -1.0);
            }
        }

        beginTest("equally sized images still produce an overlay of that size");
        {
            const juce::Image baseline = filled(40, 20, juce::Colours::red);
            const juce::Image rendered = filled(40, 20, juce::Colours::blue);

            const juce::Image overlay = ScreenshotTestRunner::buildDiffOverlay(baseline, rendered);
            expect(overlay.isValid());
            expectEquals(overlay.getWidth(), 40);
            expectEquals(overlay.getHeight(), 20);
            expectEquals(ScreenshotTestRunner::percentPixelsDiffering(baseline, rendered), 100.0);
        }

        beginTest("an identical pair differs by 0%");
        {
            const juce::Image baseline = filled(40, 20, juce::Colours::red);
            expectEquals(ScreenshotTestRunner::percentPixelsDiffering(baseline, filled(40, 20, juce::Colours::red)),
                         0.0);
        }
    }

private:
    /** A solid `colour` image in the ARGB format the runner converts every render to. */
    static juce::Image filled(const int width, const int height, const juce::Colour colour)
    {
        juce::Image image(juce::Image::ARGB, width, height, true);
        juce::Graphics g(image);
        g.fillAll(colour);
        return image;
    }
};

static ScreenshotTestRunnerTests screenshotTestRunnerTests;
