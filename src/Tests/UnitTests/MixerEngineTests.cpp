/*
  ==============================================================================

    MixerEngineTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <algorithm>
#include <array>
#include <cmath>

#include "Core/Parameters/MixConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Kernels/HarmonicKernels.h"
#include "Generate/Routing/GeneratorCables.h"
#include "Mix/MixerEngine.h"
#include "Mix/MixerTopology.h"
#include "PluginProcessor.h"

//==============================================================================

/** Pins what a voice's generators do to the buses: which slots they reach and how the sends scale them. */
class MixerEngineTests : public juce::UnitTest
{
public:
    MixerEngineTests() : juce::UnitTest("MixerEngine", "Core") {}

    void runTest() override
    {
        beginTest("one generator at defaults reaches bus 0 bit-identical");
        {
            Fixture fixture;
            fixture.render({ 0 });

            for (int s = 0; s < chunk; ++s)
            {
                expect(juce::exactlyEqual(fixture.buses.getSample(0, s), (float) signal(s)));
                expect(juce::exactlyEqual(fixture.buses.getSample(1, s), (float) signal(s)));
            }

            expect(fixture.buses.getMagnitude(2, 0, chunk) == 0.0f, "another bus took the signal");
        }

        beginTest("two generators on M1 sum");
        {
            Fixture fixture;
            fixture.setCables(1, 1);
            fixture.render({ 0, 1 });

            for (int s = 0; s < chunk; ++s)
                expectEquals(fixture.buses.getSample(0, s), (float) (2.0 * signal(s)));
        }

        beginTest("an uncabled generator is silent and reports it");
        {
            Fixture fixture;
            fixture.setCables(0, 0);
            fixture.render({ 0 });

            expect(! fixture.mixer.isCabled(0));
            expect(fixture.buses.getMagnitude(0, chunk) == 0.0f);
        }

        beginTest("a -100 % send inverts");
        {
            Fixture fixture;
            fixture.setSend(0, 0, -100.0f);
            fixture.render({ 0 });

            for (int s = 0; s < chunk; ++s)
                expectEquals(fixture.buses.getSample(0, s), (float) -signal(s));
        }

        beginTest("moving a slot to channel 2 empties bus 0");
        {
            Fixture fixture;
            fixture.setSend(0, 0, 0.0f);
            fixture.setSend(0, 1, 100.0f);
            fixture.render({ 0 });

            expect(fixture.buses.getMagnitude(0, 0, chunk) == 0.0f);

            for (int s = 0; s < chunk; ++s)
                expectEquals(fixture.buses.getSample(2, s), (float) signal(s));
        }

        beginTest("generator cables: connect is idempotent and a default is N to MN");
        {
            AddictiveAudioProcessor processor;
            GeneratorCables cables(processor.getDomainStateRegistry());

            expect(cables.slotsOf(3) == std::vector<int> { 3 });

            cables.connect(3, 0);
            cables.connect(3, 0);

            expect(cables.slotsOf(3) == std::vector<int> { 0, 3 });
            expect(cables.generatorsOn(0) == std::vector<int> { 0, 3 });

            cables.disconnect(3, 3);
            expect(cables.slotsOf(3) == std::vector<int> { 0 });

            cables.resetToDefault(3);
            expect(cables.slotsOf(3) == std::vector<int> { 3 });
        }

        beginTest("clearing a generator's cables silences it");
        {
            Fixture fixture;
            fixture.processor.getGeneratorRoster().getCables().clear(0);
            fixture.render({ 0 });

            expect(fixture.buses.getMagnitude(0, chunk) == 0.0f);
        }

        beginTest("a removed generator's slot comes back at its default on re-add");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);

            roster.getCables().connect(1, 0);
            roster.remove(1);

