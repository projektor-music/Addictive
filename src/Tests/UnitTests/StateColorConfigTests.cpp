/*
  ==============================================================================

    StateColorConfigTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

/**
    Covers StateColorConfig's fallback rule: base is mandatory, and any unset state resolves to it.

    The three cases together pin down that there is no fallback *chain* -- an unset Hover resolves to
    base rather than to Select, and setting one state leaves the others still resolving to base.

    Pure value-object tests: nothing here touches a singleton or a file, so they are order-independent.
*/
class StateColorConfigTests : public juce::UnitTest
{
public:
    StateColorConfigTests() : juce::UnitTest("StateColorConfig", "Graphics") {}

    void runTest() override
    {
        beginTest("unset states fall back to base");
        {
            const StateColorConfig config(ColorManager::White);
            expect(config.getBase() == ColorManager::White);
            expect(config.getHover() == ColorManager::White, "Hover should fall back to base when not set");
            expect(config.getSelect() == ColorManager::White, "Select should fall back to base when not set");
        }

        beginTest("a set state overrides base, and does not affect other unset states");
        {
            const StateColorConfig config(ColorManager::White, { { StateColorConfig::State::Hover, ColorManager::Black } });
            expect(config.getBase() == ColorManager::White);
            expect(config.getHover() == ColorManager::Black, "Hover should use its own explicit colour");
            expect(config.getSelect() == ColorManager::White, "Select should still fall back to base — no fallback chain to Hover");
        }

        beginTest("both states can be set independently of base and of each other");
        {
            const StateColorConfig config(ColorManager::White,
                                           { { StateColorConfig::State::Hover, ColorManager::Black },
                                             { StateColorConfig::State::Select, ColorManager::Color_1 } });
            expect(config.getBase() == ColorManager::White);
            expect(config.getHover() == ColorManager::Black);
            expect(config.getSelect() == ColorManager::Color_1);
        }
    }
};

static StateColorConfigTests stateColorConfigTests;
