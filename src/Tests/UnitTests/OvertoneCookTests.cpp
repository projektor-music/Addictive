/*
  ==============================================================================

    OvertoneCookTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "Tests/UnitTests/TestVoiceRig.h"
#include "Generate/Overtone/WaveformReconstruction.h"
#include "StubHarmonicInsert.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Holds the split between the shared cook and the per-voice tail: which of the locked slot's three
    controls are computed once for every sounding voice, and which one is rolled per note.

    The split is not visible from outside the engine -- the cooked arrays are private and nothing
    reports them. So this suite works from two directions at once, and neither alone would be
    enough:

    - The three RULES are pure statics on the engine, and are tested as arithmetic. That is the same
      split tunedSemitoneOffset() already makes, and for the same reason: a rule inferred from
      rendered audio can only be checked where the audio happens to be sensitive to it.
    - The WIRING -- that the cook actually feeds note-on, and that a re-cook actually reaches a
      voice already sounding -- is tested through processBlock() with a constructed MidiBuffer,
      because that is the path a host takes and no accessor exists to shortcut it.

    One property was deliberately NOT claimed here until 2026-09-06, and the reversal is worth
    keeping rather than deleting, because the mechanism it describes is still exactly right.

    retuneHarmonics() rebuilds a RUNNING harmonic's state from its own current amplitude and angle
    rather than from note.phases, which is what stops a retune clicking -- so a phase pushed into a
    sounding voice used to be true of the call and inaudible in the output, and this suite said a
    case asserting otherwise would be asserting a bug. That conclusion is now inverted: phase opts
    into the jump through an explicit flag, set only by the cook's push and cleared by the retune
    that consumes it, so a phase change IS audible within a held note. A phase that cannot be heard
    is not a control. The audibility cases live in OvertoneEngineVoiceTests, next to the continuity
    case that pins what the jump must not cost.

    Harmonic count remains the cheapest proof that the push happens at all, because a volume change
    is audible on the very next sample and needs no flag.
*/
class OvertoneCookTests : public juce::UnitTest
{
public:
    OvertoneCookTests() : juce::UnitTest("OvertoneEngine cook", "Generate") {}

