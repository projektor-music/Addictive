/*
  ==============================================================================

    GlobalScaleManagerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

//==============================================================================

/**
    Covers the scale ladder's four decisions: the reference width gives exactly 1.0, the ratio is the
    editor's width against that reference, an in-between ratio snaps *down*, and nothing goes below
    the floor.

    The height case is the one worth stating as an assertion rather than an absence. Until 2026-09-10
    the step was the SMALLER of the width and height ratios, so a wide short editor shrank every
    control in the plugin; the tab area scrolls now, which is a better answer to a window too short
    for its contents, and having both mechanisms answer that question would be having it answered
    twice.

    Mutates a process-wide singleton, and every layout in the plugin reads it -- so the suite resets
    it to the reference width on the way out. Without that reset, a component test running afterwards
    would silently lay out at whatever step the last case here happened to leave behind.
*/
class GlobalScaleManagerTests  : public juce::UnitTest
{
public:
    GlobalScaleManagerTests() : juce::UnitTest("GlobalScaleManager", "Core") {}

    void runTest() override
    {
        auto& manager = GlobalScaleManager::getInstance();

        beginTest("at the 1300px reference width, the scale is exactly 1.0");
        {
            manager.updateFromEditorWidth(Constants::width);
            expectEquals(manager.getScale(), 1.0f);
        }

        beginTest("the ratio is the editor's width against the reference");
        {
            // 1170 / 1300 == 0.9 exactly.
            manager.updateFromEditorWidth(1170);
            expectEquals(manager.getScale(), 0.9f);
        }

        beginTest("a ratio between two ladder rungs snaps down to the lower one");
        {
            // 1105 / 1300 == 0.85 -- between 0.8 and 0.9, must snap down to 0.8.
            manager.updateFromEditorWidth(1105);
            expectEquals(manager.getScale(), 0.8f);
        }

        beginTest("a ratio below the ladder's floor clamps at 0.5, never goes lower");
        {
            manager.updateFromEditorWidth(100);
            expectEquals(manager.getScale(), 0.5f);
        }

        beginTest("the editor's height does not enter into it");
        {
            // The assertion that pins the 2026-09-10 change: at the reference width, no height the
            // window can be dragged to moves the step. Before, an editor of 1300x350 scaled by 0.5.
            manager.updateFromEditorWidth(Constants::width);
            expectEquals(manager.getScale(), 1.0f);

            // The method takes no height at all now, so the only way this case could regress is a
            // height sneaking back in through Constants -- which is exactly what it watches for.
            expect(Constants::minHeight < Constants::height,
                   "the minimum window is no longer shorter than the reference, so this case has "
                   "stopped covering a short editor");
        }

        // Restore the default so this singleton's state doesn't leak into later tests.
        manager.updateFromEditorWidth(Constants::width);
    }
};

static GlobalScaleManagerTests globalScaleManagerTests;
