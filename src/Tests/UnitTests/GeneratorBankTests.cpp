/*
  ==============================================================================

    GeneratorBankTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/GeneratorRoster.h"
#include "Generate/VoicePool.h"
#include "Modulation/ModulationTargets.h"
#include "PluginProcessor.h"

//==============================================================================

/** Pins the roster's and the voice pool's state transitions: which slot a generator or a note takes, and what leaving one takes with it. */
class GeneratorBankTests : public juce::UnitTest
{
public:
    GeneratorBankTests() : juce::UnitTest("GeneratorBank", "Core") {}

    void runTest() override
    {
        beginTest("a new generator takes the lowest free slot");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            expect(roster.getHeld() == std::vector<int> { 0 }, "a fresh patch holds generator 1 alone");

            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);
            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 2);

            roster.remove(1);

            expect(roster.getHeld() == std::vector<int> { 0, 2 }, "a generator keeps its slot number");
            expect(roster.isHeldAudio(2) && ! roster.isHeldAudio(1));
            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);
        }

        beginTest("the cap refuses a ninth");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            for (int generator = 1; generator < Constants::generatorSlotCount; ++generator)
                expectEquals(roster.add(GeneratorRoster::Type::Overtone), generator);

            expect(! roster.canAdd());
            expectEquals(roster.add(GeneratorRoster::Type::Overtone), -1);
        }

        beginTest("the last generator cannot be removed");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            expect(! roster.canRemove(0));
            roster.remove(0);
            expect(roster.contains(0), "the last generator went");

            expect(! roster.canRemove(3), "a slot not held cannot be removed");

            roster.add(GeneratorRoster::Type::Overtone);
            roster.remove(0);

            expect(roster.getHeld() == std::vector<int> { 1 }, "generator 1 goes like any other once it is not the last");
            expect(! roster.canRemove(1));
        }

        beginTest("removal drops the assignments onto that generator and no other");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();
            auto& router = processor.getModulationRouter();

            roster.add(GeneratorRoster::Type::Overtone);

            const auto own = ModulationTargets::generatorTarget(1, ModTarget::Osc1_OutputVolume);
            const auto ownInsert = ModulationTargets::generatorTarget(1, ModulationTargets::insertParamTarget(2, 1));

            router.assign(ModulationSourceId::Lfo1, own, 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ownInsert, 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ModulationTargets::amountTargetFor(own), 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, 0.5f, false);

            expectEquals(roster.assignmentCount(1), 3);
            expectEquals(roster.assignmentCount(0), 1);

            roster.remove(1);

            expectEquals(router.getAssignmentCount(), 1);
            expect(router.getAssignment(0).target == ModTarget::Osc1_OutputVolume);
            expect(router.findStrip(own) < 0, "the removed generator's card survived it");
        }

        beginTest("a reused slot comes back at defaults");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();
            auto& domainState = processor.getDomainStateRegistry();
            auto* octave = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                               .getParameter(ParameterConfigs::generatorID(1, ParameterConfigs::octaveID));
            const auto mute = domainState.resolve(DomainStateConfigs::generatorEntryID(1, DomainStateConfigs::oscMuteID));
            const auto volume = domainState.resolve(DomainStateConfigs::generatorEntryID(1, DomainStateConfigs::harmonicVolumeID));

            roster.add(GeneratorRoster::Type::Overtone);

            octave->setValueNotifyingHost(1.0f);
            domainState.set(mute, 0, 1.0f);
            domainState.set(volume, 5, 0.0f);

            roster.remove(1);
            roster.add(GeneratorRoster::Type::Overtone);

            expectWithinAbsoluteError(octave->getValue(), octave->getDefaultValue(), 1.0e-6f);
            expectEquals(domainState.get(mute, 0), 0.0f);
            expectEquals(domainState.get(volume, 5), DomainStateConfigs::harmonicVolumeDefault(5));
        }

        beginTest("stealing prefers a releasing voice however new it is");
        {
            PoolFixture fixture(2, 2);

            fixture.pool.noteOn(60, 1.0f);
            fixture.pool.noteOn(61, 1.0f);
            fixture.pool.noteOff(61);
            fixture.pool.noteOn(62, 1.0f);

            expectEquals(fixture.pool.voice(0).midiNote, 60);
            expectEquals(fixture.pool.voice(1).midiNote, 62);
            expectEquals(fixture.pool.getStealCountThisBlock(), 1);
            expectEquals(fixture.lastStarted, 1);
        }

        beginTest("a lowered voice limit spares the slots above it");
        {
            PoolFixture fixture(4, 4);

            for (int note = 0; note < 4; ++note)
                fixture.pool.noteOn(60 + note, 1.0f);

            fixture.setVoiceCount(2);
            fixture.pool.noteOn(70, 1.0f);

            expectEquals(fixture.pool.voice(0).midiNote, 70);
            expectEquals(fixture.pool.voice(2).midiNote, 62);
            expectEquals(fixture.pool.voice(3).midiNote, 63);
            expect(fixture.pool.voice(3).isActive, "a slot above the limit was cut");
        }

        beginTest("mono legato moves the voice rather than restarting it");
        {
            PoolFixture fixture(4, 1);

            fixture.domainState().set(fixture.domainState().resolve(DomainStateConfigs::legatoID), 0, 1.0f);

            fixture.pool.noteOn(60, 1.0f);
            fixture.pool.noteOn(64, 1.0f);

            expectEquals(fixture.starts, 1);
            expectEquals(fixture.moves, 1);
            expectEquals(fixture.pool.voice(0).midiNote, 64);
        }

        beginTest("a voice retires at Idle, not at note-off");
        {
            PoolFixture fixture(2, 2);
            std::array<float, Constants::modulationChunkSamples> gains {};

            fixture.pool.refreshEnvelopeSettings();
            fixture.pool.noteOn(60, 1.0f);
            fixture.pool.stepEnvelope(0, gains.data(), (int) gains.size());
            fixture.pool.noteOff(60);
            fixture.pool.stepEnvelope(0, gains.data(), (int) gains.size());

            expect(fixture.pool.voice(0).isActive, "the note-off retired the voice");
            expect(! fixture.pool.voice(0).isHeld);

            for (int chunk = 0; chunk < 100000 && fixture.pool.voice(0).isActive; ++chunk)
                fixture.pool.stepEnvelope(0, gains.data(), (int) gains.size());

            expect(! fixture.pool.voice(0).isActive, "the release never ended");
            expectEquals(gains.back(), 0.0f);
        }
    }

private:
    /** A pool under a processor's registries, counting what it tells its listener. */
    struct PoolFixture : private VoicePool::Listener
    {
        PoolFixture(const int poolSize, const int voiceCount)
            : pool(processor.getParameterRegistry(), processor.getDomainStateRegistry(), processor.getModulationRouter())
        {
            pool.setListener(this);
            pool.prepare(44100.0, poolSize);
            setVoiceCount(voiceCount);
        }

        DomainStateRegistry& domainState() { return processor.getDomainStateRegistry(); }

        void setVoiceCount(const int count)
        {
            domainState().set(domainState().resolve(DomainStateConfigs::voiceCountID), 0, (float) count);
        }

        void voiceStarted(const int voice, float, int) override
        {
            ++starts;
            lastStarted = voice;
        }

        void voiceMoved(int) override { ++moves; }

        AddictiveAudioProcessor processor;
        VoicePool pool;
        int starts = 0;
        int moves = 0;
        int lastStarted = -1;
    };
};

static GeneratorBankTests generatorBankTests;
