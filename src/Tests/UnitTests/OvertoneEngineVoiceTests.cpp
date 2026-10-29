/*
  ==============================================================================

    OvertoneEngineVoiceTests.cpp
    Created: 20 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "PluginProcessor.h"
#include "Tests/FixedModulationSource.h"

//==============================================================================

/**
    Holds noteOff() to releasing exactly one voice, and holds the voice lifetime to what it became
    when the anchor envelope arrived.

    Until 2026-08-20 noteOff() cleared isActive on every slot whose midiNote matched, while
    noteOn() never checked whether a pitch was already sounding. Two overlapping note-ons on one
    pitch -- trivially drawn in a piano roll and entirely legal MIDI -- therefore left two voices
    sounding, and the first note-off silenced both.

    **Rewritten 2026-08-23, when note-off stopped meaning "stop".** A voice now sounds from note-on
    until its envelope reaches Idle, so a note-off only begins a release and the slot stays busy for
    the whole tail. Every case that previously asserted silence immediately after a note-off now has
    to render the release out first. That is not a weakening: it added the isHeld distinction, which
    is what stops a second note-off landing on a voice that is merely still ringing out.

    This is the only possible guard on any of it. Ableton, the DAW used for manual testing here,
    does not send a second note-on for a pitch without an intervening note-off, so neither the
    original defect nor a regression of it is reachable by hands-on play.

    Everything is driven through processBlock() with a constructed juce::MidiBuffer rather than by
    calling noteOn()/noteOff() directly, because the dispatch inside processBlock() is the path a
    host actually takes -- and because processBlock() is what refreshes the envelope settings, so
    calling the methods alone would render with stale ones.

    How the voice count is observed: the engine exposes no voice inspection, so each case renders a
    reference engine in lockstep with the engine under test and compares the two outputs sample by
    sample. Voices started at the same sample on the same pitch are identical to each other -- same
    parameter snapshot, same retune, same recurrence, and now the same envelope -- so N sounding
    voices produce exactly N times the reference. "Neither released", "one released" and "both
    released" are therefore distinguishable as scale factors of 2, 1 and 0, with no test-only
    accessor added to the engine.
*/
class OvertoneEngineVoiceTests : public juce::UnitTest
{
public:
    OvertoneEngineVoiceTests() : juce::UnitTest("OvertoneEngine voice allocation", "Generate") {}

