#include <JuceHeader.h>

#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

//==============================================================================

class GlobalScaleManagerTests  : public juce::UnitTest
{
public:
    GlobalScaleManagerTests() : juce::UnitTest("GlobalScaleManager", "Core") {}

    void runTest() override
    {
        auto& manager = GlobalScaleManager::getInstance();

        beginTest("at the 1300x700 reference size, the scale is exactly 1.0");
        {
            manager.updateFromEditorSize(Constants::width, Constants::height);
            expectEquals(manager.getScale(), 1.0f);
        }

        beginTest("the smaller of the two axis ratios wins");
        {
            // width ratio: 1170 / 1300 == 0.9 exactly. height ratio: 700 / 700 == 1.0.
            manager.updateFromEditorSize(1170, Constants::height);
            expectEquals(manager.getScale(), 0.9f, "width is the binding (smaller) ratio");

            // width ratio: 1300 / 1300 == 1.0. height ratio: 350 / 700 == 0.5.
            manager.updateFromEditorSize(Constants::width, 350);
            expectEquals(manager.getScale(), 0.5f, "height is the binding (smaller) ratio");
        }

        beginTest("a ratio between two ladder rungs snaps down to the lower one");
        {
            // height ratio: 595 / 700 == 0.85 -- between 0.8 and 0.9, must snap down to 0.8.
            manager.updateFromEditorSize(Constants::width, 595);
            expectEquals(manager.getScale(), 0.8f);
        }

        beginTest("a ratio below the ladder's floor clamps at 0.5, never goes lower");
        {
            manager.updateFromEditorSize(100, 100);
            expectEquals(manager.getScale(), 0.5f);
        }

        // Restore the default so this singleton's state doesn't leak into later tests.
        manager.updateFromEditorSize(Constants::width, Constants::height);
    }
};

static GlobalScaleManagerTests globalScaleManagerTests;
