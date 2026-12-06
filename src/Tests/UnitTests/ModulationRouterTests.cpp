/*
  ==============================================================================

    ModulationRouterTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Modulation/Ahdsr/EnvelopeSource.h"
#include "Modulation/Lfo/LfoOscillator.h"
#include "Modulation/ModWheel/ModWheelSource.h"
#include "Modulation/Matrix/ModMatrixTargetMenu.h"
#include "Modulation/Matrix/ModTargetPath.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationUiState.h"
#include "PluginProcessor.h"
#include "Tests/AllocationCounter.h"
#include "Tests/FixedModulationSource.h"

//==============================================================================

namespace
{
    constexpr double sampleRate = 48000.0;

    /**
        A source that remembers the context it was last advanced with, and nothing else.

        Separate from FixedModulationSource because that one deliberately ignores its context: every
        case using it is about the accumulation, and a shared field recording the transport would be
        dead weight in all of them.
    */
    class ContextRecordingSource  : public ModulationSource
    {
    public:
        void prepare(double) override {}
        void reset() override {}
        void noteOn(int) override {}
        void noteOnContinuing(int, int) override {}
        void noteOff(int) override {}

        void advance(int, const ModulationContext& context) override { lastContext = context; }

        [[nodiscard]] float valueFor(int) const noexcept override { return 0.0f; }
        [[nodiscard]] bool isPerVoice() const noexcept override { return false; }

        ModulationContext lastContext;
    };
}

//==============================================================================

/**
    Covers the arithmetic that decides what a modulated value actually is.

    Every case is about a number with a right answer that does not depend on how the router is
    written: an unmodulated target reads its base, a unipolar assignment at full depth reaches the top
    of the range, two assignments sum before they clamp rather than after, a discrete target lands on
    a step. Those are the contract, not the implementation.

    **The chunk-size case is the one this file exists for.** The whole reason modulation advances on a
    fixed grid rather than per host block is that a preset has to render identically at any buffer
    size -- without that, a null-test baseline is only true for the block size it was recorded at. A
    case that drives the same total sample count as 1, 32 and 512-sample chunks is the only thing that
    holds that property in place.

    The sources are fakes with no behaviour, deliberately. A real modulator would make each assertion
    depend on that modulator's shape as well as on the accumulation, so an envelope curve change would
    break a case about clamping.

    Deliberately not covered: what any target MEANS -- which parameter a number resolves to belongs to
    ModulationTargets' own suite -- and whether a consumer reads at the right moment, which is the
    consumer's.
*/
class ModulationRouterTests : public juce::UnitTest
{
public:
    ModulationRouterTests() : juce::UnitTest("ModulationRouter", "Modulation") {}

    void runTest() override
    {
        beginTest("the mod wheel source follows its curve");
        {
            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();
            auto& domainState = processor.getDomainStateRegistry();

            registry.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::modWheelID)->setValueNotifyingHost(0.5f);

            ModWheelSource source(registry, domainState, 0);
            source.prepare(44100.0);
            source.advance(32, {});
            expectWithinAbsoluteError(source.valueFor(0), 0.5f, 1.0e-6f);

            // Both ends raised to 1, which makes the curve flat at 1.
            const auto curveEntry = domainState.resolve(DomainStateConfigs::modWheelCurveID(0));
            DrawableCurve flat;
            flat.readFrom(domainState, curveEntry);
            flat.movePoint(0, 0.0f, 1.0f);
            flat.movePoint(flat.getPointCount() - 1, 1.0f, 1.0f);
            flat.writeTo(domainState, curveEntry);

            source.advance(32, {});
            expectWithinAbsoluteError(source.valueFor(0), 1.0f, 1.0e-6f);
            expect(! source.isPerVoice());
        }

        beginTest("an added envelope runs per voice and falls to its sustain percentage");
        {
            RealSourceFixture fixture;
            auto& apvts = fixture.processor.getParameterRegistry().getAudioProcessorValueTreeState();

            const auto setPlain = [&apvts](const juce::String& id, const float value)
            {
                auto* parameter = apvts.getParameter(id);
                parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
            };

            setPlain(ParameterConfigs::envAttackID(0), 1.0f);
            setPlain(ParameterConfigs::envDecayID(0), 1.0f);
            setPlain(ParameterConfigs::envSustainID(0), 50.0f);
            setPlain(ParameterConfigs::envReleaseID(0), 1.0f);

            EnvelopeSource source(fixture.router, 0);
            source.prepare(sampleRate);

            source.noteOn(0);
            source.advance(10, {});

            const float rising = source.valueFor(0);
            expect(rising > 0.0f && rising < 1.0f, "the attack did not rise");
            expectEquals(source.valueFor(1), 0.0f);

            source.advance(200, {});
            expectWithinAbsoluteError(source.valueFor(0), 0.5f, 1.0e-4f);

            source.noteOn(1);
            source.advance(10, {});
            expect(source.valueFor(1) < 1.0f && source.valueFor(1) != source.valueFor(0), "two voices share a level");

            source.noteOnContinuing(2, 1);
            expectEquals(source.valueFor(2), source.valueFor(1));

            source.noteOff(0);
            source.advance(100, {});
            expectEquals(source.valueFor(0), 0.0f);
            expect(source.valueFor(1) > 0.0f, "releasing one voice released another");
            expectEquals(source.valueFor(2), source.valueFor(1));
        }

        beginTest("an LFO past the first reads its own rate and runs at it");
        {
            RealSourceFixture fixture;
            auto& apvts = fixture.processor.getParameterRegistry().getAudioProcessorValueTreeState();

            auto* parameter = apvts.getParameter(ParameterConfigs::lfoRateID(2));
            parameter->setValueNotifyingHost(parameter->convertTo0to1(7.0f));

            const auto read = fixture.router.readFor(ModulationTargets::lfoTarget(2, ModulationTargets::lfoRateOffset));
            expectWithinAbsoluteError(read.valueFor(0), 7.0f, 0.01f);

            LfoOscillator third(fixture.router, fixture.processor.getDomainStateRegistry(), 2);
            third.prepare(sampleRate);

            third.advance(Constants::modulationChunkSamples, {});
            fixture.lfo.advance(Constants::modulationChunkSamples, {});

            expect(third.getPhase(0) > fixture.lfo.getPhase(0), "two LFOs at different rates reached one phase");
        }