    void runTest() override
    {
        beginTest("a Phase Cycles onset lasts its cycles at the harmonic's own frequency");
        {
            expectEquals(OvertoneEngine::onsetSamplesFor(2.5f, 100.0, 48000.0), 1200);
            expectEquals(OvertoneEngine::onsetSamplesFor(0.0f, 100.0, 48000.0), 0);
            expectEquals(OvertoneEngine::onsetSamplesFor(2.5f, 0.0, 48000.0), 0);
            expectEquals(OvertoneEngine::onsetSamplesFor(2.5f, -5.0, 48000.0), 0);
        }

        beginTest("a phase change is audible within one held note");
        {
            // retuneHarmonics() leaves a RUNNING harmonic's oscillator state alone so that a retune
            // never jumps, which is exactly what made a pushed phase inaudible. Phase now opts into
            // that jump through a flag: the discontinuity is deliberate, and a threshold and a
            // per-block slew were both considered and rejected.
            //
            // Two engines rather than one, because the randomization generator is seeded in
            // prepareToPlay() -- so both have to start from the same state and be driven with the
            // same note for their outputs to be comparable at all.
            AddictiveAudioProcessor processor;

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;

            render(engine, engineBlock, midiWith({ noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            // The reference's second block is rendered BEFORE the change and the engine's after it,
            // so the two differ only if the change reached the engine.
            render(reference, referenceBlock, {});
            poseParameter(processor, ParameterConfigs::basicsPhaseID, 90.0f);
            render(engine, engineBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(! matches(engineBlock, referenceBlock, 1.0f),
                   "Moving the phase control left a sounding note unchanged");
        }

        beginTest("a pitch change does not reseed phases");
        {
            // A pitch change must not jump the output. One harmonic, so "continuous" has an exact
            // meaning: the step across the block boundary is no larger than the steps the sine
            // takes inside the block. Measured, the boundary step is 0.006 against 0.025 within,
            // and breaking the running-harmonic branch's amplitude-and-phase reconstruction takes
            // it to 1.25 -- so the case is a real guard on that path.
            //
            // What it does NOT guard, stated because the difference is easy to assume away: the
            // reseed flag. Making the reseed unconditional leaves this case bit-identical, because
            // with note.phases unchanged the reseed lands exactly where the recurrence already was.
            // The flag decides when a jump is WANTED; it is not what prevents an unwanted one.
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);
            poseParameter(processor, ParameterConfigs::basicsPhaseID, 90.0f);

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(engine);

            juce::AudioBuffer<float> first, second;

            render(engine, first, midiWith({ noteOn(60) }));
            poseParameter(processor, ParameterConfigs::centID, 40.0f);
            render(engine, second, {});

            expect(peak(first) > 0.0f, "The single-harmonic note rendered silence");
            expect(boundaryStep(first, second) <= largestStepWithin(first) * 4.0f,
                   "A pitch change jumped the output: " + juce::String(boundaryStep(first, second))
                       + " across the boundary against " + juce::String(largestStepWithin(first))
                       + " within the block");
        }

        beginTest("the reseed flag is cleared");
        {
            // Two consecutive retunes after one push must not both reseed, so the flag has to be
            // cleared by the retune that consumed it. The second retune here is driven by a pitch
            // change, and the boundary after it must stay continuous.
            //
            // Same limit as the case above, and for the same measured reason: a reseed with
            // unchanged phases is indistinguishable from no reseed, so this pins the continuity
            // rather than the clearing. The clearing is asserted by the comment at the assignment
            // and by nothing here -- a gap worth knowing about rather than papering over.
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(engine);

            juce::AudioBuffer<float> first, second, third;

            render(engine, first, midiWith({ noteOn(60) }));

            // The push. This boundary is allowed to jump; it is the control working.
            poseParameter(processor, ParameterConfigs::basicsPhaseID, 90.0f);
            render(engine, second, {});

            poseParameter(processor, ParameterConfigs::centID, 40.0f);
            render(engine, third, {});

            expect(peak(second) > 0.0f, "The single-harmonic note rendered silence");
            expect(boundaryStep(second, third) <= largestStepWithin(second) * 4.0f,
                   "The reseed flag survived its own retune: " + juce::String(boundaryStep(second, third))
                       + " across the boundary against " + juce::String(largestStepWithin(second))
                       + " within the block");
        }

        beginTest("a note-off begins a release rather than stopping the voice");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(engine);

            juce::AudioBuffer<float> block;
            render(engine, block, midiWith({ noteOn(60) }));
            expect(peak(block) > 0.0f, "A single note-on rendered silence");

            // The behaviour the anchor envelope exists to produce. Before it, this block was
            // silent: the voice stopped mid-cycle at the note-off.
            render(engine, block, midiWith({ noteOff(60) }));
            expect(peak(block) > 0.0f, "The voice stopped at the note-off instead of releasing");

            renderBlocks(engine, releaseBlocks());
            render(engine, block, {});
            expectEquals(peak(block), 0.0f, "The release never finished");
        }

        beginTest("one note-off releases one of two voices stacked on a pitch");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine stacked(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            prepare(stacked);
            prepare(reference);

            // Both note-ons land on the same sample, which is what makes the two stacked voices
            // identical to the reference's single voice rather than merely similar to it.
            juce::AudioBuffer<float> stackedBlock, referenceBlock;
            render(stacked, stackedBlock, midiWith({ noteOn(60), noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            expect(peak(referenceBlock) > 0.0f,
                   "The reference voice rendered silence, so nothing below compares anything");
            expect(matches(stackedBlock, referenceBlock, 2.0f),
                   "Two note-ons on one pitch did not produce two sounding voices");

            // Rendered in lockstep so the surviving voice stays in phase with the reference. The
            // comparison has to wait for the tail: while the released voice is still fading, the
            // sum is somewhere between 1x and 2x and equals neither.
            render(stacked, stackedBlock, midiWith({ noteOff(60) }));
            render(reference, referenceBlock, {});
            renderBlocks(stacked, releaseBlocks());
            renderBlocks(reference, releaseBlocks());

            render(stacked, stackedBlock, {});
            render(reference, referenceBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference voice fell silent on its own");
            expect(matches(stackedBlock, referenceBlock, 1.0f),
                   "One note-off did not leave exactly one voice sounding");

            // The second note-off answers the second note-on. It must find the still-HELD voice,
            // not the one that already released -- the isHeld half of the match.
            render(stacked, stackedBlock, midiWith({ noteOff(60) }));
            renderBlocks(stacked, releaseBlocks());
            render(stacked, stackedBlock, {});
            expectEquals(peak(stackedBlock), 0.0f,
                         "A second note-off left the pitch still sounding");
        }

        beginTest("a note-off for a pitch that is only releasing is a no-op");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;
            render(engine, engineBlock, midiWith({ noteOn(60), noteOn(64) }));
            render(reference, referenceBlock, midiWith({ noteOn(64) }));

            // The case the isHeld flag exists for. 60's slot is still isActive while it releases,
            // so a match on isActive alone would answer this second note-off with the releasing
            // voice -- cutting its tail short, and, worse, consuming a note-off that belonged to
            // nothing. Sent twice on purpose.
            render(engine, engineBlock, midiWith({ noteOff(60) }));
            render(reference, referenceBlock, {});

            render(engine, engineBlock, midiWith({ noteOff(60) }));
            render(reference, referenceBlock, {});

            renderBlocks(engine, releaseBlocks());
            renderBlocks(reference, releaseBlocks());

            render(engine, engineBlock, {});
            render(reference, referenceBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference voice rendered silence");
            expect(matches(engineBlock, referenceBlock, 1.0f),
                   "A note-off for an already-releasing pitch disturbed another sounding voice");
        }

        beginTest("ordinary non-overlapping play is unaffected");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(engine);

            juce::AudioBuffer<float> block;
            render(engine, block, midiWith({ noteOn(60) }));
            expect(peak(block) > 0.0f, "A single note-on rendered silence");

            // A note-off for a pitch that is not sounding must leave the sounding one alone.
            render(engine, block, midiWith({ noteOff(67) }));
            expect(peak(block) > 0.0f, "A note-off on an unrelated pitch silenced the voice");

            render(engine, block, midiWith({ noteOff(60) }));
            renderBlocks(engine, releaseBlocks());
            render(engine, block, {});
            expectEquals(peak(block), 0.0f, "A note-off left its own voice sounding");

            render(engine, block, midiWith({ noteOn(60) }));
            expect(peak(block) > 0.0f, "The pitch could not be retriggered after its note-off");
        }

        beginTest("voice stealing takes a releasing voice before a held one");
        {
            // A two-voice pool, so the third note has to steal and the choice is forced. Sized
            // through prepareToPlay() rather than by playing 32 notes, which would make the same
            // point with an unreadable amount of setup.
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, 2);
            reference.prepareToPlay(sampleRate, blockSize, 2);

            juce::AudioBuffer<float> engineBlock, referenceBlock;

            // 60 is the OLDER voice and stays held; 64 is newer and is released. Age alone would
            // steal 60, which is the audible mistake: the user is still holding that key.
            render(engine, engineBlock, midiWith({ noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            render(engine, engineBlock, midiWith({ noteOn(64) }));
            render(reference, referenceBlock, {});

            render(engine, engineBlock, midiWith({ noteOff(64) }));
            render(reference, referenceBlock, {});

            // The steal. The reference gets 67 at the same sample but never had a 64 to lose, so
            // the two agree exactly if and only if the engine took 64's slot: 60 survived in
            // lockstep and 64 was replaced outright rather than left ringing.
            render(engine, engineBlock, midiWith({ noteOn(67) }));
            render(reference, referenceBlock, midiWith({ noteOn(67) }));

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(matches(engineBlock, referenceBlock, 1.0f),
                   "Stealing took the held voice instead of the releasing one");
        }

        beginTest("a steal is counted for its block only");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, 2);

            juce::AudioBuffer<float> block;

            render(engine, block, midiWith({ noteOn(60), noteOn(64) }));
            expectEquals(engine.getStealCountThisBlock(), 0);

            render(engine, block, midiWith({ noteOn(67) }));
            expectEquals(engine.getStealCountThisBlock(), 1);

            render(engine, block, {});
            expectEquals(engine.getStealCountThisBlock(), 0);
        }

        beginTest("the voice count limits the pool");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            domainState.set(domainState.resolve(DomainStateConfigs::voiceCountID), 0, 2.0f);

            OvertoneEngine engine(processor.getParameterRegistry(), domainState, processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            juce::AudioBuffer<float> block;

            render(engine, block, midiWith({ noteOn(60), noteOn(64) }));
            expectEquals(engine.getStealCountThisBlock(), 0);

            render(engine, block, midiWith({ noteOn(67) }));
            expectEquals(engine.getStealCountThisBlock(), 1);
        }

        beginTest("legato does not steal");
        {
            for (const bool legato : { true, false })
            {
                AddictiveAudioProcessor processor;
                auto& domainState = processor.getDomainStateRegistry();
                domainState.set(domainState.resolve(DomainStateConfigs::voiceCountID), 0, 1.0f);
                domainState.set(domainState.resolve(DomainStateConfigs::legatoID), 0, legato ? 1.0f : 0.0f);

                OvertoneEngine engine(processor.getParameterRegistry(), domainState, processor.getModulationRouter());
                engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

                juce::AudioBuffer<float> block;

                render(engine, block, midiWith({ noteOn(60) }));
                render(engine, block, midiWith({ noteOn(62) }));
                expectEquals(engine.getStealCountThisBlock(), legato ? 0 : 1);
            }
        }

        beginTest("poly legato continues the newest held voice's envelope");
        {
            for (const bool legato : { true, false })
            {
                AddictiveAudioProcessor processor;
                auto& domainState = processor.getDomainStateRegistry();
                domainState.set(domainState.resolve(DomainStateConfigs::voiceCountID), 0, 8.0f);
                domainState.set(domainState.resolve(DomainStateConfigs::legatoID), 0, legato ? 1.0f : 0.0f);

                // A long attack, so a restarted envelope reads visibly below one still climbing.
                auto* attack = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                   .getParameter(ParameterConfigs::ampEnvAttackID);
                attack->setValueNotifyingHost(attack->convertTo0to1(500.0f));

                OvertoneEngine engine(processor.getParameterRegistry(), domainState, processor.getModulationRouter());
                engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

                juce::AudioBuffer<float> block;

                render(engine, block, midiWith({ noteOn(60) }));
                renderBlocks(engine, 3);
                render(engine, block, midiWith({ noteOn(64) }));

                const auto& source = engine.getAmpEnvelopeSource();

                if (legato)
                    expectEquals(source.valueFor(1), source.valueFor(0), "the continued voice restarted its envelope");
                else
                    expect(source.valueFor(1) != source.valueFor(0), "a new voice without legato did not restart");
            }
        }

        beginTest("a released mono key hands over to the held one");
        {
            for (const bool legato : { true, false })
            {
                AddictiveAudioProcessor processor;
                auto& domainState = processor.getDomainStateRegistry();
                domainState.set(domainState.resolve(DomainStateConfigs::voiceCountID), 0, 1.0f);
                domainState.set(domainState.resolve(DomainStateConfigs::legatoID), 0, legato ? 1.0f : 0.0f);

                OvertoneEngine engine(processor.getParameterRegistry(), domainState, processor.getModulationRouter());
                engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

                juce::AudioBuffer<float> block;

                render(engine, block, midiWith({ noteOn(60) }));
                render(engine, block, midiWith({ noteOn(62) }));

                // Legato off retriggers 60, which takes the one slot back; legato on slides it there.
                render(engine, block, midiWith({ noteOff(62) }));
                expectEquals(engine.getStealCountThisBlock(), legato ? 0 : 1);
            }
        }

        beginTest("the output level scales the whole sum, and 0 dB is exactly unity");
        {
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(reference);
            prepare(engine);

            juce::AudioBuffer<float> referenceBlock;
            juce::AudioBuffer<float> engineBlock;

            // The reference is rendered first, at the default, and that default IS 0 dB -- so this
            // block doubles as the unity assertion: whatever the engine produces at 0 dB below has
            // to equal it exactly, not merely closely.
            setVolumeDb(apvts, ParameterConfigs::oscVolumeDefaultDb);
            render(reference, referenceBlock, midiWith({ noteOn(60) }));
            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");

            setVolumeDb(apvts, -6.0f);
            render(engine, engineBlock, midiWith({ noteOn(60) }));

            const float expectedGain = juce::Decibels::decibelsToGain(-6.0f, ParameterConfigs::oscVolumeMinDb);

            expect(matches(engineBlock, referenceBlock, expectedGain),
                   "-6 dB did not scale the output by its linear gain");
        }

        beginTest("the floor is silence, not a very quiet value");
        {
            // The property the range's floor was chosen for: decibelsToGain(db, -60) returns exactly
            // 0 at -60, so the bottom of the fader is silent with no special case anywhere. A value
            // one step above it must still sound, or the test would pass on a broken conversion that
            // simply returned zero.
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(engine);

            juce::AudioBuffer<float> block;

            setVolumeDb(apvts, ParameterConfigs::oscVolumeMinDb + ParameterConfigs::oscVolumeStepDb);
            render(engine, block, midiWith({ noteOn(60) }));
            expect(peak(block) > 0.0f, "One step above the floor was already silent");

            setVolumeDb(apvts, ParameterConfigs::oscVolumeMinDb);
            render(engine, block, {});
            expectEquals(peak(block), 0.0f, "The floor left a residue instead of silence");
        }

        beginTest("the level scales the sum, so two voices stay exactly twice one");
        {
            // What makes applying the gain to the sum legitimate: it is a per-block scalar, not a
            // per-voice one. Two voices at one level must be exactly twice one voice at that level.
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  processor.getModulationRouter());
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
            prepare(reference);
            prepare(engine);

            juce::AudioBuffer<float> referenceBlock;
            juce::AudioBuffer<float> engineBlock;

            setVolumeDb(apvts, -12.0f);

            render(reference, referenceBlock, midiWith({ noteOn(60) }));
            render(engine, engineBlock, midiWith({ noteOn(60), noteOn(60) }));

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(matches(engineBlock, referenceBlock, 2.0f),
                   "Two voices at one level were not twice one voice at that level");
        }

        beginTest("a per-voice modulator on the output level makes two voices render at different levels");
        {
            // The case the whole "move the multiply inside the voice loop" change exists for. While
            // the level was applied to the SUM, two stacked voices were exactly twice one -- which is
            // the case directly above -- and no modulator could have made them differ.
            AddictiveAudioProcessor processor;
            auto& router = processor.getModulationRouter();

            FixedModulationSource perVoice { true };
            router.addSource(ModulationSourceId::Lfo1, perVoice);
            router.prepare(sampleRate);

            // Voice 0 pulled all the way down, voice 1 left where the parameter is. Slots are taken
            // in pool order, so the first of the two stacked note-ons is voice 0.
            perVoice.setValueFor(0, 1.0f);
            perVoice.setValueFor(1, 0.0f);

            // Negative depth, so the modulated voice ends up QUIETER: the level parameter sits at its
            // default, and a positive depth would have most of its travel clamped away above it.
            // Small rather than full, because full depth lands voice 0 on the range's floor -- which
            // is exact silence, and a silent reference makes the comparison below vacuous.
            router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, -0.2f, false);

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                  router);
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                     router);
            prepare(engine);
            prepare(reference);

            // Called by hand because the engine does not drive it -- the processor does, once per
            // block, and a case rendering the engine alone bypasses that. Without it the assignment
            // above would never reach the audio side at all.
            router.beginBlock({});

            juce::AudioBuffer<float> referenceBlock;
            juce::AudioBuffer<float> engineBlock;

            render(reference, referenceBlock, midiWith({ noteOn(60) }));
            render(engine, engineBlock, midiWith({ noteOn(60), noteOn(60) }));

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");

            // The reference's single voice is voice 0, which is the attenuated one, so two stacked
            // voices can no longer be twice it -- the second is at the unmodulated level.
            expect(! matches(engineBlock, referenceBlock, 2.0f),
                   "Two voices still scaled as one level, so the output multiply is not per voice");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    static void prepare(OvertoneEngine& engine)
    {
        engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
    }

    /**
        Blocks needed for a default-length release to finish, plus a margin.

        Derived from the parameter rather than hardcoded, so lengthening the default release does
        not silently turn every "and then it is silent" assertion into a test of the tail's middle.
    */
    static int releaseBlocks()
    {
        const double samples = ParameterConfigs::ampEnvReleaseDefaultMs * sampleRate / 1000.0;
        return (int) std::ceil(samples / (double) blockSize) + 2;
    }

    /**
        Sets the output level, in decibels, the way a host would.

        Through the parameter rather than by writing the tree, so the value goes through the same
        normalise-and-snap the range applies to a real automation write -- which is what the engine
        reads back.
    */
    static void setVolumeDb(juce::AudioProcessorValueTreeState& apvts, float decibels)
    {
        auto* parameter = apvts.getParameter(ParameterConfigs::oscVolumeID);
        jassert(parameter != nullptr);

        const auto& range = parameter->getNormalisableRange();
        parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, decibels)));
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

    /**
        The largest step between neighbouring samples inside `block`.

        The waveform's own slope, measured rather than derived, which is what gives the boundary
        comparison below a scale that moves with the note instead of a hardcoded threshold.
    */
    static float largestStepWithin(const juce::AudioBuffer<float>& block)
    {
        const auto* samples = block.getReadPointer(0);
        float largest = 0.0f;

        for (int sample = 1; sample < block.getNumSamples(); ++sample)
            largest = juce::jmax(largest, std::abs(samples[sample] - samples[sample - 1]));

        return largest;
    }

    /** The step across the join between two consecutively rendered blocks. */
    static float boundaryStep(const juce::AudioBuffer<float>& first,
                              const juce::AudioBuffer<float>& second)
    {
        return std::abs(second.getSample(0, 0) - first.getSample(0, first.getNumSamples() - 1));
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
    static void render(OvertoneEngine& engine,
                       juce::AudioBuffer<float>& block,
                       juce::MidiBuffer midi)
    {
        block.setSize(1, blockSize, false, false, true);
        block.clear();
        engine.processBlock(block, midi);
    }

    /** Renders `count` empty blocks, discarding them. For running a release out. */
    static void renderBlocks(OvertoneEngine& engine, int count)
    {
        juce::AudioBuffer<float> scratch;

        for (int i = 0; i < count; ++i)
            render(engine, scratch, {});
    }

    static float peak(const juce::AudioBuffer<float>& block)
    {
        return block.getMagnitude(0, block.getNumSamples());
    }

    /**
        Whether `block` is `scale` times `expected`, sample for sample.

        The tolerance is far wider than the expected error: voices stacked on one pitch step
        identical recurrences and identical envelopes, and scaling a float by a small integer is
        exact, so a passing comparison is normally exact. The tolerance is only there so the test is
        not hostage to the summation order inside renderSegment().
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

static OvertoneEngineVoiceTests overtoneEngineVoiceTests;
