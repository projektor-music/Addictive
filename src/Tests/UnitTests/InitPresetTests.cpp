/*
  ==============================================================================

    InitPresetTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "PluginProcessor.h"

//==============================================================================
/**
    The init preset: one call that returns the whole plugin to its declared defaults.

    Both halves of the plugin's state have to go back, and they are stored in two entirely separate
    places -- the APVTS parameters and the domain-state registry -- so a reset that only walks one of
    them looks correct in the UI and leaves the other silently stale. Every case below writes into
    both before resetting.

    `DomainStateRegistry::resetAllToDefault()` is covered by its own suite; what is new here is the
    processor-level call that drives both halves in the order `setStateInformation` already uses, and
    the watcher path the UI depends on to redraw afterwards.

    Not covered: the menu row that invokes it. Opening a menu needs a parented anchor, which the
    headless harness cannot provide -- `showFor()` refuses outright.
*/
class InitPresetTests : public juce::UnitTest
{
public:
    InitPresetTests() : juce::UnitTest("InitPreset", "Core") {}

    void runTest() override
    {
        beginTest("every parameter returns to its declared default");
        {
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            // Moved off default by a fixed fraction rather than to an absolute value, so this holds
            // for a parameter of any range or kind -- and 0.37 is chosen simply because no
            // parameter's own default is likely to land on it.
            for (auto* parameter : apvts.processor.getParameters())
                parameter->setValueNotifyingHost(0.37f);

            int moved = 0;

            for (auto* parameter : apvts.processor.getParameters())
                if (parameter->getValue() != parameter->getDefaultValue())
                    ++moved;

            expect(moved > 0, "nothing was moved off its default, so the reset below proves nothing");

            processor.resetToDefaultState();

            for (auto* parameter : apvts.processor.getParameters())
                expectWithinAbsoluteError(parameter->getValue(), parameter->getDefaultValue(), 1.0e-6f,
                                          "parameter \"" + parameter->getName(64)
                                              + "\" did not return to its default");
        }

        beginTest("every domain-state entry returns to its declared default");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            const auto mute = domainState.resolve(DomainStateConfigs::oscMuteID);
            const auto polarity = domainState.resolve(DomainStateConfigs::oscPolarityID);
            const auto volumes = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
            const auto scaleKey = domainState.resolve(DomainStateConfigs::oscScaleKeyID);
            const auto scaleType = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
            const auto scaleMode = domainState.resolve(DomainStateConfigs::oscScaleModeID);
            const auto scaleCoarse = domainState.resolve(DomainStateConfigs::oscScaleCoarseID);

            expect(mute.isValid() && polarity.isValid() && volumes.isValid());
            expect(scaleKey.isValid() && scaleType.isValid() && scaleMode.isValid() && scaleCoarse.isValid());

            // Read off a registry nothing has touched yet, since the registry vends no accessor for
            // an entry's default. The array's is a formula rather than a constant, so restating it
            // here would be a second copy of DomainStateConfigs that could drift from it.
            const float harmonicDefault = domainState.get(volumes, 7);

            // A scalar entry, its neighbour, and one element deep inside a 512-element array -- the
            // last because an array entry is where a reset walking only the first element would look
            // correct and be wrong.
            domainState.set(mute, 0, 1.0f);
            domainState.set(polarity, 0, 1.0f);
            domainState.set(volumes, 7, 0.123f);

            // The scale entries are the first in the layout whose default is not zero across the
            // board, so each is moved AWAY from its own default rather than to a shared one -- the
            // coarse toggle in particular, which defaults on and would look reset if left at 1.
            domainState.set(scaleKey, 0, 7.0f);
            domainState.set(scaleType, 0, (float) MusicalScale::Blues);
            domainState.set(scaleMode, 0, 3.0f);
            domainState.set(scaleCoarse, 0, 0.0f);

            expect(std::abs(harmonicDefault - 0.123f) > 1.0e-3f,
                   "the harmonic was set to its own default, so its reset proves nothing");

            processor.resetToDefaultState();

            expectEquals(domainState.get(mute, 0), 0.0f, "mute did not reset");
            expectEquals(domainState.get(polarity, 0), 0.0f, "polarity did not reset");
            expectWithinAbsoluteError(domainState.get(volumes, 7), harmonicDefault, 1.0e-6f,
                                      "a harmonic deep in the array did not reset");

            expectEquals(domainState.get(scaleKey, 0), 0.0f, "the scale key did not reset");
            expectEquals(domainState.get(scaleType, 0), (float) MusicalScale::Off,
                         "the scale did not reset to Off");
            expectEquals(domainState.get(scaleMode, 0), 0.0f, "the scale mode did not reset");
            expectEquals(domainState.get(scaleCoarse, 0), 1.0f,
                         "the coarse-pitch toggle did not reset to on");
        }

        beginTest("the reset reaches both halves from one call");
        {
            // The property that makes it an INIT PRESET rather than two resets a caller has to
            // remember to pair. A reset that walks one half leaves a plugin whose UI reads default
            // and whose sound does not, with nothing to report the mismatch.
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            auto& domainState = processor.getDomainStateRegistry();

            auto* volume = apvts.getParameter(ParameterConfigs::oscVolumeID);
            const auto mute = domainState.resolve(DomainStateConfigs::oscMuteID);

            expect(volume != nullptr && mute.isValid());

            if (volume == nullptr)
                return;

            volume->setValueNotifyingHost(0.37f);
            domainState.set(mute, 0, 1.0f);

            processor.resetToDefaultState();

            expectWithinAbsoluteError(volume->getValue(), volume->getDefaultValue(), 1.0e-6f);
            expectEquals(domainState.get(mute, 0), 0.0f);
        }

        beginTest("the reset bumps versions, so a watcher fires");
        {
            // What the UI depends on to redraw. Domain state is polled rather than pushed, so a
            // reset that wrote the values without touching their versions would leave every bound
            // control showing the old state until something else moved.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            DomainStateWatcher watcher { domainState };

            const auto mute = domainState.resolve(DomainStateConfigs::oscMuteID);
            domainState.set(mute, 0, 1.0f);

            int owner = 0;
            int notifications = 0;
            watcher.watch(&owner, mute, 1, [&notifications] { ++notifications; });

            // A watch never fires on registration -- it starts from the current version -- so this
            // first poll settles it rather than counting.
            watcher.timerCallback();
            notifications = 0;

            processor.resetToDefaultState();
            watcher.timerCallback();

            expectEquals(notifications, 1, "the reset did not reach the watcher");

            watcher.unwatchAll(&owner);
        }
    }
};

static InitPresetTests initPresetTests;
