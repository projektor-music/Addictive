/*
  ==============================================================================

    GeneratorBankTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/MixConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/GeneratorBank.h"
#include "Generate/GeneratorRoster.h"
#include "Generate/VoicePool.h"
#include "Modulation/ModulationTargets.h"
#include "PluginProcessor.h"

//==============================================================================

/** Pins the roster's and the voice pool's state transitions, and the sum the bank renders over them. */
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

        beginTest("a PM cell from a silent slot nulls against the plain render, across entering and leaving it");
        {
            const auto setPm = [](BankFixture& fixture, const float percent)
            {
                auto& state = fixture.processor.getDomainStateRegistry();
                auto* parameter = fixture.processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                      .getParameter(MixConfigs::modAmountID(3, 0));

                state.set(state.resolve(MixConfigs::cellModeID), 3 * Constants::matrixSlotCount + 0, (float) (int) ModulationMode::PM);
                parameter->setValueNotifyingHost(parameter->convertTo0to1(percent));
            };

            BankFixture plain, walked;

            auto expected = plain.renderNote(4);
            auto actual = walked.renderNote(4);

            for (const float percent : { 100.0f, 0.0f, 100.0f, 0.0f })
            {
                setPm(walked, percent);

                const auto nextExpected = plain.renderBlocks(4);
                const auto nextActual = walked.renderBlocks(4);

                expected.insert(expected.end(), nextExpected.begin(), nextExpected.end());
                actual.insert(actual.end(), nextActual.begin(), nextActual.end());
            }

            float peak = 0.0f, worst = 0.0f;

            for (size_t s = 0; s < expected.size(); ++s)
            {
                peak = juce::jmax(peak, std::abs(expected[s]));
                worst = juce::jmax(worst, std::abs(expected[s] - actual[s]));
            }

            expectGreaterThan(peak, 0.01f);
            expectLessThan(worst / peak, 1.0e-3f);
        }

        beginTest("a PM cycle with a silent slot nulls against the plain render in lock step");
        {
            BankFixture plain, walked;

            for (const auto [source, destination] : { std::pair { 3, 0 }, std::pair { 0, 3 } })
            {
                auto& state = walked.processor.getDomainStateRegistry();
                auto* parameter = walked.processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                      .getParameter(MixConfigs::modAmountID(source, destination));

                state.set(state.resolve(MixConfigs::cellModeID), source * Constants::matrixSlotCount + destination, (float) (int) ModulationMode::PM);
                parameter->setValueNotifyingHost(parameter->convertTo0to1(100.0f));
            }

            const auto expected = plain.renderNote(8);
            const auto actual = walked.renderNote(8);

            float peak = 0.0f, worst = 0.0f;

            for (size_t s = 0; s < expected.size(); ++s)
            {
                peak = juce::jmax(peak, std::abs(expected[s]));
                worst = juce::jmax(worst, std::abs(expected[s] - actual[s]));
            }

            expectGreaterThan(peak, 0.01f);
            expectLessThan(worst / peak, 1.0e-3f);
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

        beginTest("one default voice at C2 peaks at full scale through the whole mixer path");
        {
            BankFixture fixture;
            const float peak = peakOf(fixture.renderNote(20, 36));

            expect(peak <= 1.001f, "peak " + juce::String(peak));
            expect(peak > 0.97f, "peak " + juce::String(peak));
        }

        beginTest("two generators with identical settings render exactly twice one");
        {
            BankFixture one;
            BankFixture two;

            two.roster().add(GeneratorRoster::Type::Overtone);

            const auto single = one.renderNote(64);
            const auto both = two.renderNote(64);

            expect(peakOf(single) > 0.01f, "nothing rendered");

            for (size_t sample = 0; sample < single.size(); ++sample)
                expectWithinAbsoluteError(both[sample], 2.0f * single[sample], 1.0e-5f);
        }

        beginTest("undetuned copies at random phase 0 start in phase, so four render twice one voice");
        {
            BankFixture single;
            BankFixture stacked;
            auto& state = stacked.processor.getDomainStateRegistry();
            const auto unison = state.resolve(MixConfigs::unisonID);

            state.set(unison, 0, 4.0f, MixConfigs::unisonCountLane);
            state.set(unison, 0, 0.0f, MixConfigs::unisonDetuneLane);
            state.set(unison, 0, 100.0f, MixConfigs::unisonBlendLane);
            state.set(unison, 0, 0.0f, MixConfigs::unisonSpreadLane);

            const auto one = single.renderNote(16);
            const auto four = stacked.renderNote(16);

            expect(peakOf(one) > 0.01f, "nothing rendered");

            for (size_t sample = 0; sample < one.size(); ++sample)
                expectWithinAbsoluteError(four[sample], 2.0f * one[sample], 1.0e-4f);
        }

        beginTest("a generator added mid-note starts on the next note");
        {
            BankFixture reference;
            BankFixture added;

            auto first = reference.renderNote(32);
            auto second = added.renderNote(32);

            added.roster().add(GeneratorRoster::Type::Overtone);

            first = reference.renderBlocks(32);
            second = added.renderBlocks(32);

            for (size_t sample = 0; sample < first.size(); ++sample)
                expectEquals(second[sample], first[sample], "the added generator sounded on a running note");

            first = reference.renderNote(32, 72);
            second = added.renderNote(32, 72);

            expect(peakOf(second) > peakOf(first) * 1.2f, "the next note did not start on the added generator");
        }

        beginTest("removing a generator mid-note leaves the other's samples alone");
        {
            BankFixture reference;
            BankFixture removed;

            removed.roster().add(GeneratorRoster::Type::Overtone);

            auto* octave = removed.processor.getParameterRegistry().getAudioProcessorValueTreeState()
                               .getParameter(ParameterConfigs::generatorID(1, ParameterConfigs::octaveID));
            octave->setValueNotifyingHost(octave->convertTo0to1(1.0f));

            reference.renderNote(32);
            removed.renderNote(32);

            removed.roster().remove(1);

            const auto first = reference.renderBlocks(32);
            const auto second = removed.renderBlocks(32);

            for (size_t sample = 0; sample < first.size(); ++sample)
                expectEquals(second[sample], first[sample], "removing a generator changed the other");
        }

        beginTest("with Amp Env off a voice holds through the release and stops when the anchor retires it");
        {
            BankFixture fixture;
            auto& domainState = fixture.processor.getDomainStateRegistry();

            domainState.set(domainState.resolve(DomainStateConfigs::oscAmpEnvID), 0, 0.0f);

            const float heldPeak = peakOf(fixture.renderNote(128));

            fixture.noteOff(60);

            // A quarter of the default 50 ms release, where the anchor would already have faded.
            const float releasingPeak = peakOf(fixture.renderBlocks(1));
            expect(releasingPeak > heldPeak * 0.8f, "the release still shaped the voice");

            fixture.renderBlocks(32);
            expectEquals(peakOf(fixture.renderBlocks(1)), 0.0f, "the anchor's end did not stop the voice");
        }
    }