            expect(roster.getCables().slotsOf(1).empty(), "a removed generator kept its cables");

            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);
            expect(roster.getCables().slotsOf(1) == std::vector<int> { 1 });
        }

        beginTest("centre pan is exactly unity and a full pan empties one side");
        {
            expect(MixerEngine::balanceGains(0.0f) == std::pair { 1.0f, 1.0f });
            expect(MixerEngine::balanceGains(1.0f) == std::pair { 0.0f, 1.0f });
            expect(MixerEngine::balanceGains(-1.0f) == std::pair { 1.0f, 0.0f });
        }

        beginTest("width 1 leaves samples bit-identical and width 0 sums to mono");
        {
            double left = 0.3, right = -0.1;
            MixerEngine::applyWidth(left, right, 1.0);

            expect(juce::exactlyEqual(left, 0.3) && juce::exactlyEqual(right, -0.1));

            MixerEngine::applyWidth(left, right, 0.0);

            expect(juce::exactlyEqual(left, right));
            expectWithinAbsoluteError(left, 0.1, 1.0e-12);
        }

        beginTest("two solos both sound and others stop; mute beats solo");
        {
            expect(MixerEngine::channelSounds(false, true, true));
            expect(! MixerEngine::channelSounds(false, false, true));
            expect(MixerEngine::channelSounds(false, false, false));
            expect(! MixerEngine::channelSounds(true, true, true));
        }

        beginTest("a muted channel is silent and 0 dB stays bit-identical");
        {
            Fixture fixture;
            auto& state = fixture.processor.getDomainStateRegistry();

            fixture.render({ 0 });
            expect(juce::exactlyEqual(fixture.buses.getSample(0, 7), (float) signal(7)));

            state.set(state.resolve(MixConfigs::channelMuteID), 0, 1.0f);
            fixture.render({ 0 });
            expect(fixture.buses.getMagnitude(0, chunk) == 0.0f);
        }

        beginTest("the peak is taken once");
        {
            Fixture fixture;
            fixture.render({ 0 });

            expect(fixture.mixer.takePeak(0) > 0.1f);
            expect(juce::exactlyEqual(fixture.mixer.takePeak(0), 0.0f));
        }

        beginTest("a chain orders source first");
        {
            MixerTopology::Edges edges {};
            edges[5] = 1 << 2;
            edges[2] = 1 << 0;

            const auto result = MixerTopology::compute(edges);
            const auto positionOf = [&result](const int slot)
            {
                return std::find(result.order.begin(), result.order.end(), slot) - result.order.begin();
            };

            expect(positionOf(5) < positionOf(2) && positionOf(2) < positionOf(0));
            expect(result.feedback == MixerTopology::Edges {});
        }

        beginTest("a two-slot cycle marks exactly one edge");
        {
            MixerTopology::Edges edges {};
            edges[1] = 1 << 3;
            edges[3] = 1 << 1;

            const auto result = MixerTopology::compute(edges);

            expectEquals((int) result.feedback[3], 1 << 1);
            expectEquals((int) result.feedback[1], 0);
        }

        beginTest("a self-edge is feedback");
        {
            MixerTopology::Edges edges {};
            edges[4] = 1 << 4;

            expectEquals((int) MixerTopology::compute(edges).feedback[4], 1 << 4);
        }

        beginTest("no edges gives ascending slots");
        {
            const auto result = MixerTopology::compute({});

            for (int slot = 0; slot < MixerTopology::slots; ++slot)
                expectEquals(result.order[(size_t) slot], slot);
        }

        beginTest("a two-slot cycle shares one group, a forward chain has none, and a self-edge is a group of one");
        {
            MixerTopology::Edges edges {};
            edges[1] = 1 << 3;
            edges[3] = 1 << 1;
            edges[5] = 1 << 6;
            edges[7] = 1 << 7;

            const auto result = MixerTopology::compute(edges);

            expect(result.group[1] >= 0 && result.group[1] == result.group[3]);
            expectEquals(result.group[5], -1);
            expectEquals(result.group[6], -1);
            expect(result.group[7] >= 0 && result.group[7] != result.group[1]);
        }

        beginTest("a group goes after whatever feeds it, whole");
        {
            MixerTopology::Edges edges {};
            edges[0] = 1 << 2;
            edges[2] = 1 << 0;
            edges[1] = 1 << 2;

            const auto result = MixerTopology::compute(edges);
            const auto positionOf = [&result](const int slot)
            {
                return std::find(result.order.begin(), result.order.end(), slot) - result.order.begin();
            };

            expect(positionOf(1) < positionOf(0) && positionOf(1) < positionOf(2));
        }

        beginTest("self-feedback PM of a sine at index 1 turns saw-like");
        {
            Fixture fixture;
            fixture.setCell(0, 0, ModulationMode::PM, (float) (100.0 / std::sqrt(MixerEngine::feedbackIndexAtFull)));

            const auto render = HarmonicKernels::selectModulated();
            const float volume = 1.0f, ratio = 1.0f;
            const double increment = 0.01;
            double phase = 0.0;

            double firstRe = 0.0, firstIm = 0.0, secondRe = 0.0, secondIm = 0.0;

            constexpr int segments = 2500;

            for (int segment = 0; segment < segments; ++segment)
            {
                fixture.mixer.beginSegment();
                fixture.mixer.beginVoice(0);

                expect(fixture.mixer.hasPhaseCells());
                expect(fixture.mixer.slotGroup(0, 0) >= 0);

                fixture.mixer.beginSlotWalk(chunk);

                for (int s = 0; s < chunk; ++s)
                {
                    double sample = 0.0;
                    const double* const offset = fixture.mixer.beginSlotSample(0, 0, s);

                    render(&volume, &ratio, &increment, &phase, 1, offset, &sample, 1);
                    fixture.mixer.addToSlotSample(0, s, sample);
                    fixture.mixer.finishSlotSample(0, 0, s);

                    const double n = juce::MathConstants<double>::twoPi * increment * (segment * chunk + s);

                    firstRe += sample * std::cos(n);
                    firstIm += sample * std::sin(n);
                    secondRe += sample * std::cos(2.0 * n);
                    secondIm += sample * std::sin(2.0 * n);
                }

                fixture.mixer.sendVoice(0, chunk);
                fixture.mixer.finishVoice(0, chunk);
            }

            // Feedback FM's harmonic k stands at 2 J_k(k b) / (k b), so 2 at index 1 is J_2(2) = 0.3528.
            const double second = 2.0 * std::hypot(secondRe, secondIm) / (double) (segments * chunk);
            const double decibels = 20.0 * std::log10(second / 0.3528);

            expectWithinAbsoluteError(decibels, 0.0, 3.0);
            expectGreaterThan(std::hypot(firstRe, firstIm), std::hypot(secondRe, secondIm));
        }

        beginTest("zero depth is bit-identical");
        {
            expect(juce::exactlyEqual(MixerEngine::ringModulated(0.3, -0.7, 0.0), 0.3));
            expect(juce::exactlyEqual(MixerEngine::amplitudeModulated(0.3, -0.7, 0.0), 0.3));
        }

        beginTest("RM at full depth with a modulator of 1 is the destination; AM at full depth with -1 silences");
        {
            expect(juce::exactlyEqual(MixerEngine::ringModulated(0.3, 1.0, 1.0), 0.3));
            expect(juce::exactlyEqual(MixerEngine::amplitudeModulated(0.3, -1.0, 1.0), 0.0));
            expect(juce::exactlyEqual(MixerEngine::amplitudeModulated(0.3, 1.0, 1.0), 0.3));
        }

        beginTest("negative depth inverts the modulator");
        {
            expect(juce::exactlyEqual(MixerEngine::ringModulated(0.3, 0.5, -1.0), MixerEngine::ringModulated(0.3, -0.5, 1.0)));
            expect(juce::exactlyEqual(MixerEngine::amplitudeModulated(0.3, 0.5, -1.0), MixerEngine::amplitudeModulated(0.3, -0.5, 1.0)));
        }

        beginTest("a cell at zero amount leaves the voice on the plain path and bit-identical");
        {
            Fixture fixture;
            fixture.useSlots(2);

            for (const auto mode : { ModulationMode::RM, ModulationMode::PM, ModulationMode::FM })
            {
                fixture.setCell(1, 0, mode, 0.0f);
                fixture.renderSlots({ 0.5, 0.25 });

                expect(! fixture.mixer.hasPhaseCells());
                expectEquals(fixture.buses.getSample(0, 3), 0.5f);
            }
        }

        beginTest("a full PM cell is Serum 2's PD at 16 pi radians on a quartic curve, and a self cell its own on a square curve");
        {
            // Serum 2's PD measured 16 pi radians, which is 8 cycles.
            expectWithinAbsoluteError(MixerEngine::pmOffsetCycles(1.0, 1.0), 8.0, 1.0e-12);
            expectWithinAbsoluteError(MixerEngine::pmOffsetCycles(1.0, 0.5), 8.0 / 16.0, 1.0e-12);
            expectWithinAbsoluteError(MixerEngine::pmOffsetCycles(1.0, -0.5), -8.0 / 16.0, 1.0e-12);
            expectWithinAbsoluteError(MixerEngine::fmAdvanceCycles(1.0, -0.5, 441.0, 44100.0)
                                          / MixerEngine::fmAdvanceCycles(1.0, 1.0, 441.0, 44100.0), -1.0 / 16.0, 1.0e-12);
            expectWithinAbsoluteError(MixerEngine::feedbackOffsetCycles(1.0, 1.0), 0.6, 1.0e-12);
            expectWithinAbsoluteError(MixerEngine::feedbackOffsetCycles(1.0, -0.5), -0.15, 1.0e-12);
        }

        beginTest("an FM cell gives a sine at the note's pitch the index a PM cell gives it at the same amount");
        {
            // The reported bug: a sine on M2 modulating a saw on M1 by FM changed nothing at any amount.
            constexpr int period = 100;
            constexpr double fundamentalHz = 441.0, sampleRate = fundamentalHz * period;

            for (const double depth : { 1.0, 0.6, -0.8 })
            {
                double integral = 0.0, lowest = 0.0, highest = 0.0;

                for (int s = 0; s < 4 * period; ++s)
                {
                    integral += MixerEngine::fmAdvanceCycles(std::sin(juce::MathConstants<double>::twoPi * s / period), depth,
                                                             fundamentalHz, sampleRate);
                    lowest = juce::jmin(lowest, integral);
                    highest = juce::jmax(highest, integral);
                }

                const double fmIndex = 0.5 * (highest - lowest);
                const double pmIndex = std::abs(MixerEngine::pmOffsetCycles(1.0, depth));

                expectWithinAbsoluteError(fmIndex / pmIndex, 1.0, 1.0e-3);
            }
        }

        beginTest("an FM cell on the diagonal runs as PM feedback, since FM feeding itself stalls into DC");
        {
            constexpr int slots = Constants::matrixSlotCount;

            expect(MixConfigs::runningMode(0, ModulationMode::FM) == ModulationMode::PM);
            expect(MixConfigs::runningMode(3 * slots + 3, ModulationMode::FM) == ModulationMode::PM);
            expect(MixConfigs::runningMode(1 * slots + 0, ModulationMode::FM) == ModulationMode::FM);
            expect(MixConfigs::runningMode(0, ModulationMode::AM) == ModulationMode::AM);

            Fixture fixture;
            fixture.setCell(0, 0, ModulationMode::FM, 100.0f);
            fixture.mixer.beginSegment();
            fixture.mixer.beginVoice(0, 441.0);
            fixture.mixer.beginSlotWalk(chunk);

            double last = 0.0;

            for (int s = 0; s < chunk; ++s)
            {
                last = *fixture.mixer.beginSlotSample(0, 0, s);
                fixture.mixer.addToSlotSample(0, s, 1.0);
                fixture.mixer.finishSlotSample(0, 0, s);
            }

            // PM feedback holds at the full self depth of a constant 1; an FM integral would keep climbing.
            expectWithinAbsoluteError(last, MixerEngine::feedbackOffsetCycles(1.0, 1.0), 1.0e-12);
        }

        beginTest("a slot walk orders sources first, and FM's integral grows and resets at voice start");
        {
            Fixture fixture;
            fixture.useSlots(2);
            fixture.setCell(1, 0, ModulationMode::FM, 100.0f);

            std::array<double, chunk> samples {};
            samples.fill(1.0);

            const auto walk = [&]
            {
                fixture.mixer.beginSegment();
                fixture.mixer.beginVoice(0, 441.0);
                expect(fixture.mixer.hasPhaseCells());

                const auto& order = fixture.mixer.slotOrder(0);
                expectEquals(order[0], 1);

                fixture.mixer.beginSlotWalk(chunk);
                expect(fixture.mixer.beginSlot(0, 1, chunk) == nullptr);
                fixture.mixer.addToSlot(1, samples.data(), chunk);

                return fixture.mixer.beginSlot(0, 0, chunk)[chunk - 1];
            };

            const double target = MixerEngine::fmAdvanceCycles(1.0, 1.0, 441.0, 44100.0) * chunk;

            expectWithinAbsoluteError(walk(), target, 1.0e-9);
            expectWithinAbsoluteError(walk(), 2.0 * target, 1.0e-9);

            fixture.mixer.resetVoice(0);

            expectWithinAbsoluteError(walk(), target, 1.0e-9);
        }

        beginTest("a source reads its own already-modulated output");
        {
            Fixture fixture;
            fixture.useSlots(3);
            fixture.setCell(2, 1, ModulationMode::RM, 100.0f);
            fixture.setCell(1, 0, ModulationMode::RM, 100.0f);
            fixture.renderSlots({ 0.5, 0.5, 0.5 });

            expectEquals(fixture.buses.getSample(0, 3), 0.125f);
        }

        beginTest("a feedback edge reads the previous sample, from silence at the start");
        {
            Fixture fixture;
            fixture.useSlots(2);
            fixture.setCell(1, 0, ModulationMode::AM, 100.0f);
            fixture.setCell(0, 1, ModulationMode::RM, 100.0f);
            fixture.renderSlots({ 0.5, 0.5 });

            expectEquals(fixture.buses.getSample(0, 0), 0.25f);
            expectEquals(fixture.buses.getSample(0, 1), 0.28125f);
        }

        beginTest("a slot with no generators modulates as silence");
        {
            Fixture fixture;
            fixture.useSlots(1);
            fixture.setCell(1, 0, ModulationMode::AM, 100.0f);
            fixture.renderSlots({ 0.5 });

            expectEquals(fixture.buses.getSample(0, 3), 0.25f);
        }

        beginTest("unison positions are symmetric and evenly spaced");
        {
            for (int count = 2; count <= Constants::maxUnisonCount; ++count)
            {
                expectEquals(MixerEngine::unisonPosition(0, count), -1.0f);
                expectEquals(MixerEngine::unisonPosition(count - 1, count), 1.0f);

                for (int index = 0; index < count; ++index)
                    expectWithinAbsoluteError(MixerEngine::unisonPosition(index, count),
                                              -MixerEngine::unisonPosition(count - 1 - index, count), 1.0e-6f);
            }
        }

        beginTest("a count of 1 is exactly the base voice");
        {
            for (const auto style : { UnisonStyle::Standard, UnisonStyle::Tight })
                expect(juce::exactlyEqual(MixerEngine::unisonGain(0, 1, 37.0f, style), 1.0f));

            for (const auto spacing : allSpacings)
                expect(juce::exactlyEqual(MixerEngine::unisonDetunePlace(0, 1, spacing, 0.9f), 0.0f));

            expect(juce::exactlyEqual(MixerEngine::unisonSide(0, 1), 0.0f));
        }

        beginTest("spacings follow Serum 2's curves and keep the outermost pair at the detune");
        {
            for (int count = 2; count <= Constants::maxUnisonCount; ++count)
            {
                for (int index = 0; index < count; ++index)
                {
                    const float position = MixerEngine::unisonPosition(index, count);
                    const auto place = [index, count](const UnisonSpacing spacing)
                    {
                        return MixerEngine::unisonDetunePlace(index, count, spacing, 0.5f);
                    };

                    expectWithinAbsoluteError(place(UnisonSpacing::Linear), position, 1.0e-6f);
                    expectWithinAbsoluteError(place(UnisonSpacing::Exponential), position * std::abs(position), 1.0e-6f);
                    expectWithinAbsoluteError(place(UnisonSpacing::InverseExponential),
                                              std::sin(position * juce::MathConstants<float>::halfPi), 1.0e-6f);
                }

                for (const auto spacing : { UnisonSpacing::Linear, UnisonSpacing::Exponential, UnisonSpacing::InverseExponential })
                {
                    expectWithinAbsoluteError(MixerEngine::unisonDetunePlace(0, count, spacing, 0.5f), -1.0f, 1.0e-6f);
                    expectWithinAbsoluteError(MixerEngine::unisonDetunePlace(count - 1, count, spacing, 0.5f), 1.0f, 1.0e-6f);
                }
            }
        }

        beginTest("random spacing places a copy anywhere in the range and keeps an odd count's middle on pitch");
        {
            expectWithinAbsoluteError(MixerEngine::unisonDetunePlace(0, 4, UnisonSpacing::Random, 0.0f), -1.0f, 1.0e-6f);
            expectWithinAbsoluteError(MixerEngine::unisonDetunePlace(3, 4, UnisonSpacing::Random, 0.75f), 0.5f, 1.0e-6f);
            expect(juce::exactlyEqual(MixerEngine::unisonDetunePlace(3, 7, UnisonSpacing::Random, 0.9f), 0.0f));
        }

        beginTest("copies alternate sides in detune order, mirrored, with an odd count's middle centred");
        {
            for (int count = 2; count <= Constants::maxUnisonCount; ++count)
            {
                for (int index = 0; index < count; ++index)
                {
                    const float side = MixerEngine::unisonSide(index, count);
                    const bool middle = count % 2 == 1 && index == count / 2;

                    expect(juce::exactlyEqual(std::abs(side), middle ? 0.0f : 1.0f));
                    expect(juce::exactlyEqual(side, -MixerEngine::unisonSide(count - 1 - index, count)));

                    if (index + 1 < count / 2)
                        expect(juce::exactlyEqual(side, -MixerEngine::unisonSide(index + 1, count)));
                }

                expect(juce::exactlyEqual(MixerEngine::unisonSide(0, count), 1.0f), "the flattest copy pans right");
            }
        }

        beginTest("the spread law keeps a copy's power and is exactly 1 and 1 in the centre");
        {
            const auto centre = MixerEngine::unisonPanGains(0.0f);

            expectWithinAbsoluteError(centre.first, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError(centre.second, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError(MixerEngine::unisonPanGains(1.0f).first, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError(MixerEngine::unisonPanGains(-1.0f).second, 0.0f, 1.0e-6f);

            for (const float pan : { -1.0f, -0.4f, 0.3f, 1.0f })
            {
                const auto [left, right] = MixerEngine::unisonPanGains(pan);
                expectWithinAbsoluteError(left * left + right * right, 2.0f, 1.0e-5f);
            }
        }

        beginTest("copy powers sum to 1 for every count, blend and style");
        {
            for (const auto style : { UnisonStyle::Standard, UnisonStyle::Tight })
            {
                for (int count = 1; count <= Constants::maxUnisonCount; ++count)
                {
                    for (const float blend : { 0.0f, 40.0f, 100.0f })
                    {
                        float power = 0.0f;

                        for (int index = 0; index < count; ++index)
                            power += juce::square(MixerEngine::unisonGain(index, count, blend, style));

                        expectWithinAbsoluteError(power, 1.0f, 1.0e-5f);
                    }
                }
            }
        }

        beginTest("Standard blend 0 sounds only the middle copy or pair, and blend 100 sounds every copy equally");
        {
            for (int count = 2; count <= Constants::maxUnisonCount; ++count)
            {
                for (int index = 0; index < count; ++index)
                {
                    const bool middle = index == count / 2 || (count % 2 == 0 && index == count / 2 - 1);
                    const float silent = MixerEngine::unisonGain(index, count, 0.0f, UnisonStyle::Standard);

                    expect(middle ? silent > 0.0f : juce::exactlyEqual(silent, 0.0f));
                    expectWithinAbsoluteError(MixerEngine::unisonGain(index, count, 100.0f, UnisonStyle::Standard),
                                              1.0f / std::sqrt((float) count), 1.0e-6f);
                }
            }
        }

        beginTest("Tight blend 0 sounds every copy equally, and blend 100 silences the outermost copies");
        {
            for (int count = 3; count <= Constants::maxUnisonCount; ++count)
            {
                expect(juce::exactlyEqual(MixerEngine::unisonGain(0, count, 100.0f, UnisonStyle::Tight), 0.0f));
                expect(juce::exactlyEqual(MixerEngine::unisonGain(count - 1, count, 100.0f, UnisonStyle::Tight), 0.0f));

                for (int index = 0; index < count; ++index)
                    expectWithinAbsoluteError(MixerEngine::unisonGain(index, count, 0.0f, UnisonStyle::Tight),
                                              1.0f / std::sqrt((float) count), 1.0e-6f);
            }
        }

        beginTest("a count of 2 under Tight stays equal at any blend");
        {
            for (const float blend : { 0.0f, 50.0f, 100.0f })
                expect(juce::exactlyEqual(MixerEngine::unisonGain(0, 2, blend, UnisonStyle::Tight),
                                          MixerEngine::unisonGain(1, 2, blend, UnisonStyle::Tight)));
        }

        beginTest("Tight pans the flattest copy left and the sharpest right on the balance law");
        {
            for (const int copy : { 0, 1, 2 })
            {
                Fixture fixture;
                auto& state = fixture.processor.getDomainStateRegistry();
                const auto unison = state.resolve(MixConfigs::unisonID);

                state.set(unison, 0, 3.0f, MixConfigs::unisonCountLane);
                state.set(unison, 0, 100.0f, MixConfigs::unisonSpreadLane);
                state.set(state.resolve(MixConfigs::unisonStyleID), 0, (float) UnisonStyle::Tight);
                fixture.mixer.resetVoice(0);

                std::array<double, chunk> samples {};
                samples.fill(0.5);

                fixture.mixer.beginSegment();
                fixture.mixer.beginVoice(0);
                fixture.mixer.addGenerator(0, samples.data(), chunk);
                fixture.mixer.sendVoice(0, chunk);

                fixture.mixer.beginCopy();
                fixture.mixer.addCopy(samples.data(), chunk);
                fixture.mixer.finishCopy(0, 0, copy, chunk);
                fixture.mixer.finishVoice(0, chunk);
                fixture.mixer.writeSegment(fixture.buses, 0, chunk);

                const auto [left, right] = MixerEngine::balanceGains((float) (copy - 1));
                const float level = 0.5f * MixerEngine::unisonGain(copy, 3, MixConfigs::unisonBlendDefault, UnisonStyle::Tight);

                expectWithinAbsoluteError(fixture.buses.getSample(0, 3), level * left, 1.0e-6f);
                expectWithinAbsoluteError(fixture.buses.getSample(1, 3), level * right, 1.0e-6f);
            }
        }

        beginTest("copies replace the cell's base send and pan by their place");
        {
            Fixture fixture;
            auto& state = fixture.processor.getDomainStateRegistry();
            const auto unison = state.resolve(MixConfigs::unisonID);

            state.set(unison, 0, 2.0f, MixConfigs::unisonCountLane);
            state.set(unison, 0, 100.0f, MixConfigs::unisonSpreadLane);
            fixture.mixer.resetVoice(0);

            std::array<double, chunk> samples {};
            samples.fill(0.5);

            fixture.mixer.beginSegment();
            fixture.mixer.beginVoice(0);
            expect(! fixture.mixer.rendersBase(0), "a slot heard only through copies rendered its base");
            fixture.mixer.addGenerator(0, samples.data(), chunk);
            fixture.mixer.sendVoice(0, chunk);

            fixture.mixer.beginCopy();
            fixture.mixer.addCopy(samples.data(), chunk);
            fixture.mixer.finishCopy(0, 0, 0, chunk);
            fixture.mixer.finishVoice(0, chunk);
            fixture.mixer.writeSegment(fixture.buses, 0, chunk);

            const float expected = 0.5f * MixerEngine::unisonGain(0, 2, 0.0f, UnisonStyle::Standard) * std::sqrt(2.0f);

            expectWithinAbsoluteError(fixture.buses.getSample(0, 3), 0.0f, 1.0e-6f);
            expectWithinAbsoluteError(fixture.buses.getSample(1, 3), expected, 1.0e-6f);
        }

        beginTest("a copy's detune is its place times Detune times the cell's Range");
        {
            Fixture fixture;
            auto& state = fixture.processor.getDomainStateRegistry();
            const auto unison = state.resolve(MixConfigs::unisonID);

            state.set(unison, 0, 3.0f, MixConfigs::unisonCountLane);
            state.set(unison, 0, 50.0f, MixConfigs::unisonDetuneLane);
            state.set(state.resolve(MixConfigs::unisonRangeID), 0, 12.0f);
            fixture.mixer.resetVoice(0);

            expectWithinAbsoluteError(fixture.mixer.unisonDetuneSemitones(0, 0, 0), -6.0, 1.0e-9);
            expectWithinAbsoluteError(fixture.mixer.unisonDetuneSemitones(0, 0, 1), 0.0, 1.0e-9);
            expectWithinAbsoluteError(fixture.mixer.unisonDetuneSemitones(0, 0, 2), 6.0, 1.0e-9);
        }

        beginTest("voices sum in doubles until the bus");
        {
            Fixture fixture;
            fixture.mixer.beginSegment();

            const double large = 1.0, tiny = 1.0e-9;
            std::array<double, chunk> samples {};

            for (const double value : { large, tiny })
            {
                samples.fill(value);
                fixture.mixer.beginVoice(0);
                fixture.mixer.addGenerator(0, samples.data(), chunk);
                fixture.mixer.sendVoice(0, chunk);
                fixture.mixer.finishVoice(0, chunk);
            }

            fixture.mixer.writeSegment(fixture.buses, 0, chunk);

            expectEquals(fixture.buses.getSample(0, 0), (float) (large + tiny));
        }
    }

private:
    static constexpr int chunk = Constants::modulationChunkSamples;

    static constexpr std::array<UnisonSpacing, 4> allSpacings {
        UnisonSpacing::Linear, UnisonSpacing::Exponential, UnisonSpacing::InverseExponential, UnisonSpacing::Random
    };

    static double signal(const int sample) { return std::sin(0.1 * sample) * 0.3; }

    /** A mixer under a processor's registries, with sixteen channels of buses. */
    struct Fixture
    {
        Fixture() : mixer(processor.getDomainStateRegistry(), processor.getModulationRouter())
        {
            mixer.prepare(44100.0);
            buses.clear();
        }

        void setCables(const int generator, const int bits)
        {
            auto& state = processor.getDomainStateRegistry();
            state.set(state.resolve(MixConfigs::generatorCablesID), generator, (float) bits);
        }

        void setSend(const int slot, const int channel, const float percent)
        {
            auto* parameter = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                  .getParameter(MixConfigs::sendLevelID(slot, channel));
            parameter->setValueNotifyingHost(parameter->convertTo0to1(percent));
        }

        /** Cables generators 0 to count-1 to their own slots, and sends only M1 to channel 1. */
        void useSlots(const int count)
        {
            for (int generator = 0; generator < count; ++generator)
                setCables(generator, 1 << generator);

            for (int slot = 1; slot < Constants::matrixSlotCount; ++slot)
                setSend(slot, 0, 0.0f);
        }

        void setCell(const int source, const int destination, const ModulationMode mode, const float percent)
        {
            auto& state = processor.getDomainStateRegistry();
            state.set(state.resolve(MixConfigs::cellModeID), source * Constants::matrixSlotCount + destination, (float) (int) mode);

            auto* parameter = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                  .getParameter(MixConfigs::modAmountID(source, destination));
            parameter->setValueNotifyingHost(parameter->convertTo0to1(percent));
        }

        /** Renders generator N as the constant values[N]. */
        void renderSlots(const std::initializer_list<double> values)
        {
            mixer.beginSegment();
            mixer.beginVoice(0);

            int generator = 0;

            for (const double value : values)
            {
                std::array<double, chunk> samples {};
                samples.fill(value);
                mixer.addGenerator(generator++, samples.data(), chunk);
            }

            mixer.sendVoice(0, chunk);
            mixer.finishVoice(0, chunk);
            mixer.writeSegment(buses, 0, chunk);
        }

        void render(const std::initializer_list<int> generators)
        {
            std::array<double, chunk> samples {};

            for (int s = 0; s < chunk; ++s)
                samples[(size_t) s] = signal(s);

            mixer.beginSegment();
            mixer.beginVoice(0);

            for (const int generator : generators)
                mixer.addGenerator(generator, samples.data(), chunk);

            mixer.sendVoice(0, chunk);
            mixer.finishVoice(0, chunk);
            mixer.writeSegment(buses, 0, chunk);
        }

        AddictiveAudioProcessor processor;
        MixerEngine mixer;
        juce::AudioBuffer<float> buses { 2 * Constants::outputBusCount, chunk };
    };
};

static MixerEngineTests mixerEngineTests;
