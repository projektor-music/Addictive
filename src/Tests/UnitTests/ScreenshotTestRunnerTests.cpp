/*
  ==============================================================================

    ScreenshotTestRunnerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Tests/ScreenshotTestRunner.h"

//==============================================================================
/**
    Coverage for the harness's own image comparison and key resolution, driven through its statics.

    Both halves are here because a defect in either is invisible from a green run. The size-mismatch
    case: buildDiffOverlay() used to size its loop from the baseline and index straight into both
    bitmaps, and JUCE's pixel accessors do no bounds checking -- so a smaller render was an
    out-of-bounds read. That path is ordinary rather than exotic: percentPixelsDiffering() reports a
    mismatch as a full 100%, the entry fails, and a failing entry under --details is exactly what
    calls for an overlay.

    The resolution cases: --key and --approve used to match on a bare keyName and take the first
    entry that matched, so two entries sharing a name made an --approve silently approve the wrong
    one -- with no symptom, since baselines live in per-component-type folders.

    Resolution is tested against synthetic name lists rather than the real suite, so a case stays
    readable and cannot be invalidated by an entry being added. The real suite gets one case of its
    own: that it currently contains no duplicates at all.
*/
class ScreenshotTestRunnerTests  : public juce::UnitTest
{
public:
    ScreenshotTestRunnerTests() : juce::UnitTest("ScreenshotTestRunner", "Graphics") {}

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

        beginTest("a unique bare key name still resolves");
        {
            const auto resolution = ScreenshotTestRunner::resolveKey(names(), "MainPanel");
            expect(resolution.error.isEmpty(), resolution.error);
            expect(resolution.indices == std::vector<int> { 1 });
        }

        beginTest("a qualified name resolves to exactly its own entry");
        {
            for (const auto& [query, index] : { std::pair<juce::String, int>("PanelComponent::TabPanel", 0),
                                                std::pair<juce::String, int>("TabComponent::TabPanel", 2) })
            {
                const auto resolution = ScreenshotTestRunner::resolveKey(names(), query);
                expect(resolution.error.isEmpty(), resolution.error);
                expect(resolution.indices == std::vector<int> { index }, query);
            }
        }

        beginTest("an ambiguous bare name is an error naming its candidates");
        {
            const auto resolution = ScreenshotTestRunner::resolveKey(names(), "TabPanel");

            // Never a first match: selecting nothing is the whole point of the fix.
            expect(resolution.indices.empty());
            expect(resolution.error.contains("ambiguous"), resolution.error);
            expect(resolution.error.contains("PanelComponent::TabPanel"), resolution.error);
            expect(resolution.error.contains("TabComponent::TabPanel"), resolution.error);
        }

        beginTest("a name matching nothing is an error rather than an empty selection");
        {
            const auto resolution = ScreenshotTestRunner::resolveKey(names(), "NoSuchThing");
            expect(resolution.indices.empty());
            expect(resolution.error.isNotEmpty());

            const auto qualified = ScreenshotTestRunner::resolveKey(names(), "PanelComponent::NoSuchThing");
            expect(qualified.indices.empty());
            expect(qualified.error.isNotEmpty());
        }

        beginTest("duplicate key names fail validation, and both entries are named");
        {
            const auto error = ScreenshotTestRunner::duplicateKeyNameError(names());
            expect(error.isNotEmpty());
            expect(error.contains("PanelComponent::TabPanel"), error);
            expect(error.contains("TabComponent::TabPanel"), error);

            // The two that do not collide must not be dragged into the message.
            expect(! error.contains("MainPanel"), error);
        }

        beginTest("a suite with no duplicates validates clean");
        {
            expect(ScreenshotTestRunner::duplicateKeyNameError({ "PanelComponent::TabPanel",
                                                                 "PanelComponent::MainPanel" }).isEmpty());
        }

        beginTest("the registered suite currently has no duplicate key names");
        {
            // The regression guard the two cases above only describe. Constructing the runner is
            // what registers the entries, so this asserts on the real suite as it stands today.
            const ScreenshotTestRunner runner;
            const auto error = ScreenshotTestRunner::duplicateKeyNameError(runner.registeredKeyNames());
            expect(error.isEmpty(), error);
        }
    }

private:
    /**
        A synthetic registration list: two entries deliberately share the key name `TabPanel`.

        That collision is the realistic one -- a key name usually mirrors the ConfigKeys enumerator
        it is built from, and two component types sharing one config key is normal under
        co-location -- so it is what both the resolution and the validation cases run against.
    */
    static juce::StringArray names()
    {
        return { "PanelComponent::TabPanel", "PanelComponent::MainPanel", "TabComponent::TabPanel" };
    }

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