private:
    static constexpr int blockSize = 512;

    static float peakOf(const std::vector<float>& samples)
    {
        float peak = 0.0f;

        for (const float sample : samples)
            peak = juce::jmax(peak, std::abs(sample));

        return peak;
    }

    /** A prepared bank under a processor's registries and roster. */
    struct BankFixture
    {
        BankFixture()
            : bank(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                   processor.getModulationRouter(), processor.getGeneratorRoster())
        {
            bank.prepareToPlay(44100.0, blockSize);
        }

        GeneratorRoster& roster() { return processor.getGeneratorRoster(); }

        /** `count` blocks with nothing played, as one run of samples. */
        std::vector<float> renderBlocks(const int count)
        {
            juce::MidiBuffer midi;
            return render(midi, count);
        }

        /** `count` blocks opening on a note-on. */
        std::vector<float> renderNote(const int count, const int note = 60)
        {
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, note, 1.0f), 0);

            return render(midi, count);
        }

        void noteOff(const int note) { bank.getPool().noteOff(note); }

        std::vector<float> render(juce::MidiBuffer& first, const int count)
        {
            std::vector<float> samples;
            juce::AudioBuffer<float> block(2 * Constants::outputBusCount, blockSize);
            juce::MidiBuffer none;

            for (int index = 0; index < count; ++index)
            {
                bank.processBlock(block, index == 0 ? first : none);
                samples.insert(samples.end(), block.getReadPointer(0), block.getReadPointer(0) + blockSize);
            }

            return samples;
        }

        AddictiveAudioProcessor processor;
        GeneratorBank bank;
    };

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
