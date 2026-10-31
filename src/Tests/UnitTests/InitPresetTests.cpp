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
#include "Core/Parameters/ParameterScope.h"
#include "Core/Presets/PresetController.h"
#include "Core/Presets/PresetLibrary.h"
#include "Core/Presets/PresetSession.h"
#include "Core/Presets/PresetTarget.h"
#include "Core/Presets/ScopePresetTarget.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "Tests/UnitTests/TestVoiceRig.h"
#include "PluginProcessor.h"

namespace
{
    /** A target owning a plain list of values, so the modified check is tested apart from any processor. */
    class StubTarget final : public PresetTarget
    {
    public:
        std::vector<float> values;
        std::vector<float> defaults;

        [[nodiscard]] juce::String getComponentId() const override { return {}; }
        [[nodiscard]] juce::String getFolderPath() const override { return {}; }
        [[nodiscard]] juce::ValueTree capture() const override { return {}; }
        void apply(const juce::ValueTree&) override {}
        void resetToDefault() override { values = defaults; }
        void readOwnedValues(std::vector<float>& out) const override { out = values; }
        void readDefaultValues(std::vector<float>& out) const override { out = defaults; }
    };
}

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

    The scoped resets are here too, and for the same reason: what only this class knows is that the
    plugin has two halves, so a reset that covers one component has to cover that component's share
    of BOTH of them.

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

        beginTest("Init holds no modulators, and a state from before the order entry holds LFO 1 and the wheel");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getModulatorRoster();

            roster.add(ModulatorRoster::Type::Envelope);
            processor.resetToDefaultState();
            expect(roster.getOrder().empty(), "Init kept a modulator");

            auto legacy = processor.getGlobalPresetTarget().capture();
            auto node = legacy.getChildWithName(DomainStateConfigs::domainStateTreeID);

            for (int index = node.getNumChildren() - 1; index >= 0; --index)
                if (node.getChild(index).getProperty(DomainStateConfigs::entryIdProperty).toString()
                        == DomainStateConfigs::modulatorOrderID)
                    node.removeChild(index, nullptr);

            processor.getGlobalPresetTarget().apply(legacy);

            const auto order = roster.getOrder();

            expect(order.size() == 2 && order[0] == ModulationSourceId::Lfo1 && order[1] == ModulationSourceId::ModWheel,
                   "a legacy state did not seed LFO 1 and the wheel");

            // A current state's own empty list stays empty.
            processor.resetToDefaultState();
            processor.getGlobalPresetTarget().apply(processor.getGlobalPresetTarget().capture());
            expect(roster.getOrder().empty(), "a current state was treated as a legacy one");
        }

        beginTest("a dock preset drops assignments of modulators it does not hold");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getModulatorRoster();
            auto& router = processor.getModulationRouter();

            ScopePresetTarget target(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                     ParameterScope::Modulation, "modulation", "Modulation",
                                     juce::StringArray { DomainStateConfigs::modAssignmentID, DomainStateConfigs::modStripID },
                                     [&roster](const juce::ValueTree& state)
                                     {
                                         roster.seedLegacyOrder(state);
                                         roster.dropOrphans();
                                     });

            roster.add(ModulatorRoster::Type::Lfo);
            const auto preset = target.capture();

            const auto second = roster.add(ModulatorRoster::Type::Lfo);
            router.assign(second, ModTarget::Osc1_Cent, 0.5f, false);
            router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Semitone, 0.5f, false);

            target.apply(preset);

            expect(! roster.contains(second));
            expectEquals(router.findAssignment(second, ModTarget::Osc1_Cent), -1);
            expect(router.findAssignment(ModulationSourceId::AmpEnv, ModTarget::Osc1_Semitone) >= 0);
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

        beginTest("resetting the generator leaves the envelope alone");
        {
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            auto& domainState = processor.getDomainStateRegistry();

            auto* attack = apvts.getParameter(ParameterConfigs::ampEnvAttackID);
            auto* volume = apvts.getParameter(ParameterConfigs::oscVolumeID);
            const auto mute = domainState.resolve(DomainStateConfigs::oscMuteID);

            expect(attack != nullptr && volume != nullptr && mute.isValid());

            if (attack == nullptr || volume == nullptr)
                return;

            attack->setValueNotifyingHost(0.37f);
            volume->setValueNotifyingHost(0.37f);
            domainState.set(mute, 0, 1.0f);

            // Read back rather than compared against 0.37 below: a stepped parameter snaps the
            // normalised value it is handed, so the number that landed is the only one to hold to.
            const float movedAttack = attack->getValue();

            processor.resetScopeToDefaultState(ParameterScope::Oscillator1);

            expectWithinAbsoluteError(volume->getValue(), volume->getDefaultValue(), 1.0e-6f,
                                      "the generator's volume did not go back");
            expectEquals(domainState.get(mute, 0), 0.0f,
                         "the generator's domain-state half did not go back");
            expectWithinAbsoluteError(attack->getValue(), movedAttack, 1.0e-6f,
                                      "the envelope was not the generator's to reset");
        }

        beginTest("resetting the modulation dock leaves the generator alone");
        {
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            auto& domainState = processor.getDomainStateRegistry();

            auto* attack = apvts.getParameter(ParameterConfigs::ampEnvAttackID);
            auto* volume = apvts.getParameter(ParameterConfigs::oscVolumeID);
            const auto mute = domainState.resolve(DomainStateConfigs::oscMuteID);

            expect(attack != nullptr && volume != nullptr && mute.isValid());

            if (attack == nullptr || volume == nullptr)
                return;

            attack->setValueNotifyingHost(0.37f);
            volume->setValueNotifyingHost(0.37f);
            domainState.set(mute, 0, 1.0f);

            // Read back for the same reason the case above does.
            const float movedVolume = volume->getValue();

            processor.resetScopeToDefaultState(ParameterScope::Modulation);

            expectWithinAbsoluteError(attack->getValue(), attack->getDefaultValue(), 1.0e-6f,
                                      "the envelope did not go back");
            expectWithinAbsoluteError(volume->getValue(), movedVolume, 1.0e-6f,
                                      "the generator was not the dock's to reset");
            expectEquals(domainState.get(mute, 0), 1.0f,
                         "the generator's domain state was not the dock's to reset");
        }

        beginTest("resetting both scopes equals resetting the plugin");
        {
            // The strongest of the exhaustiveness checks, because it spans the split this class
            // owns: a value belonging to neither scope survives here and nowhere else.
            AddictiveAudioProcessor byScope;
            AddictiveAudioProcessor byWhole;

            for (auto* processor : { &byScope, &byWhole })
                moveEverythingOffDefault(*processor);

            for (const auto scope : allScopes)
                byScope.resetScopeToDefaultState(scope);

            byWhole.resetToDefaultState();

            for (int index = 0; index < byScope.getParameters().size(); ++index)
                expectWithinAbsoluteError(byScope.getParameters()[index]->getValue(),
                                          byWhole.getParameters()[index]->getValue(), 1.0e-6f,
                                          byScope.getParameters()[index]->getName(64)
                                              + " was left outside every scope");

            auto& scopedState = byScope.getDomainStateRegistry();
            auto& wholeState = byWhole.getDomainStateRegistry();

            for (const auto& declaration : DomainStateConfigs::createEntryDeclarations())
            {
                const auto scoped = scopedState.resolve(declaration.id);
                const auto whole = wholeState.resolve(declaration.id);

                expectEquals(scopedState.getActiveCount(scoped), wholeState.getActiveCount(whole),
                             declaration.id + " kept a different active count");

                for (int element = 0; element < scopedState.getElementCount(scoped); ++element)
                    for (int lane = 0; lane < scopedState.getStride(scoped); ++lane)
                        expectEquals(scopedState.get(scoped, element, lane),
                                     wholeState.get(whole, element, lane),
                                     declaration.id + " element " + juce::String(element)
                                         + " was left outside every scope");
            }
        }

        beginTest("a scoped reset survives a render");
        {
            // The engine reads both tiers once per block through its own dirty check, so a scoped
            // reset must arrive by that path rather than by one this class would have to add.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            TestVoiceRig engine(processor.getParameterRegistry(), domainState,
                            processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            juce::AudioBuffer<float> block;
            renderNote(engine, block);
            expect(block.getMagnitude(0, blockSize) > 0.0f, "the note should be sounding");

            // Mute is exact rather than smoothed -- the engine returns 0.0 outright -- so this makes
            // the difference between "the reset arrived" and "it did not" unambiguous.
            domainState.set(domainState.resolve(DomainStateConfigs::oscMuteID), 0, 1.0f);
            render(engine, block, {});
            expectEquals(block.getMagnitude(0, blockSize), 0.0f, "muting should have silenced it");

            processor.resetScopeToDefaultState(ParameterScope::Oscillator1);
            render(engine, block, {});

            expect(block.getMagnitude(0, blockSize) > 0.0f,
                   "the still-held note did not come back, so the reset never reached the engine");
        }

        beginTest("a modified Init survives a reopen");
        {
            StubTarget target;
            target.values = target.defaults = { 0.0f, 0.5f };

            PresetSession session;
            PresetController controller = makeController(target, session);
            expect(! controller.isModified(), "a fresh Init reads as modified");

            target.values[1] = 0.9f;
            expect(controller.isModified(), "the edit was not noticed");

            juce::ValueTree state("STATE");
            session.writeInto(state);

            PresetSession reopened;
            reopened.readFrom(state);
            PresetController reopenedController = makeController(target, reopened);

            expect(reopenedController.isModified(), "closing and reopening forgot the edit");
        }

        beginTest("a state without snapshots compares Init to the defaults");
        {
            StubTarget target;
            target.values = target.defaults = { 0.0f, 0.5f };

            // An entry stored by set() carries no snapshot, which is what a state saved before
            // snapshots were persisted looks like.
            PresetSession saved;
            saved.set(sessionKey, PresetSession::Entry {});

            juce::ValueTree state("STATE");
            saved.writeInto(state);

            PresetSession edited;
            edited.readFrom(state);
            target.values[1] = 0.9f;
            expect(makeController(target, edited).isModified(), "an edited Init read as clean");

            PresetSession untouched;
            untouched.readFrom(state);
            target.values = target.defaults;
            expect(! makeController(target, untouched).isModified(), "a default Init read as modified");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    static inline const juce::String sessionKey { "stub" };

    /** A controller over `target`, whose library root is never created because the modified check reads no file. */
    static PresetController makeController(PresetTarget& target, PresetSession& session)
    {
        return { target, PresetLibrary(juce::File::getSpecialLocation(juce::File::tempDirectory), "Stub"), session,
                 sessionKey };
    }

    // Every scope, listed because nothing in the enum enumerates itself. An enumerator added
    // without a line here makes the exhaustiveness case above test a partition it no longer covers.
    static constexpr ParameterScope allScopes[] { ParameterScope::Global,
                                                  ParameterScope::Oscillator1, ParameterScope::Oscillator2,
                                                  ParameterScope::Oscillator3, ParameterScope::Oscillator4,
                                                  ParameterScope::Oscillator5, ParameterScope::Oscillator6,
                                                  ParameterScope::Oscillator7, ParameterScope::Oscillator8,
                                                  ParameterScope::Modulation,
                                                  ParameterScope::Effects,
                                                  ParameterScope::Mix };

    /** Renders one block into `block`, sizing and clearing it first. `midi` is that block's input. */
    static void render(TestVoiceRig& engine, juce::AudioBuffer<float>& block, juce::MidiBuffer midi)
    {
        block.setSize(1, blockSize, false, false, true);
        block.clear();
        engine.render(block, midi);
    }

    /** Renders one block with a note-on at its first sample, so the output is not silence. */
    static void renderNote(TestVoiceRig& engine, juce::AudioBuffer<float>& block)
    {
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);

        render(engine, block, midi);
    }

    /**
        Moves every parameter and every domain-state element away from wherever it currently sits.

        Both tiers, because the case this serves asserts that the two scopes together cover the whole
        plugin -- and a half left at its default would look reset whether or not anything reset it.
    */
    static void moveEverythingOffDefault(AddictiveAudioProcessor& processor)
    {
        for (auto* parameter : processor.getParameters())
            parameter->setValueNotifyingHost(parameter->getDefaultValue() > 0.5f ? 0.0f : 1.0f);

        auto& domainState = processor.getDomainStateRegistry();

        for (const auto& declaration : DomainStateConfigs::createEntryDeclarations())
        {
            const auto handle = domainState.resolve(declaration.id);
            const auto range = domainState.getRange(handle);

            for (int element = 0; element < domainState.getElementCount(handle); ++element)
                for (int lane = 0; lane < domainState.getStride(handle); ++lane)
                {
                    const float current = domainState.get(handle, element, lane);
                    domainState.set(handle, element,
                                    juce::approximatelyEqual(current, range.getEnd()) ? range.getStart()
                                                                                      : range.getEnd(),
                                    lane);
                }

            domainState.setActiveCount(handle, domainState.getElementCount(handle));
        }
    }
};

static InitPresetTests initPresetTests;