        beginTest("the roster adds at the lowest free number, reset, up to the cap");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getModulatorRoster();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            expect(roster.add(ModulatorRoster::Type::Lfo) == ModulationSourceId::Lfo1);
            expect(roster.add(ModulatorRoster::Type::Lfo) == ModulationSourceId::Lfo2);

            auto* rate = apvts.getParameter(ParameterConfigs::lfoRateID(0));
            rate->setValueNotifyingHost(0.9f);

            roster.remove(ModulationSourceId::Lfo1);
            expect(roster.add(ModulatorRoster::Type::Lfo) == ModulationSourceId::Lfo1);
            expectWithinAbsoluteError(rate->getValue(), rate->getDefaultValue(), 1.0e-6f);

            const auto order = roster.getOrder();
            expect(order.size() == 2 && order.front() == ModulationSourceId::Lfo2, "order is not creation order");

            while (roster.canAdd(ModulatorRoster::Type::Lfo))
                roster.add(ModulatorRoster::Type::Lfo);

            expectEquals(roster.countOf(ModulatorRoster::Type::Lfo), Constants::modulatorInstanceCap);
            expect(roster.add(ModulatorRoster::Type::Lfo) == ModulationSourceId::None);

            for (int wheel = 0; wheel < Constants::modWheelInstanceCap; ++wheel)
                expect(roster.add(ModulatorRoster::Type::ModWheel) == ModulationTargets::modWheelSource(wheel),
                       "wheel " + juce::String(wheel + 1) + " took the wrong source");

