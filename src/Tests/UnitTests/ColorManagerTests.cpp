/*
  ==============================================================================

    ColorManagerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

//==============================================================================

/**
    Covers ColorManager's set/get round trip for one palette role.

    It mutates a process-wide singleton, so it restores the original colour on the way out and
    asserts that the restore took -- otherwise a later test, or real usage in the same process,
    would inherit the probe colour.

    Not covered: skin loading, the JSON parse, or the name map's omissions. Only the map itself.
*/
class ColorManagerTests : public juce::UnitTest
{
public:
    ColorManagerTests() : juce::UnitTest("ColorManager", "Core") {}

    void runTest() override
    {
        beginTest("set/get round-trips a colour for a given key");

        auto& manager = ColorManager::getInstance();
        const auto original = manager.get(ColorManager::Color_1);

        const auto probe = juce::Colour(0x11, 0x22, 0x33);
        manager.set(ColorManager::Color_1, probe);
        expect(manager.get(ColorManager::Color_1) == probe, "Color_1 did not reflect the value just set");

        manager.set(ColorManager::Color_1, original);
        expect(manager.get(ColorManager::Color_1) == original, "Color_1 did not restore to its original value");
    }
};

static ColorManagerTests colorManagerTests;