    void runTest() override
    {
        beginTest("a phase stays a 0..1 cycle fraction however it is offset");
        {
            // Values already in range come back bit-identical, not merely close. That is what keeps
            // a patch built before the locked slot existed rendering the samples it always did: at
            // the default phase of 0 the cook has to be a pure copy.
            expectEquals(OvertoneEngine::wrappedPhaseCycles(0.0f), 0.0f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(0.25f), 0.25f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(0.5f), 0.5f);

            expectEquals(OvertoneEngine::wrappedPhaseCycles(1.25f), 0.25f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(1.0f), 0.0f);

            // The negative half is what a symmetric roll produces, and it is the half a bare fmod()
            // gets wrong -- fmod(-0.25, 1.0) is -0.25, which is not a phase.
            expectEquals(OvertoneEngine::wrappedPhaseCycles(-0.25f), 0.75f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(-1.0f), 0.0f);
        }

        beginTest("rotating by zero is bit-identical");
        {
            // The claim every recorded null baseline rests on. A patch at the default phase with no
            // randomization has to render the samples it always did, so the zero case has to be an
            // exact copy rather than a value that merely rounds to the same place.
            const float phases[] { 0.0f, 0.125f, 0.3333333f, 0.5f, 0.75f, 0.9999f };
            const float ratios[] { 0.5f, 1.0f, 2.0f, 7.5f, 511.25f };

            for (const float phase : phases)
                for (const float ratio : ratios)
                    expectEquals(OvertoneEngine::rotatedPhaseCycles(phase, ratio, 0.0f), phase,
                                 "a rotation of zero moved a phase");
        }

        beginTest("the fundamental rotates by the whole amount");
        {
            // At ratio 1 the rule agrees exactly with the constant offset that came before it, which
            // is what says the correction is confined to the partials rather than being a different
            // control wearing the same name.
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.25f, 1.0f, 0.5f), 0.75f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.75f, 1.0f, 0.5f), 0.25f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.125f, 1.0f, 0.25f), 0.375f);

            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.125f, 1.0f, 0.25f),
                         OvertoneEngine::wrappedPhaseCycles(0.125f + 0.25f),
                         "the fundamental stopped behaving the way a constant offset did");
        }

        beginTest("partial n rotates n times as far");
        {
            // The bug, as arithmetic. A constant offset advances the fundamental by the whole amount
            // and progressively less of a cycle for every partial above it, which is what reads as
            // the control only touching the first harmonic.
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.0f, 2.0f, 0.125f), 0.25f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.0f, 3.0f, 0.125f), 0.375f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.0f, 7.0f, 0.125f), 0.875f);

            // Past a whole cycle for the upper partials, which is the ordinary case and not an edge
            // one: any usable rotation takes harmonic 8 round more than once.
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.5f, 7.0f, 0.25f), 0.25f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.25f, 3.0f, 0.5f), 0.75f);
        }

        beginTest("a non-integer ratio rotates proportionally");
        {
            // The case an index rule gets wrong, and the reason the parameter is a ratio: the remap
            // insert's ratio target can already write a non-integer ratio, and a rotation stated as
            // a time shift stays correct there.
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.0f, 1.5f, 0.5f), 0.75f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.0f, 2.75f, 0.125f), 0.34375f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.125f, 1.5f, 0.25f), 0.5f);

            // Harmonic 1 remapped to ratio 1.5 lands on 0.75, where an index rule would have used
            // ratio 2 and landed on 0.0 -- a whole cycle, i.e. no rotation at all. Without this the
            // two rules would be indistinguishable and the cases above would prove nothing.
            expect(OvertoneEngine::rotatedPhaseCycles(0.0f, 1.5f, 0.5f)
                       != OvertoneEngine::rotatedPhaseCycles(0.0f, 2.0f, 0.5f),
                   "the ratio rule and an index rule agreed, so this case proves nothing");
        }

        beginTest("a rotation stays a 0..1 cycle fraction");
        {
            // The product runs away quickly: the topmost harmonic at ten cycles of rotation is over
            // five thousand cycles, and the result still has to be a phase.
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.0f, 4.0f, 2.5f), 0.0f);
            expectEquals(OvertoneEngine::rotatedPhaseCycles(0.5f, 8.0f, 1.75f), 0.5f);

            // Negative, because that is what a symmetric randomization roll produces constantly --
            // and it is the half a bare fmod() gets wrong.
            for (int h = 0; h < Constants::harmonicAmount; ++h)
            {
                const float rotated = OvertoneEngine::rotatedPhaseCycles(drawnPhase(h), drawnRatio(h),
                                                                         -9.75f);

                expect(rotated >= 0.0f && rotated < 1.0f,
                       "harmonic " + juce::String(h) + " left the 0..1 range");
            }
        }

        beginTest("rotating every phase by its ratio is a time shift of the waveform");
        {
            // The claim the rule exists to make, asserted directly rather than inferred from the
            // arithmetic that implements it: a waveform whose phases have all been rotated by delta
            // is the same waveform sampled delta of a cycle further along. No constant per-harmonic
            // offset satisfies this for more than one partial.
            //
            // A perfectly harmonic series, because WaveformReconstruction puts harmonic e in bin
            // e + 1 and so has no way to represent a non-integer ratio. The rule is the same either
            // way; this is simply the only series the reconstruction can draw.
            WaveformReconstruction::HarmonicArray volumes {}, phases {}, rotated {};

            constexpr int partials = 16;
            constexpr float delta = 0.25f;

            for (int e = 0; e < partials; ++e)
            {
                const float ratio = (float) (e + 1);

                volumes[(size_t) e] = 1.0f / ratio;
                phases[(size_t) e]  = drawnPhase(e);
                rotated[(size_t) e] = OvertoneEngine::rotatedPhaseCycles(phases[(size_t) e], ratio,
                                                                         delta);
            }

            auto original = std::make_unique<WaveformReconstruction::Cycle>();
            auto shifted  = std::make_unique<WaveformReconstruction::Cycle>();

            WaveformReconstruction::reconstruct(volumes, phases, partials, *original);
            WaveformReconstruction::reconstruct(volumes, rotated, partials, *shifted);

            const float peak = WaveformReconstruction::peakOf(*original);
            expect(peak > 0.0f, "the fixture waveform was silent");

            // Positive rotation ADVANCES the waveform, so the rotated cycle at n is the original at
            // n + delta cycles. The direction is the reconstruction's own sine convention and is not
            // what is being claimed here -- the claim is that ONE waveform moved, rather than each
            // partial moving independently.
            constexpr int offset = (int) (delta * (float) WaveformReconstruction::cycleSamples);

            float worst = 0.0f;
            int worstAt = 0;

            for (int n = 0; n < WaveformReconstruction::cycleSamples; ++n)
            {
                const int source = (n + offset) % WaveformReconstruction::cycleSamples;
                const float error = std::abs((*shifted)[(size_t) n] - (*original)[(size_t) source]);

                if (error > worst)
                {
                    worst = error;
                    worstAt = n;
                }
            }

            expect(worst <= 1.0e-4f * peak,
                   "sample " + juce::String(worstAt) + " is off by " + juce::String(worst)
                       + ", so the rotation did not shift the waveform in time");

            // And the cycle actually moved. Without this a rule that did nothing at all would pass
            // the comparison above for any waveform whose period divides the offset.
            float displacement = 0.0f;

            for (int n = 0; n < WaveformReconstruction::cycleSamples; ++n)
                displacement = juce::jmax(displacement,
                                          std::abs((*shifted)[(size_t) n] - (*original)[(size_t) n]));

            expect(displacement > 0.1f * peak, "the rotation left the waveform exactly where it was");
        }

        beginTest("harmonic count truncates by zeroing volume, from the count upwards");
        {
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 0, 64), 0.8f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 63, 64), 0.8f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 64, 64), 0.0f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 511, 64), 0.0f);

            // The two ends of the range. One keeps the fundamental alone; the maximum keeps
            // everything, which is the default and has to be an exact copy.
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 0, 1), 0.8f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 1, 1), 0.0f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, Constants::harmonicAmount - 1,
                                                              Constants::harmonicAmount), 0.8f);
        }

        beginTest("the randomization roll is symmetric around zero and vanishes at zero depth");
        {
            // Exactly 0 at zero depth, for every draw -- so a note starts exactly on the phase
            // setting rather than very near it, and a null-test baseline stays reproducible.
            expectEquals(OvertoneEngine::phaseRollCycles(0.0f, 0.0f), 0.0f);
            expectEquals(OvertoneEngine::phaseRollCycles(0.5f, 0.0f), 0.0f);
            expectEquals(OvertoneEngine::phaseRollCycles(1.0f, 0.0f), 0.0f);

            // Symmetric, which is the claim that matters musically: raising the depth widens the
            // spread without dragging the average start point off the phase setting.
            expectEquals(OvertoneEngine::phaseRollCycles(0.5f, 100.0f), 0.0f);
            expectEquals(OvertoneEngine::phaseRollCycles(0.0f, 100.0f), -0.5f);
            expectEquals(OvertoneEngine::phaseRollCycles(1.0f, 100.0f), 0.5f);

            // Half the depth is half the width, both ways.
            expectEquals(OvertoneEngine::phaseRollCycles(0.0f, 50.0f), -0.25f);
            expectEquals(OvertoneEngine::phaseRollCycles(1.0f, 50.0f), 0.25f);
        }

        beginTest("the phase parameter reaches the sound of a new note");
        {
            // One harmonic, so the whole output is one sine and half a cycle of offset is exactly a
            // sign flip. With every harmonic sounding the same offset rotates the waveform without
            // negating it -- equally true, and far harder to assert on.
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);

            juce::AudioBuffer<float> upright, inverted;

            poseParameter(processor, ParameterConfigs::basicsPhaseID, 0.0f);
            renderOneNote(processor, upright);
            expect(peak(upright) > 0.0f, "The single-harmonic note rendered silence");

            poseParameter(processor, ParameterConfigs::basicsPhaseID, 180.0f);
            renderOneNote(processor, inverted);

            expect(matches(inverted, upright, -1.0f),
                   "Half a cycle of phase offset did not invert a single-harmonic note");
        }

        beginTest("a bypassed insert renders exactly what an empty block renders");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.0f);
            curve.movePoint(1, 1.0f, 1.0f);
            curve.writeTo(domainState, domainState.resolve(DomainStateConfigs::insertCurveID(0)));

            poseParameter(processor, ParameterConfigs::insertDepthVolumeID(0), ParameterConfigs::insertDepthVolumeMax);

            juce::AudioBuffer<float> empty, live, bypassed;

            renderOneNote(processor, empty);

            HarmonicChainState chain(domainState, processor.getParameterRegistry());
            chain.place(0, (int) HarmonicInsertTypeInfo::Type::Remap);

            renderOneNote(processor, live);
            expect(! matches(live, empty, 1.0f), "The live insert changed nothing, so this case proves nothing");

            chain.setBypassed(0, true);

            renderOneNote(processor, bypassed);
            expect(matches(bypassed, empty, 1.0f), "A bypassed insert still reached the sound");
        }

        beginTest("a per-voice response reaches the voices and is computed only when an input moved");
        {
            AddictiveAudioProcessor processor;
            VoiceStage stage(processor);

            juce::AudioBuffer<float> plain, halved, scratch;

            {
                TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(), processor.getModulationRouter());
                prepare(engine);
                render(engine, plain, midiWith({ noteOn(60) }));
            }

            stage.insertInto(processor, 0).gain = 0.5f;
            stage.prepare();
            render(stage.rig, halved, midiWith({ noteOn(60) }));

            expect(matches(halved, plain, 0.5f), "The gain did not reach the voice");
            expect(stage.voice->cookCalls == 0, "A per-voice insert ran in the shared cook");

            const int calls = stage.voice->voiceCalls;

            render(stage.rig, scratch, {});
            render(stage.rig, scratch, {});

            expectEquals(stage.voice->voiceCalls, calls, "An unchanged chunk computed a response");
        }

        beginTest("two voices at different pitches each get their own response");
        {
            AddictiveAudioProcessor processor;
            VoiceStage stage(processor);

            stage.insertInto(processor, 0);
            stage.prepare();

            juce::AudioBuffer<float> block;

            render(stage.rig, block, midiWith({ noteOn(48), noteOn(72) }));

            expectWithinAbsoluteError(stage.voice->lowestNote, 48.0, 0.001);
            expectWithinAbsoluteError(stage.voice->highestNote, 72.0, 0.001);
        }

        beginTest("a ratio remap ahead of a per-voice block shows in its Hz, and one after it does not");
        {
            const auto secondHarmonicHz = [](const int position)
            {
                AddictiveAudioProcessor processor;
                VoiceStage stage(processor);

                stage.insertInto(processor, 1);

                stage.rig.getEngine().replaceInsert(0, 1, std::make_unique<StubHarmonicInsert>(2.0f, 0.0f, InsertTargets { false, false, true }));
                stage.chain.place(0, 1);
                poseParameter(processor, ParameterConfigs::insertDepthRatioID(0), ParameterConfigs::insertDepthRatioMax);
                stage.chain.moveBlockToPosition(0, position);

                stage.prepare();

                juce::AudioBuffer<float> block;

                render(stage.rig, block, midiWith({ noteOn(60) }));

                return stage.voice->secondHarmonicHz;
            };

            const double c4 = 440.0 * std::pow(2.0, -9.0 / 12.0);

            expectWithinAbsoluteError(secondHarmonicHz(0), c4 * 4.0, 0.01);
            expectWithinAbsoluteError(secondHarmonicHz(1), c4 * 2.0, 0.01);
        }

        beginTest("a response's phase reaches a voice, and a moved phase reaches a sounding one");
        {
            // One harmonic, so half a cycle is exactly a sign flip.
            AddictiveAudioProcessor processor;
            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);

            juce::AudioBuffer<float> upright, inverted, moved;

            renderOneNote(processor, upright);

            VoiceStage stage(processor);

            auto& voice = stage.insertInto(processor, 0);
            voice.phase = 0.5f;
            stage.prepare();

            render(stage.rig, inverted, midiWith({ noteOn(60) }));

            expect(matches(inverted, upright, -1.0f), "Half a cycle of response phase did not invert the note");

            // A depth moving is what a voice reads, so this block recomputes with the new phase.
            voice.phase = 0.0f;
            const float before = inverted.getSample(0, blockSize - 1);
            poseParameter(processor, ParameterConfigs::insertDepthVolumeID(0), ParameterConfigs::insertDepthVolumeMax * 0.5f);

            render(stage.rig, moved, {});

            expect(std::abs(moved.getSample(0, 0) - before) > 0.01f, "A moved phase never reached the sounding voice");
        }

        beginTest("a response's onset delays a note start");
        {
            AddictiveAudioProcessor processor;
            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);

            VoiceStage stage(processor);

            stage.insertInto(processor, 0).onset = 2.0f;
            stage.prepare();

            juce::AudioBuffer<float> block;

            render(stage.rig, block, midiWith({ noteOn(60) }));

            // Two cycles of C4 is about 337 samples, of a 512-sample block.
            expect(block.getMagnitude(0, 300) == 0.0f, "The onset did not delay the note");
            expect(block.getMagnitude(345, 100) > 0.0f, "The note never started");

            // A larger onset reaching a sounding note must not silence it.
            stage.voice->onset = 1000.0f;
            poseParameter(processor, ParameterConfigs::insertDepthVolumeID(0), ParameterConfigs::insertDepthVolumeMax * 0.5f);

            render(stage.rig, block, {});

            expect(block.getMagnitude(0, blockSize) > 0.0f, "An onset reached a sounding note");
        }

        beginTest("with no randomization two identical note-ons sound identical");
        {
            // The determinism the null tests depend on. It is also what makes the next case's
            // difference attributable to the roll rather than to anything else in a note's start.
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsRandomizeID, 0.0f);

            juce::AudioBuffer<float> first, second;
            renderTwoSuccessiveNotes(processor, first, second);

            expect(peak(first) > 0.0f, "The note rendered silence");
            expect(matches(second, first, 1.0f),
                   "Two note-ons at zero randomization did not sound identical");
        }

        beginTest("randomization makes two identical note-ons sound different");
        {
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsRandomizeID, 100.0f);

            juce::AudioBuffer<float> first, second;
            renderTwoSuccessiveNotes(processor, first, second);

            expect(peak(first) > 0.0f, "The note rendered silence");
            expect(! matches(second, first, 1.0f),
                   "Full randomization left two note-ons identical");
        }

        beginTest("turning the randomize depth moves a sounding note");
        {
            // A note still ROLLS once, at note-on -- re-rolling per block would scramble a sounding
            // voice continuously. What changed on 2026-09-06 is that the note keeps its raw draw, so
            // the roll can be re-derived at the depth the knob currently reads. Storing only the
            // scaled roll froze the depth at whatever it was when the note started, which made the
            // control dead for anything already sounding.
            //
            // This is the case that fails if randomizePercent is left out of ChainInputs: without it
            // nothing marks the cook dirty, so nothing is ever pushed.
            AddictiveAudioProcessor processor;

            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
            TestVoiceRig reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                processor.getModulationRouter());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;

            render(engine, engineBlock, midiWith({ noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            // The reference's next block is rendered BEFORE the change and the engine's after it, so
            // the two differ only if the change reached the engine.
            render(reference, referenceBlock, {});
            poseParameter(processor, ParameterConfigs::basicsRandomizeID, 100.0f);
            render(engine, engineBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(! matches(engineBlock, referenceBlock, 1.0f),
                   "Raising randomization left a note that had already rolled untouched");
        }

        beginTest("moving harmonic count reaches a note already sounding");
        {
            // The other half of the same mechanism, and the one that proves a re-cook is pushed
            // into sounding voices at all: a volume change is audible on the very next sample,
            // where a phase change on a running harmonic deliberately is not.
            AddictiveAudioProcessor processor;

            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
            TestVoiceRig reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                processor.getModulationRouter());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;

            render(engine, engineBlock, midiWith({ noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            render(reference, referenceBlock, {});
            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);
            render(engine, engineBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(! matches(engineBlock, referenceBlock, 1.0f),
                   "Cutting the harmonic count left a sounding note unchanged");
        }

        beginTest("a depth is a percentage on the outside and a fraction on the inside");
        {
            const auto depths = OvertoneEngine::insertDepthsFrom(100.0f, 50.0f, 0.0f, { true, true, true });

            expectEquals(depths.volume, 1.0f);
            expectEquals(depths.phase, 0.5f);
            expectEquals(depths.ratio, 0.0f);
        }

        beginTest("a disengaged target's depth reaches the chain as exactly zero");
        {
            // Exactly zero rather than nearly zero, because the walk's skip is an equality test: a
            // block with all three targets off has to be indistinguishable from a block at zero
            // depth, or switching everything off would still run the effect.
            const auto off = OvertoneEngine::insertDepthsFrom(100.0f, 100.0f, 100.0f, { false, false, false });

            expectEquals(off.volume, 0.0f);
            expectEquals(off.phase, 0.0f);
            expectEquals(off.ratio, 0.0f);
            expect(off.areAllZero(), "a fully disengaged block would still have been run");

            // One lane at a time, so a mask that switched the wrong target off is visible.
            const auto phaseOnly = OvertoneEngine::insertDepthsFrom(80.0f, 60.0f, 40.0f, { false, true, false });

            expectEquals(phaseOnly.volume, 0.0f);
            expectEquals(phaseOnly.phase, 0.6f);
            expectEquals(phaseOnly.ratio, 0.0f);
        }

        beginTest("an empty chain cooks exactly what the locked slot alone would");
        {
            // The identity case, and the one that keeps every recorded null baseline valid: with no
            // effect placed anywhere, the cook has to be the same arithmetic on the same values in
            // the same order that it was before a chain existed. Bit-identical, not close.
            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, emptyChain(), identityOrder(), 0.25f, 64);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
            {
                expectEquals(cooked.volumes[h],
                             OvertoneEngine::cookedHarmonicVolume(drawnVolume(h), h, 64),
                             "harmonic " + juce::String(h) + "'s volume moved with no effect placed");
                // Rotated by the locked slot's offset scaled by this harmonic's own ratio, which
                // IS what the locked slot alone does -- the identity being claimed is "no insert
                // ran", not "no phase moved".
                expectEquals(cooked.phases[h],
                             OvertoneEngine::rotatedPhaseCycles(drawnPhase(h), drawnRatio(h), 0.25f),
                             "harmonic " + juce::String(h) + "'s phase moved with no effect placed");
                expectEquals(cooked.ratios[h], drawnRatio(h),
                             "harmonic " + juce::String(h) + "'s ratio moved with no effect placed");
            }
        }

        beginTest("the locked slot's phase reaches every harmonic proportionally");
        {
            // The locked slot's offset is a rotation of the whole waveform, so what each harmonic
            // receives is the offset scaled by ITS OWN final ratio -- final, because the locked slot
            // runs after every insert, which is what makes a rotation correct after a ratio remap
            // rather than merely plausible.
            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, emptyChain(), identityOrder(), 0.25f,
                                     Constants::harmonicAmount);

            // Harmonic 0 by hand: phase 0, ratio 1.25, so a quarter-cycle rotation advances it by
            // 0.3125 of its own cycle.
            expectWithinAbsoluteError(cooked.phases[0], 0.3125f, 1.0e-6f);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
            {
                // The rule restated rather than re-invoked, so a wrong rule in the engine cannot
                // agree with a wrong rule here.
                const float advanced = drawnPhase(h) + 0.25f * drawnRatio(h);
                const float expected = advanced - std::floor(advanced);

                expectWithinAbsoluteError(cooked.phases[h], expected, 1.0e-5f,
                                          "harmonic " + juce::String(h) + " did not rotate with its ratio");
            }

            // And the constant offset that came before is visibly not what happened, so the loop
            // above is asserting the new rule rather than passing against either.
            expect(std::abs(cooked.phases[3] - OvertoneEngine::wrappedPhaseCycles(drawnPhase(3) + 0.25f))
                       > 1.0e-3f,
                   "a constant per-harmonic offset would have produced the same array");
        }

        beginTest("a phase offset of zero leaves the array bit-identical");
        {
            // The baseline-preservation claim, asserted rather than assumed: at the default phase
            // and with no randomization the cook has to be a pure copy, or every recorded null
            // baseline moves for nothing.
            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, emptyChain(), identityOrder(), 0.0f,
                                     Constants::harmonicAmount);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
                expectEquals(cooked.phases[h], drawnPhase(h),
                             "harmonic " + juce::String(h) + "'s phase moved at zero offset");
        }

        beginTest("a block whose depths are all zero is skipped, whatever the effect does");
        {
            // The stub ignores its depths entirely, so anything reaching it at all is visible. That
            // is the point: the skip belongs to the walk, and an effect that faded itself out would
            // hide a walk that had stopped skipping.
            const StubHarmonicInsert stub(2.0f, 0.5f);

            auto blocks = emptyChain();
            blocks[0].insert = &stub;

            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, blocks, identityOrder(), 0.0f, Constants::harmonicAmount);

            expectEquals(cooked.ratios[3], drawnRatio(3), "a zero-depth block still ran");

            // And the same block at a non-zero depth does run, so the case above is a skip rather
            // than a stub that never worked.
            blocks[0].depths.ratio = 1.0f;

            auto engaged = cookedFrom(arrays, blocks, identityOrder(), 0.0f, Constants::harmonicAmount);

            expectEquals(engaged.ratios[3], drawnRatio(3) * 2.0f + 0.5f, "a raised depth did not run");
        }

        beginTest("two blocks apply in the ORDER LIST's order, not in block order");
        {
            // Multiply-then-add does not commute, which is the only reason this case can tell the
            // two apart: with a commuting effect a walk that ignored the order list entirely would
            // pass. Block 0 doubles, block 1 triples, and both add their own offset.
            const StubHarmonicInsert first(2.0f, 1.0f);
            const StubHarmonicInsert second(3.0f, 0.0f);

            auto blocks = emptyChain();
            blocks[0].insert = &first;
            blocks[0].depths.ratio = 1.0f;
            blocks[1].insert = &second;
            blocks[1].depths.ratio = 1.0f;

            auto arrays = drawnArrays();

            const auto inBlockOrder = cookedFrom(arrays, blocks, identityOrder(), 0.0f,
                                                 Constants::harmonicAmount);

            // 1 processed first, then 0: the order list is read by POSITION, and it names blocks.
            std::array<int, ParameterConfigs::insertBlockCount> reversed { 1, 0, 2, 3, 4 };

            const auto inListOrder = cookedFrom(arrays, blocks, reversed, 0.0f,
                                                Constants::harmonicAmount);

            expectEquals(inBlockOrder.ratios[3], (drawnRatio(3) * 2.0f + 1.0f) * 3.0f);
            expectEquals(inListOrder.ratios[3], drawnRatio(3) * 3.0f * 2.0f + 1.0f);
            expect(inBlockOrder.ratios[3] != inListOrder.ratios[3],
                   "the two orders were indistinguishable, so this case proves nothing");
        }

        beginTest("the locked slot's phase offset applies AFTER every insert");
        {
            // The stub overwrites the phase array outright (scale 0, then add), so the two possible
            // orders are trivially distinguishable: run last, the locked slot's offset survives on
            // top of the stub's value; run first, the stub would have erased it.
            const StubHarmonicInsert overwritesPhase(0.0f, 0.1f);

            auto blocks = emptyChain();
            blocks[0].insert = &overwritesPhase;
            blocks[0].depths.phase = 1.0f;

            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, blocks, identityOrder(), 0.25f, Constants::harmonicAmount);

            // 0.1 from the stub, rotated by a quarter cycle scaled by the FINAL ratio -- which the
            // stub also overwrote, to 0.1, since it writes all three arrays by default. That makes
            // this case say something it did not say before: the rotation reads the ratio the chain
            // ended on, not the one it started with, which is what makes a rotation correct after a
            // ratio remap rather than merely plausible.
            expectWithinAbsoluteError(cooked.phases[7], 0.1f + 0.25f * 0.1f, 1.0e-6f);
        }

        beginTest("the locked slot's harmonic count truncates AFTER every insert");
        {
            // An insert that raises a harmonic above the count must still be silenced by it. Run
            // first, the count would truncate values the insert then wrote straight back over.
            const StubHarmonicInsert raisesEveryVolume(0.0f, 0.8f);

            auto blocks = emptyChain();
            blocks[0].insert = &raisesEveryVolume;
            blocks[0].depths.volume = 1.0f;

            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, blocks, identityOrder(), 0.0f, 10);

            expectWithinAbsoluteError(cooked.volumes[3], 0.8f, 1.0e-6f, "an insert below the count was silenced");
            expectEquals(cooked.volumes[100], 0.0f, "an insert above the count survived truncation");
        }

        beginTest("a corrupt order list cannot make the walk read outside the chain");
        {
            // The permutation invariant lives in the code that writes the order list, and a preset
            // written by another build is not obliged to respect it. An out-of-range entry has to be
            // skipped rather than indexed.
            const StubHarmonicInsert stub(2.0f, 0.0f);

            auto blocks = emptyChain();
            blocks[0].insert = &stub;
            blocks[0].depths.ratio = 1.0f;

            std::array<int, ParameterConfigs::insertBlockCount> corrupt { -1, 99, 0, 3, 4 };

            auto arrays = drawnArrays();
            auto cooked = cookedFrom(arrays, blocks, corrupt, 0.0f, Constants::harmonicAmount);

            // The two bad entries are skipped and the three real ones still run, so the occupied
            // block applies exactly once. The assertion that matters is that nothing read out of
            // range on the way there.
            expectEquals(cooked.ratios[3], drawnRatio(3) * 2.0f);
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    /**
        The three harmonic arrays as the chain receives them, holding deliberately awkward values.

        Not the shipping defaults: a saw's volumes fall off, its phases alternate between two values
        and its ratios are whole numbers, so an off-by-one or a swapped pair of arrays could survive
        against them. These three formulas share no value at any index.
    */
    struct DrawnArrays
    {
        std::array<float, Constants::harmonicAmount> volumes {};
        std::array<float, Constants::harmonicAmount> phases {};
        std::array<float, Constants::harmonicAmount> ratios {};
    };

    /** Harmonic `h`'s drawn volume in the fixture. */
    static float drawnVolume(const int h) { return 0.1f + (float) (h % 7) * 0.03f; }

    /** Harmonic `h`'s drawn phase in the fixture. */
    static float drawnPhase(const int h) { return (float) (h % 11) * 0.07f; }

    /** Harmonic `h`'s drawn ratio in the fixture. */
    static float drawnRatio(const int h) { return (float) (h + 1) + 0.25f; }

    /** The fixture arrays, freshly built. */
    static DrawnArrays drawnArrays()
    {
        DrawnArrays arrays;

        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            arrays.volumes[h] = drawnVolume(h);
            arrays.phases[h]  = drawnPhase(h);
            arrays.ratios[h]  = drawnRatio(h);
        }

        return arrays;
    }

    /** Five blocks with nothing in them and every depth at zero. */
    static std::array<InsertSlot, ParameterConfigs::insertBlockCount> emptyChain()
    {
        return {};
    }

    /** One rig with a chain, into which a case drops a StubVoiceInsert before preparing. */
    struct VoiceStage
    {
        /** `processor` must outlive this. */
        explicit VoiceStage(AddictiveAudioProcessor& processor)
            : rig(processor.getParameterRegistry(), processor.getDomainStateRegistry(), processor.getModulationRouter()),
              chain(processor.getDomainStateRegistry(), processor.getParameterRegistry())
        {
        }

        /** Runs a StubVoiceInsert in `block`, at full volume depth, and returns it. */
        StubVoiceInsert& insertInto(AddictiveAudioProcessor& processor, const int block)
        {
            auto insert = std::make_unique<StubVoiceInsert>();
            voice = insert.get();

            rig.getEngine().replaceInsert(block, 1, std::move(insert));
            chain.place(block, 1);
            poseParameter(processor, ParameterConfigs::insertDepthVolumeID(block), ParameterConfigs::insertDepthVolumeMax);

            return *voice;
        }

        /** Prepares the rig, which cooks the chain. */
        void prepare()
        {
            rig.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
        }

        TestVoiceRig rig;
        HarmonicChainState chain;
        StubVoiceInsert* voice = nullptr;
    };

    /** The order list a fresh chain holds: block b at position b. */
    static std::array<int, ParameterConfigs::insertBlockCount> identityOrder()
    {
        return { 0, 1, 2, 3, 4 };
    }

    /**
        Runs the cook over a COPY of `drawn`, so one fixture can feed several orderings.

        @param drawn         the arrays as drawn; never modified.
        @param blocks        the five insert blocks.
        @param order         block indices in processing order.
        @param phaseOffset   the locked slot's phase offset, in cycles.
        @param harmonicCount the locked slot's harmonic count.
    */
    static DrawnArrays cookedFrom(const DrawnArrays& drawn,
                                  const std::array<InsertSlot, ParameterConfigs::insertBlockCount>& blocks,
                                  const std::array<int, ParameterConfigs::insertBlockCount>& order,
                                  const float phaseOffset,
                                  const int harmonicCount)
    {
        DrawnArrays working = drawn;
        std::array<float, Constants::harmonicAmount> onsetCycles {};
        CookedArrays arrays { working.volumes, working.phases, working.ratios, onsetCycles };

        OvertoneEngine::cookHarmonicArrays(arrays, blocks, order, phaseOffset, harmonicCount);

        return working;
    }

    static void prepare(TestVoiceRig& engine)
    {
        engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
    }

    /**
        Renders one block containing a single note-on, on a freshly prepared engine.

        A new engine per call rather than a shared one, because what most cases here are about is
        what a note START does -- so each has to begin from the same state, including the same
        seeded random sequence.
    */
    static void renderOneNote(AddictiveAudioProcessor& processor, juce::AudioBuffer<float>& block)
    {
        TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
        prepare(engine);
        render(engine, block, midiWith({ noteOn(60) }));
    }

    /**
        Renders two note-ons on ONE engine, the second only once the first has fully released.

        One engine rather than two, which is what makes the comparison mean anything: the engine
        seeds its random generator when it is prepared, so two freshly prepared engines draw the
        same first value and would agree however randomization was set. Successive notes on one
        engine are the case a player actually produces.
    */
    static void renderTwoSuccessiveNotes(AddictiveAudioProcessor& processor,
                                         juce::AudioBuffer<float>& first,
                                         juce::AudioBuffer<float>& second)
    {
        TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
        prepare(engine);

        juce::AudioBuffer<float> scratch;

        render(engine, first, midiWith({ noteOn(60) }));
        render(engine, scratch, midiWith({ noteOff(60) }));
        renderBlocks(engine, releaseBlocks());
        render(engine, second, midiWith({ noteOn(60) }));
    }

    /**
        Blocks needed for a default-length release to finish, plus a margin.

        Derived from the parameter rather than hardcoded, so lengthening the default release does not
        silently turn the second note above into one stacked on the first's tail.
    */
    static int releaseBlocks()
    {
        const double samples = ParameterConfigs::ampEnvReleaseDefaultMs * sampleRate / 1000.0;
        return (int) std::ceil(samples / (double) blockSize) + 2;
    }

    /** Renders `count` empty blocks, discarding them. For running a release out. */
    static void renderBlocks(TestVoiceRig& engine, int count)
    {
        juce::AudioBuffer<float> scratch;

        for (int i = 0; i < count; ++i)
            render(engine, scratch, {});
    }

    /** Sets a parameter the way a host would, so the value goes through its own range and step. */
    static void poseParameter(AddictiveAudioProcessor& processor, const juce::String& id, float value)
    {
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
        auto* parameter = apvts.getParameter(id);

        jassert(parameter != nullptr);

        const auto& range = parameter->getNormalisableRange();
        parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
    }

    static juce::MidiMessage noteOn(int noteNumber)
    {
        return juce::MidiMessage::noteOn(1, noteNumber, 1.0f);
    }

    static juce::MidiMessage noteOff(int noteNumber)
    {
        return juce::MidiMessage::noteOff(1, noteNumber);
    }

    /** Every message at sample 0, in the order given -- MidiBuffer keeps insertion order there. */
    static juce::MidiBuffer midiWith(std::initializer_list<juce::MidiMessage> messages)
    {
        juce::MidiBuffer buffer;

        for (const auto& message : messages)
            buffer.addEvent(message, 0);

        return buffer;
    }

    /** Renders one block into `block`, sizing and clearing it first. `midi` is that block's input. */
    static void render(TestVoiceRig& engine, juce::AudioBuffer<float>& block, juce::MidiBuffer midi)
    {
        block.setSize(1, blockSize, false, false, true);
        block.clear();
        engine.render(block, midi);
    }

    static float peak(const juce::AudioBuffer<float>& block)
    {
        return block.getMagnitude(0, block.getNumSamples());
    }

    /**
        Whether `block` is `scale` times `expected`, sample for sample.

        The tolerance is wider than the expected error on purpose. A negation is the one comparison
        here that is not exact even in principle: seeding a recurrence half a cycle along goes
        through sin(pi + x) rather than -sin(x), and those agree to within rounding rather than bit
        for bit.
    */
    static bool matches(const juce::AudioBuffer<float>& block,
                        const juce::AudioBuffer<float>& expected,
                        float scale)
    {
        const auto* actualSamples = block.getReadPointer(0);
        const auto* expectedSamples = expected.getReadPointer(0);

        for (int sample = 0; sample < block.getNumSamples(); ++sample)
        {
            const float target = expectedSamples[sample] * scale;

            if (std::abs(actualSamples[sample] - target) > 1.0e-4f * std::max(1.0f, std::abs(target)))
                return false;
        }

        return true;
    }
};

static OvertoneCookTests overtoneCookTests;