            expect(roster.add(ModulatorRoster::Type::ModWheel) == ModulationSourceId::None);
        }

        beginTest("removing a modulator takes its assignments and those onto its values");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getModulatorRoster();
            auto& router = processor.getModulationRouter();

            roster.add(ModulatorRoster::Type::Lfo);
            const auto source = roster.add(ModulatorRoster::Type::Envelope);
            const auto own = ModulationTargets::envelopeTarget(0, ModulationTargets::envDecayOffset);

            router.assign(source, ModTarget::Osc1_Cent, 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, own, 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_Semitone, 0.5f, false);

            expectEquals(roster.assignmentCount(source), 2);

            roster.remove(source);

            expect(! roster.contains(source));
            expectEquals(router.getAssignmentCount(), 1);
            expect(router.findAssignment(ModulationSourceId::Lfo1, ModTarget::Osc1_Semitone) >= 0);
            expectEquals(router.findStrip(own), -1);

            roster.remove(ModulationSourceId::AmpEnv);
            expect(roster.contains(ModulationSourceId::AmpEnv));
        }

        beginTest("only a listed or assigned source advances");
        {
            Fixture fixture;

            fixture.block();
            expectEquals(fixture.perVoice.advanceCalls, 0, "an unlisted, unassigned source advanced");

            fixture.processor.getModulatorRoster().add(ModulatorRoster::Type::Lfo);

            fixture.block();
            expectEquals(fixture.perVoice.advanceCalls, 1, "a listed source did not advance");
        }

        beginTest("the amp envelope drives an assignment");
        {
            // The reported bug: the amp envelope's chip could be assigned, but nothing it drove moved,
            // because the source was never registered with the router.
            AddictiveAudioProcessor processor;
            processor.prepareToPlay(44100.0, 512);

            auto& router = processor.getModulationRouter();
            router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 0.5f, false);

            juce::AudioBuffer<float> buffer(2, 512);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), 0);

            buffer.clear();
            processor.processBlock(buffer, midi);

            for (int block = 0; block < 2; ++block)
            {
                juce::MidiBuffer empty;
                buffer.clear();
                processor.processBlock(buffer, empty);
            }

            expect(router.publishedValue(ModTarget::Osc1_Cent) > 0.0f);
        }

        beginTest("an unmodulated target reads exactly its base, for every bound target");
        {
            Fixture fixture;

            fixture.block();

            for (const auto target : fixture.router.getBoundTargets())
            {
                const auto read = fixture.router.readFor(target);

                // Compared against the router's own published value rather than against a restated
                // expectation, because what "the base" is differs per target and restating forty-six
                // of them would be a copy of the binding table.
                expectEquals(read.valueFor(0), fixture.router.publishedValue(target),
                             "target " + juce::String((int) target) + " did not read its base");
            }
        }

        beginTest("every generator's targets resolve to its own values, and generatorOf inverts them");
        {
            Fixture fixture;

            const auto target = ModulationTargets::generatorTarget(3, ModTarget::Osc1_OutputVolume);

            expectEquals(fixture.router.targetName(target), juce::String("Osc 4 Output Volume"));
            expectEquals(fixture.router.targetName(ModTarget::Osc1_OutputVolume), juce::String("Output Volume"));

            for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
            {
                for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
                {
                    const auto first = ModulationTargets::insertParamTarget(block, ParameterConfigs::insertParamCount - 1);
                    const auto own = ModulationTargets::generatorTarget(generator, first);

                    expectEquals(ModulationTargets::generatorOf(own), generator);
                    expect(ModulationTargets::firstGeneratorTargetOf(own) == first);
                    expect(fixture.router.readFor(own).base != nullptr, "an insert target is unbound");
                }
            }

            expectEquals(ModulationTargets::generatorOf(ModTarget::None), -1);
            expectEquals(ModulationTargets::generatorOf(ModTarget::AmpEnv_Attack), -1);
            expectEquals(ModulationTargets::generatorOf(ModulationTargets::effectParamTarget(0, 0)), -1);
        }

        beginTest("a unipolar assignment adds its depth of the range, and nothing at zero");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);

            fixture.shared.setValue(0.0f);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-4f,
                                      "a source at zero moved an unipolar assignment");

            fixture.shared.setValue(1.0f);
            fixture.block();

            const float expected = range.convertFrom0to1(
                                       juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + 0.5f));

            expectWithinAbsoluteError(fixture.read(target), expected, 1.0e-3f,
                                      "a source at one did not add half the range");
        }

        beginTest("a bipolar assignment reads its base at a source of one half");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, true);

            fixture.shared.setValue(0.5f);
            fixture.block();

            // The whole point of bipolar: the middle of the source's travel is the value the user
            // dialled in, so the modulation swings around it rather than away from it.
            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-4f,
                                      "a bipolar source at its middle moved the value");
        }

        beginTest("a bipolar assignment at full depth covers the whole range, and half at half depth");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);
            const float baseNorm = range.convertTo0to1(base);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, true);

            // States the property rather than discriminating on it: a base sitting mid-range reaches
            // both ends under the old span too, by clamping. The half-depth case below is what fails
            // against the old shaping, and these two are read together.
            fixture.shared.setValue(0.0f);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target),
                                      range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, baseNorm - 0.5f)),
                                      1.0e-3f, "full depth did not reach half a range below the base");

            fixture.shared.setValue(1.0f);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target),
                                      range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, baseNorm + 0.5f)),
                                      1.0e-3f, "full depth did not reach half a range above the base");
        }

        beginTest("a bipolar assignment at half depth covers exactly half the range");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);
            const float baseNorm = range.convertTo0to1(base);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, true);

            fixture.shared.setValue(1.0f);
            fixture.block();

            // The discriminator: the old shaping spanned 2, so this same assignment reached a full
            // half-range and covered everything full depth does.
            expectWithinAbsoluteError(fixture.read(target),
                                      range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, baseNorm + 0.25f)),
                                      1.0e-3f, "half depth did not cover half of what full depth does");
        }

        beginTest("two assignments on one target sum, and clamp once rather than twice");
        {
            Fixture fixture;

            const auto target = ModTarget::AmpEnv_Sustain;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            // Opposite signs at equal depth: if either were clamped before they were summed, the
            // negative one would have been flattened at zero and the result would land above base.
            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, target, -1.0f, false);

            fixture.shared.setValue(1.0f);

            for (int voice = 0; voice < Constants::maxVoices; ++voice)
                fixture.perVoice.setValueFor(voice, 1.0f);

            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-3f,
                                      "two opposite assignments did not cancel");

            // And the clamp itself: two positive full-depth assignments cannot leave the range.
            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::Lfo1, target));
            fixture.router.assign(ModulationSourceId::Lfo1, target, 1.0f, false);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), range.end, 1.0e-3f,
                                      "a sum above one did not clamp to the top of the range");
        }

        beginTest("a discrete target lands on a step and never between two");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputMute;

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, false);

            // Swept across the whole source range, since the failure this guards against is a value
            // that is legal at the ends and fractional in the middle.
            for (int step = 0; step <= 20; ++step)
            {
                fixture.shared.setValue((float) step / 20.0f);
                fixture.block();

                const float value = fixture.read(target);

                expect(value == 0.0f || value == 1.0f,
                       "a boolean target read " + juce::String(value) + ", which is neither state");
            }

            // The boundary sits at exactly one half, which is what makes a boolean a two-step enum
            // rather than a special case.
            fixture.shared.setValue(0.49f);
            fixture.block();
            expectEquals(fixture.read(target), 0.0f);

            fixture.shared.setValue(0.51f);
            fixture.block();
            expectEquals(fixture.read(target), 1.0f);
        }

        beginTest("assigning the same pair twice adjusts rather than adding a second entry");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;

            const int first = fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.25f, false);
            const int second = fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.75f, true);

            expectEquals(second, first, "a repeat assignment took a new slot");
            expectEquals(fixture.router.getAssignmentCount(), 1);

            // The adjust reached the stored row rather than being dropped: bipolar at depth 0.75 with
            // a source at zero pulls the value DOWN, which an unadjusted unipolar one cannot do.
            fixture.shared.setValue(0.0f);
            fixture.block();

            expect(fixture.read(target) < fixture.baseOf(target),
                   "the second assign() did not reach the stored assignment");
        }

        beginTest("assign() refuses once every slot is taken");
        {
            Fixture fixture;

            const auto& targets = fixture.router.getBoundTargets();
            const auto pairAt = [&targets](const int index)
            {
                return std::pair { index % 2 == 0 ? ModulationSourceId::AmpEnv : ModulationSourceId::Lfo1,
                                   targets[(size_t) index / 2] };
            };

            // Distinct pairs only, since a repeat pair adjusts instead of consuming a slot; the
            // effect targets made there be more of them than the cap.
            expect((int) targets.size() * 2 > Constants::maxModulationAssignments,
                   "too few targets to fill the cap through distinct pairs");

            for (int index = 0; index < Constants::maxModulationAssignments; ++index)
            {
                const auto [source, target] = pairAt(index);

                expect(fixture.router.assign(source, target, 0.1f, false) >= 0,
                       "slot " + juce::String(index) + " was refused below the cap");
            }

            expectEquals(fixture.router.getAssignmentCount(), Constants::maxModulationAssignments);

            const auto [source, target] = pairAt(Constants::maxModulationAssignments);
            expectEquals(fixture.router.assign(source, target, 0.5f, false),
                         -1, "the cap was exceeded rather than reported");
        }

        beginTest("removeAssignment keeps the live assignments a contiguous prefix");
        {
            Fixture fixture;

            const auto& targets = fixture.router.getBoundTargets();

            for (int index = 0; index < 5; ++index)
                fixture.router.assign(ModulationSourceId::AmpEnv, targets[(size_t) index], 0.2f, false);

            fixture.router.removeAssignment(1);

            expectEquals(fixture.router.getAssignmentCount(), 4);

            // The four survivors are all still findable, and the removed one is not -- which together
            // are what "contiguous prefix" has to mean for a caller.
            expectEquals(fixture.router.findAssignment(ModulationSourceId::AmpEnv, targets[1]), -1,
                         "the removed assignment is still findable");

            for (const int index : { 0, 2, 3, 4 })
                expect(fixture.router.findAssignment(ModulationSourceId::AmpEnv,
                                                     targets[(size_t) index]) >= 0,
                       "assignment " + juce::String(index) + " was lost by the shuffle");

            fixture.router.removeAssignment(99);
            expectEquals(fixture.router.getAssignmentCount(), 4, "an out-of-range remove changed the list");
        }

        beginTest("a target is named by its parameter or its label");
        {
            Fixture fixture;

            expectEquals(fixture.router.targetName(ModTarget::Osc1_OutputMute), juce::String("Mute"));

            const auto* attack = fixture.processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                     .getParameter(ParameterConfigs::ampEnvAttackID);

            expectEquals(fixture.router.targetName(ModTarget::AmpEnv_Attack), attack->getName(64));
            expectEquals(fixture.router.targetName(ModTarget::None), juce::String());
        }

        beginTest("a voiceless read returns the last-triggered voice's value");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;

            fixture.router.assign(ModulationSourceId::Lfo1, target, 0.5f, false);

            for (int voice = 0; voice < Constants::maxVoices; ++voice)
                fixture.perVoice.setValueFor(voice, (float) voice / (float) Constants::maxVoices);

            // Before any note, the voiceless column is voice 0's rather than indeterminate.
            fixture.block();
            expectEquals(fixture.read(target, ModulationRouter::voicelessIndex),
                         fixture.read(target, 0));

            fixture.router.noteOn(7);
            fixture.block();

            expectEquals(fixture.read(target, ModulationRouter::voicelessIndex),
                         fixture.read(target, 7),
                         "the voiceless column did not follow the last-triggered voice");

            fixture.router.noteOn(19);
            fixture.block();

            expectEquals(fixture.read(target, ModulationRouter::voicelessIndex),
                         fixture.read(target, 19));
        }

        beginTest("the same chunk sequence resolves identically at chunk sizes 1, 32 and 512");
        {
            // The property the fixed grid exists for: a preset rendered at one buffer size and at
            // another has to produce the same values, or a null-test baseline is true only for the
            // size it was recorded at.
            const auto valueAfter = [](const int chunk, const int totalSamples)
            {
                Fixture fixture;

                fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_OutputVolume, 0.4f, false);
                fixture.shared.setValue(0.3f);

                fixture.router.beginBlock({});

                for (int rendered = 0; rendered < totalSamples; rendered += chunk)
                    fixture.router.advanceChunk(juce::jmin(chunk, totalSamples - rendered));

                return fixture.read(ModTarget::Osc1_OutputVolume);
            };

            const float atOne = valueAfter(1, 1024);
            const float atThirtyTwo = valueAfter(32, 1024);
            const float atFiveTwelve = valueAfter(512, 1024);

            expectEquals(atThirtyTwo, atOne, "a 32-sample chunk resolved differently from a 1-sample one");
            expectEquals(atFiveTwelve, atOne, "a 512-sample chunk resolved differently from a 1-sample one");
        }

        beginTest("a real source rendered twice from reset() produces the same values, chunk for chunk");
        {
            // The fakes above cannot show this: their value is whatever the case last set, so two
            // runs agree for a reason that has nothing to do with reset(). A real LFO carries a
            // phase, which is exactly the state a re-render has to start from the same place.
            const auto renderValues = [](const int chunks)
            {
                RealSourceFixture fixture;

                // NEGATIVE, deliberately: the output level's base sits at the top of its range, so a
                // positive depth would clamp flat on every chunk and the case would pass against a
                // source that never moved.
                fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, -0.6f, false);
                fixture.router.beginBlock({});

                std::vector<float> values;

                for (int chunk = 0; chunk < chunks; ++chunk)
                {
                    fixture.router.advanceChunk(Constants::modulationChunkSamples);
                    values.push_back(fixture.router.readFor(ModTarget::Osc1_OutputVolume).valueFor(0));
                }

                return values;
            };

            const auto first = renderValues(200);
            const auto second = renderValues(200);

            expect(first == second, "two renders from reset() diverged");
            expect(first.size() > 1 && first.front() != first.back(),
                   "the source never moved, so the case would pass on a broken one too");
        }

        beginTest("a real source resolves identically at chunk sizes 1, 32 and 512");
        {
            // The other half of the fixed grid's promise, driven by something with a phase: the
            // fixed source's own case above proves the accumulation is size-independent, and this
            // proves the SOURCE is.
            const auto valueAfter = [](const int chunk, const int totalSamples)
            {
                RealSourceFixture fixture;

                // NEGATIVE, deliberately: the output level's base sits at the top of its range, so a
                // positive depth would clamp flat on every chunk and the case would pass against a
                // source that never moved.
                fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, -0.6f, false);
                fixture.router.beginBlock({});

                for (int rendered = 0; rendered < totalSamples; rendered += chunk)
                    fixture.router.advanceChunk(juce::jmin(chunk, totalSamples - rendered));

                return fixture.router.readFor(ModTarget::Osc1_OutputVolume).valueFor(0);
            };

            const float atOne = valueAfter(1, 4096);
            const float atThirtyTwo = valueAfter(32, 4096);
            const float atFiveTwelve = valueAfter(512, 4096);

            // Not exact, unlike the fixed source's case: an accumulator summing 4096 increments of
            // one sample each carries more rounding than one summing 8 of 512. What the grid
            // guarantees is the same position, not the same bit pattern.
            expectWithinAbsoluteError(atThirtyTwo, atOne, 1.0e-3f,
                                      "a 32-sample chunk resolved differently from a 1-sample one");
            expectWithinAbsoluteError(atFiveTwelve, atOne, 1.0e-3f,
                                      "a 512-sample chunk resolved differently from a 1-sample one");
        }

        beginTest("the block's transport moves per chunk and returns to the host's on the next block");
        {
            // The reported bug: a transport-locked LFO stepped once per buffer instead of moving,
            // because every chunk of a block was advanced with the same bar position.
            AddictiveAudioProcessor processor;
            ModulationRouter router(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            ContextRecordingSource source;

            router.addSource(ModulationSourceId::Lfo1, source);
            router.prepare(sampleRate);
            processor.getModulatorRoster().add(ModulatorRoster::Type::Lfo);

            ModulationContext hostContext;
            hostContext.bpm = 120.0;
            hostContext.ppqPosition = 4.0;
            hostContext.isPlaying = true;
            hostContext.samplesElapsed = 0;

            const int chunk = Constants::modulationChunkSamples;
            const double perChunk = (double) chunk * hostContext.bpm / (60.0 * sampleRate);

            router.beginBlock(hostContext);

            for (int index = 0; index < 4; ++index)
            {
                router.advanceChunk(chunk);

                expectWithinAbsoluteError(source.lastContext.ppqPosition,
                                          hostContext.ppqPosition + (double) index * perChunk, 1.0e-9,
                                          "chunk " + juce::String(index) + " read the wrong bar position");
                expect(source.lastContext.samplesElapsed == (juce::int64) index * (juce::int64) chunk,
                       "chunk " + juce::String(index) + " read the wrong elapsed sample count");
            }

            // The host's own number every block rather than whatever the chunks accumulated, which is
            // what keeps a relocated playhead authoritative and stops the carry drifting.
            router.beginBlock(hostContext);
            router.advanceChunk(chunk);

            expectWithinAbsoluteError(source.lastContext.ppqPosition, hostContext.ppqPosition, 1.0e-9,
                                      "a new block did not return to the host's bar position");
        }

        beginTest("a target's first assignment creates its strip, and its last removal drops it");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);

            expect(fixture.router.findStrip(target) >= 0, "the first assignment created no strip");
            expectEquals(fixture.router.getStrip(target).amount, 1.0f);
            expect(! fixture.router.getStrip(target).bypassed, "a new strip started bypassed");

            fixture.router.assign(ModulationSourceId::Lfo1, target, 0.2f, false);
            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::AmpEnv, target));

            expect(fixture.router.findStrip(target) >= 0, "the strip went while an assignment remained");

            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::Lfo1, target));

            expectEquals(fixture.router.findStrip(target), -1, "the last removal left the strip");
        }

        beginTest("a strip's amount scales every depth on it");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);
            fixture.shared.setValue(1.0f);
            fixture.router.setStripAmount(target, 0.5f);
            fixture.block();

            const float expected = range.convertFrom0to1(
                                       juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + 0.25f));

            expectWithinAbsoluteError(fixture.read(target), expected, 1.0e-3f);
        }

        beginTest("a bypassed strip reads its base and keeps its assignments enabled");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);
            fixture.shared.setValue(1.0f);
            fixture.router.setStripBypassed(target, true);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-4f);
            expect(fixture.router.getAssignment(
                       fixture.router.findAssignment(ModulationSourceId::AmpEnv, target)).enabled,
                   "bypassing the strip disabled its assignment");
        }

        beginTest("a strip setter on an unassigned target does nothing");
        {
            Fixture fixture;

            fixture.router.setStripAmount(ModTarget::Osc1_Cent, 0.3f);

            expectEquals(fixture.router.findStrip(ModTarget::Osc1_Cent), -1);
        }

        beginTest("removeAllAssignmentsOn removes only that target's assignments and its strip");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_OutputVolume, 0.5f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, 0.2f, false);
            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 0.3f, false);

            fixture.router.removeAllAssignmentsOn(ModTarget::Osc1_OutputVolume);

            expectEquals(fixture.router.getAssignmentCount(), 1);
            expectEquals(fixture.router.findStrip(ModTarget::Osc1_OutputVolume), -1);
            expect(fixture.router.findStrip(ModTarget::Osc1_Cent) >= 0, "another target's strip went too");
        }

        beginTest("cards come back in creation order whatever the targets' numbers, blocks in bar order");
        {
            Fixture fixture;

            const std::vector<ModulationSourceId> barOrder { ModulationSourceId::AmpEnv, ModulationSourceId::Lfo1,
                                                             ModulationSourceId::ModWheel };

            fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::AmpEnv_Sustain, 0.1f, false);
            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Octave, 0.1f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent, 0.1f, false);
            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 0.1f, false);

            const auto strips = fixture.router.orderedStrips(barOrder);

            expectEquals((int) strips.size(), 3);

            if (strips.size() == 3)
            {
                expect(strips[0].target == ModTarget::AmpEnv_Sustain);
                expect(strips[1].target == ModTarget::Osc1_Octave);
                expect(strips[2].target == ModTarget::Osc1_Cent);

                expectEquals((int) strips[2].assignmentIndices.size(), 2);

                if (strips[2].assignmentIndices.size() == 2)
                {
                    expect(fixture.router.getAssignment(strips[2].assignmentIndices[0]).source == ModulationSourceId::AmpEnv);
                    expect(fixture.router.getAssignment(strips[2].assignmentIndices[1]).source == ModulationSourceId::Lfo1);
                }

                for (const auto& strip : strips)
                    expectEquals(strip.stripElement, fixture.router.findStrip(strip.target));
            }
        }

        beginTest("an added card is empty, and goes once a modulator is added and removed");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_Cent;
            const std::vector<ModulationSourceId> barOrder { ModulationSourceId::AmpEnv, ModulationSourceId::Lfo1 };

            fixture.router.addStrip(target);
            fixture.router.addStrip(target);

            auto strips = fixture.router.orderedStrips(barOrder);
            expectEquals((int) strips.size(), 1, "adding a card twice made two");

            if (strips.size() == 1)
            {
                expect(strips[0].target == target);
                expect(strips[0].assignmentIndices.empty());
            }

            fixture.router.assign(ModulationSourceId::Lfo1, target, 0.2f, false);
            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::Lfo1, target));

            expect(fixture.router.orderedStrips(barOrder).empty(), "removing the card's last modulator left the card");
        }

        beginTest("ensureStripsForAssignments gives every assigned target a card");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_Cent;

            fixture.router.assign(ModulationSourceId::Lfo1, target, 0.2f, false);
            // What a preset saved before every assigned target had an element loads as.
            auto& domainState = fixture.processor.getDomainStateRegistry();
            domainState.setActiveCount(domainState.resolve(DomainStateConfigs::modStripID), 0);

            expect(fixture.router.orderedStrips({}).empty(), "a target with no element was listed");

            fixture.router.ensureStripsForAssignments();
            fixture.router.ensureStripsForAssignments();

            const auto strips = fixture.router.orderedStrips({});
            expectEquals((int) strips.size(), 1);
            expect(fixture.router.findStrip(target) >= 0);
        }

        beginTest("every real target has an amount target named after it");
        {
            Fixture fixture;

            for (const auto target : fixture.router.getBoundTargets())
                if (! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target))
                    expectEquals(fixture.router.targetName(ModulationTargets::amountTargetFor(target)),
                                 fixture.router.targetName(target) + " Amount");
        }

        beginTest("a modulated amount scales the target's depths per voice");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);
            fixture.shared.setValue(1.0f);

            fixture.router.assign(ModulationSourceId::Lfo1, ModulationTargets::amountTargetFor(target), -1.0f, false);
            fixture.perVoice.setValueFor(0, 0.0f);
            fixture.perVoice.setValueFor(1, 0.5f);

            fixture.block();

            const auto expectedAt = [&](const float offset)
            {
                return range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + offset));
            };

            expectWithinAbsoluteError(fixture.read(target, 0), expectedAt(0.5f), 1.0e-3f);
            expectWithinAbsoluteError(fixture.read(target, 1), expectedAt(0.25f), 1.0e-3f);
        }

        beginTest("removing a target's last assignment removes the assignments onto its amount");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, ModulationTargets::amountTargetFor(target), -1.0f, false);

            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::AmpEnv, target));

            expectEquals(fixture.router.getAssignmentCount(), 0);
            expectEquals(fixture.router.findStrip(target), -1);
            expectEquals(fixture.router.findStrip(ModulationTargets::amountTargetFor(target)), -1);
        }

        beginTest("an amount's own amount is not a target");
        {
            Fixture fixture;

            expect(fixture.router.targetName((ModTarget) (2 * ModulationTargets::amountTargetOffset + 1)).isEmpty());
        }

        beginTest("a modulated depth scales its assignment's excursion");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::Lfo1, target, 1.0f, false);
            fixture.perVoice.setValueFor(0, 0.2f);

            // A quarter of the depth target's -1..1 range is half a unit, which takes a depth of one to a half.
            fixture.router.assign(ModulationSourceId::AmpEnv,
                                  ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, target), -0.25f, false);
            fixture.shared.setValue(1.0f);

            fixture.block();

            const float expected = range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + 0.1f));

            expectWithinAbsoluteError(fixture.read(target, 0), expected, 1.0e-3f);
        }

        beginTest("a depth in the extended family resolves, and removing it restores the plain depth");
        {
            Fixture fixture;

            FixedModulationSource last(false);
            fixture.router.addSource(ModulationSourceId::Env8, last);

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);
            const auto depth = ModulationTargets::depthTargetFor(ModulationSourceId::Env8, target);

            fixture.router.assign(ModulationSourceId::Env8, target, 0.5f, false);
            last.setValue(0.2f);

            fixture.router.assign(ModulationSourceId::AmpEnv, depth, -0.125f, false);
            fixture.shared.setValue(1.0f);

            fixture.block();

            const auto expectedAt = [&](const float excursion)
            {
                return range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + excursion));
            };

            // A depth of a half, less a quarter from the depth target's -1..1 range.
            expectWithinAbsoluteError(fixture.read(target, 0), expectedAt(0.05f), 1.0e-3f);

            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::AmpEnv, depth));
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target, 0), expectedAt(0.1f), 1.0e-3f);
        }

        beginTest("removing an assignment removes the assignments onto its depth");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto depth = ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, target);

            fixture.router.assign(ModulationSourceId::Lfo1, target, 0.5f, false);
            fixture.router.assign(ModulationSourceId::AmpEnv, depth, 0.3f, false);
            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.2f, false);

            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::Lfo1, target));

            expectEquals(fixture.router.getAssignmentCount(), 1);
            expectEquals(fixture.router.findAssignment(ModulationSourceId::AmpEnv, depth), -1);
            expectEquals(fixture.router.findStrip(depth), -1);
        }

        beginTest("one modulator can drive one target more than once, up to the cap");
        {
            Fixture fixture;

            const auto source = ModulationSourceId::Lfo1;
            const auto target = ModTarget::Osc1_OutputVolume;

            const int first = fixture.router.addAssignment(source, target, 0.1f, false);
            const int second = fixture.router.addAssignment(source, target, 0.2f, false);

            expectEquals(fixture.router.countAssignments(source, target), 2);
            expectEquals(fixture.router.occurrenceOf(first), 0);
            expectEquals(fixture.router.occurrenceOf(second), 1);

            // assign() keeps meaning "the first copy", which is what an armed drag edits.
            fixture.router.assign(source, target, 0.5f, false);
            expectWithinAbsoluteError(fixture.router.getAssignment(first).depth, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError(fixture.router.getAssignment(second).depth, 0.2f, 1.0e-6f);

            fixture.router.addAssignment(source, target, 0.3f, false);
            fixture.router.addAssignment(source, target, 0.4f, false);
            expectEquals(fixture.router.addAssignment(source, target, 0.6f, false), -1);
            expectEquals(fixture.router.countAssignments(source, target), ModulationTargets::maxAssignmentsPerPair);
        }

        beginTest("removing a copy drops its depth modulation and renumbers the later copies'");
        {
            Fixture fixture;

            const auto source = ModulationSourceId::Lfo1;
            const auto target = ModTarget::Osc1_OutputVolume;
            const auto depth0 = ModulationTargets::depthTargetFor(source, target, 0);
            const auto depth1 = ModulationTargets::depthTargetFor(source, target, 1);

            fixture.router.addAssignment(source, target, 0.1f, false);
            fixture.router.addAssignment(source, target, 0.2f, false);
            fixture.router.assign(ModulationSourceId::AmpEnv, depth0, 0.3f, false);
            fixture.router.assign(ModulationSourceId::ModWheel, depth1, 0.4f, false);

            fixture.router.removeAssignment(fixture.router.findAssignment(source, target, 0));

            const int survivor = fixture.router.findAssignment(source, target, 0);
            expect(survivor >= 0);
            expectWithinAbsoluteError(fixture.router.getAssignment(survivor).depth, 0.2f, 1.0e-6f);
            expectEquals(fixture.router.findAssignment(source, target, 1), -1);

            expectEquals(fixture.router.findAssignment(ModulationSourceId::AmpEnv, depth0), -1);
            expect(fixture.router.findAssignment(ModulationSourceId::ModWheel, depth0) >= 0);
            expectEquals(fixture.router.findAssignment(ModulationSourceId::ModWheel, depth1), -1);
            expect(fixture.router.findStrip(depth0) >= 0);
            expectEquals(fixture.router.findStrip(depth1), -1);
        }

        beginTest("a modulated depth scales only its own copy");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            fixture.router.addAssignment(ModulationSourceId::Lfo1, target, 0.5f, false);
            fixture.router.addAssignment(ModulationSourceId::Lfo1, target, 0.5f, false);
            fixture.perVoice.setValueFor(0, 0.2f);

            // Pulls the second copy's depth from a half to zero, leaving the first copy's 0.1 excursion.
            fixture.router.assign(ModulationSourceId::AmpEnv,
                                  ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, target, 1), -0.25f, false);
            fixture.shared.setValue(1.0f);

            fixture.block();

            const float expected = range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + 0.1f));

            expectWithinAbsoluteError(fixture.read(target, 0), expected, 1.0e-3f);
        }

        beginTest("deleting an effect removes the modulation on its targets");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();
            auto& router = processor.getModulationRouter();

            const int slot = patch.add(EffectType::Filter, {});
            const auto target = ModulationTargets::effectParamTarget(slot, 0);

            router.assign(ModulationSourceId::Lfo1, target, 0.5f, false);
            patch.remove(slot);

            expectEquals(router.findAssignment(ModulationSourceId::Lfo1, target), -1);
            expectEquals(router.findStrip(target), -1);
        }

        beginTest("the add-parameter menu opens on five top folders and lists only what exists");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();
            auto& router = processor.getModulationRouter();
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            ModulationUiState state(router, watcher);

            const auto nothingOccupied = [](int) { return false; };

            const auto empty = ModMatrixTargetMenu::build(state, nothingOccupied, {});

            expectEquals((int) empty.size(), 5);

            for (int index = 0; index < juce::jmin(5, (int) empty.size()); ++index)
                expectEquals(empty[(size_t) index].label, ModTargetPath::topFolders()[index]);

            if (empty.size() == 5)
                expect(empty[1].children.empty() && ! empty[1].enabled, "an empty top folder is a disabled entry");

            const int slot = patch.add(EffectType::Delay, {});
            patch.connect({ slot, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            const auto cable = patch.getCable(patch.getCableCount() - 1);

            LiveCable live;
            live.name = EffectConfigs::instanceName(slot) + " > " + EffectConfigs::instanceName(EffectConfigs::audioOutSlot());
            live.sourceGain = ModulationTargets::effectCableGainTarget(cable.source.slot, true, cable.source.node, cable.sourceCable);
            live.destinationGain = ModulationTargets::effectCableGainTarget(cable.destination.slot, false,
                                                                            cable.destination.node, cable.destinationCable);
            live.mute = ModulationTargets::effectCableMuteTarget(cable.source.slot, cable.sourceCable);
            live.solo = ModulationTargets::effectCableSoloTarget(cable.source.slot, cable.sourceCable);

            const auto cabled = ModMatrixTargetMenu::build(state, nothingOccupied, { live });
            const auto cablesOf = [this](const std::vector<MenuNode>& menu) -> const MenuNode*
            {
                if (menu.size() != 5 || menu[2].children.empty() || menu[2].children.back().label != "Cables")
                {
                    expect(false, "Effect's last child is not a Cables folder");
                    return nullptr;
                }

                return &menu[2].children.back();
            };

            if (const auto* cables = cablesOf(cabled))
            {
                expectEquals((int) cables->children.size(), 1);
                expectEquals((int) cables->children.front().children.size(), 4);
            }

            // A target with a card is left out of the menu, and the card's amount appears under Assign.
            router.addStrip(live.solo);

            const auto carded = ModMatrixTargetMenu::build(state, nothingOccupied, { live });

            if (const auto* cables = cablesOf(carded))
            {
                const auto& leaves = cables->children.front().children;

                expectEquals((int) leaves.size(), 3);

                for (const auto& leaf : leaves)
                    expect(leaf.id != juce::String((int) live.solo), "a target with a card is still listed");
            }

            const auto amountId = juce::String((int) ModulationTargets::amountTargetFor(live.solo));
            const bool amountListed = carded.size() == 5 && carded[3].children.size() == 1
                                   && std::any_of(carded[3].children.front().children.begin(),
                                                  carded[3].children.front().children.end(),
                                                  [&amountId](const MenuNode& leaf) { return leaf.id == amountId; });

            expect(amountListed, "Assign does not hold the card's amount");
        }

        beginTest("a matrix target sits under its source row");
        {
            AddictiveAudioProcessor processor;
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            ModulationUiState state(processor.getModulationRouter(), watcher);

            const std::vector<ModTargetPath::Level> amount { { "Mix" }, { "Matrix" }, { "M1" }, { "To M2 Amount" } };
            const std::vector<ModTargetPath::Level> send { { "Mix" }, { "Matrix" }, { "M3" }, { "To Channel 1 Level" } };

            expect(ModTargetPath::of(ModulationTargets::modAmountTarget(0, 1), state, {}) == amount, "a modulation cell is not under its row");
            expect(ModTargetPath::of(ModulationTargets::sendLevelTarget(2, 0), state, {}) == send, "an output cell is not under its row");
        }

        beginTest("an assignment onto an amount target has no depth target");
        {
            Fixture fixture;

            const auto amount = ModulationTargets::amountTargetFor(ModTarget::Osc1_OutputVolume);

            expect(fixture.router.targetName(ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, amount)).isEmpty());
            expect(fixture.router.targetName(
                       ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume))
                       .isNotEmpty());
        }

        beginTest("the audio-thread calls perform no heap allocation");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_OutputVolume, 0.5f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::AmpEnv_Sustain, 0.5f, true);
            fixture.router.setStripAmount(ModTarget::Osc1_OutputVolume, 0.5f);
            fixture.router.assign(ModulationSourceId::Lfo1, ModulationTargets::amountTargetFor(ModTarget::Osc1_OutputVolume),
                                  -0.5f, false);

            // The first block is measured separately from the steady state, because the assignment
            // rebuild only runs on a block whose version has moved -- measuring only the second would
            // leave the rebuild, which is the expensive-looking half, untested.
            int firstBlock = 0;
            {
                AllocationCounting::ScopedCounter counter;
                fixture.router.beginBlock({});
                fixture.router.advanceChunk(Constants::modulationChunkSamples);
                firstBlock = counter.getCount();
            }

            int steadyBlock = 0;
            {
                AllocationCounting::ScopedCounter counter;
                fixture.router.beginBlock({});
                fixture.router.advanceChunk(Constants::modulationChunkSamples);
                steadyBlock = counter.getCount();
            }

            int notes = 0;
            {
                AllocationCounting::ScopedCounter counter;
                fixture.router.noteOn(3);
                fixture.router.noteOff(3);
                notes = counter.getCount();
            }

            // Asserted outside every counter's scope: expectEquals builds juce::Strings for its
            // failure message, so asserting inside one would count the assertion itself.
            expectEquals(firstBlock, 0, "the first block allocated, assignment rebuild included");
            expectEquals(steadyBlock, 0, "a steady-state block allocated");
            expectEquals(notes, 0, "noteOn/noteOff allocated");
        }

        beginTest("the allocation counter can still see an allocation it is meant to catch");
        {
            // Without this, a counter that stopped taking effect would report zero everywhere and the
            // case above would pass while measuring nothing at all.
            int observed = 0;
            std::vector<int> scratch;
            {
                AllocationCounting::ScopedCounter counter;
                scratch.resize(64);
                observed = counter.getCount();
            }

            expect(observed > 0, "the allocation counter no longer observes a real allocation");
        }
    }

private:
    /**
        A router driven by a REAL LFO rather than by a fake.

        Separate from Fixture rather than an option on it, because the two answer different
        questions: Fixture's fakes make an assertion depend only on the accumulation, and this one
        exists precisely for the properties that depend on a source having state of its own.
    */
    struct RealSourceFixture
    {
        RealSourceFixture()
            : router(processor.getParameterRegistry(), processor.getDomainStateRegistry()),
              lfo(router, processor.getDomainStateRegistry())
        {
            router.addSource(ModulationSourceId::Lfo1, lfo);
            router.prepare(sampleRate);
        }

        AddictiveAudioProcessor processor;
        ModulationRouter router;
        LfoOscillator lfo;
    };

    /**
        A processor, a router over its two registries, and the two fake sources registered on it.

        A whole AddictiveAudioProcessor because the router resolves every declared target against the
        real parameter set: a cut-down registry would let a case pass against a target list that does
        not match the one the plugin ships.
    */
    struct Fixture
    {
        Fixture()
            : router(processor.getParameterRegistry(), processor.getDomainStateRegistry())
        {
            router.addSource(ModulationSourceId::AmpEnv, shared);
            router.addSource(ModulationSourceId::Lfo1, perVoice);
            router.prepare(sampleRate);

            for (const auto target : router.getBoundTargets())
                baseline[(int) target] = router.publishedValue(target);
        }

        /** One block of one chunk, which is all any case here needs to resolve a value. */
        void block()
        {
            router.beginBlock({});
            router.advanceChunk(Constants::modulationChunkSamples);
        }

        [[nodiscard]] float read(const ModTarget target, const int voice = 0) const
        {
            return router.readFor(target).valueFor(voice);
        }

        /**
            What `target` read before anything was assigned to it.

            Snapshotted at construction rather than re-derived, because publishedValue() answers the
            base only while nothing drives the target -- which stops being true the moment a case
            assigns to it.
        */
        [[nodiscard]] float baseOf(const ModTarget target) const
        {
            return baseline.at((int) target);
        }

        /**
            The declared range of `target`'s parameter, for a case that has to state where the top of
            the range is.

            Taken from the parameter rather than restated, so a case cannot pass by agreeing with a
            number somebody typed twice.
        */
        [[nodiscard]] juce::NormalisableRange<float> rangeOf(const ModTarget target)
        {
            return processor.getParameterRegistry().getAudioProcessorValueTreeState()
                       .getParameter(parameterIdFor(target))->getNormalisableRange();
        }

        /** The two targets the cases here take a range from, mapped back to their parameter IDs. */
        [[nodiscard]] static juce::String parameterIdFor(const ModTarget target)
        {
            if (target == ModTarget::Osc1_OutputVolume)
                return ParameterConfigs::oscVolumeID;

            if (target == ModTarget::AmpEnv_Sustain)
                return ParameterConfigs::ampEnvSustainID;

            jassertfalse;

            return {};
        }

        AddictiveAudioProcessor processor;
        FixedModulationSource shared { false };
        FixedModulationSource perVoice { true };
        ModulationRouter router;

        std::map<int, float> baseline;
    };
};

static ModulationRouterTests modulationRouterTests;
