/*
  ==============================================================================

    OvertoneEngine.h
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <limits>
#include <optional>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateRegistry.h"

#include "Modulation/ModulationRouter.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Core/Analysis/AudioTap.h"
#include "Core/Util/Constants.h"

#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"
#include "Generate/Overtone/Kernels/HarmonicKernels.h"

#include "Generate/VoicePool.h"

//==============================================================================
/**
    One generator's additive DSP over the shared VoicePool: per pool voice, up to
    Constants::harmonicAmount harmonic oscillators, rendered one voice at a time.

    Each harmonic is a two-pole recurrence, y[n] = 2*cos(theta)*y[n-1] - y[n-2], so the
    per-sample cost is one multiply and one subtract with no trigonometry at all. Trig is paid
    only at note-on and at retunes, where a harmonic needs one cos() and two sin() to establish
    its coefficient and its two seed samples. That is the design's entire performance argument,
    and it is why per-sample work must never be added back into renderVoice(). The recurrence
    runs across harmonics in SIMD registers, through the kernel HarmonicKernels::select() picks.

    Call order:
    - prepareToPlay() must run before anything else, after the pool's own prepare().
    - The registry passed to the constructor must outlive this object: the engine holds it by
      reference and caches raw atomic pointers into it.

    Threading and real-time safety:
    - prepareToPlay() allocates and must not be called from the audio thread.
    - startVoice()/moveVoice()/beginBlock()/beginSegment()/renderVoice() allocate nothing, and the
      state is never resized afterwards. Every parameter any of them reads is addressed through a
      pointer resolved in the constructor, so no path reaching the audio thread looks a parameter up
      by name.
    - Nothing here is safe to call concurrently with itself. Parameters are read through
      atomics, but voice state is plain memory.

    Units: frequencies are Hz, angles radians, phases stored as a 0..1 fraction of a cycle and
    converted on use. renderVoice() writes an unnormalised sum -- it grows with harmonic count
    and is not bounded to [-1, 1].

    Gain applies per voice. The anchor amplitude envelope because its stage is per voice, and that
    multiply is this oscillator's output stage rather than a stand-in for somewhere else. The output
    level because a per-voice modulator can read it differently per note. Mute, polarity and the
    clips in applyOutputStage(), because the matrix downstream is per voice.

    Mute silences the OUTPUT, not the voices. Every envelope keeps advancing and every voice
    still retires on schedule while muted, so unmuting resumes what is actually playing rather
    than a frozen snapshot of whatever was sounding when mute engaged -- and a note released
    during a mute does not come back when it ends.

    What is still provisional is the envelope's WIRING, not its position: it is hardwired here
    rather than reaching this point through a router connection.
*/
class OvertoneEngine
{
public:
    /**
        Caches every value this engine ever reads by name: from `registryReference`, the five
        tuning parameters, the output level and the locked slot's three; from
        `domainStateReference`, handles for the output module's mute and polarity and for all
        three harmonic arrays.

        Resolving all of them here is what keeps the audio path free of name lookups. It is valid
        because neither registry can exist without its whole set: each builds it in its own
        member-initialiser list. Asserts if any name fails to resolve, so a typo fails at
        construction rather than as a null dereference on the first note.

        The pool and every reference must outlive this. Does not size the voice state --
        prepareToPlay() does that, and until it runs this object cannot start voices.

        @param generatorIndex which generator this is, 0-based.
    */
    OvertoneEngine(int generatorIndex, VoicePool& voicePool, ParameterRegistry& registryReference,
                   DomainStateRegistry& domainStateReference, ModulationRouter& routerReference);

    /**
        Sizes one harmonic state per pool voice and cooks. Off the audio thread.

        `maxNotes` is the pool's size. `samplesPerBlock` is accepted for signature
        symmetry with JUCE and is unused.

        Also cooks the harmonic arrays for the first time and reseeds the randomization generator,
        so a prepared engine is immediately ready to take a note and two identically prepared
        engines roll identical sequences. Preparing IS the random reset: there is no separate hook.

        Calling it again re-allocates the state and silences everything currently sounding.
        **The tap is not re-allocated** -- it keeps the ring built by the first call and only
        learns the new rate, which is what lets a view read it without being stopped first.
    */
    void prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes);

    /** Swaps the instance `block` runs for occupant `type`, before prepareToPlay(), so a test can run an effect the library does not hold. */
    void replaceInsert(int block, int type, std::unique_ptr<HarmonicInsert> insert);

    /** Resets every voice's harmonic state. Keeps its size. */
    void clear();

    /**
        The generator's output, published for display.

        Read-only to callers: only publishTap() writes it, and a consumer that could push would
        break the tap's single-producer invariant. The reference is valid for this engine's
        lifetime, and reading it is safe from any thread.

        **What it holds is the generator's summed output after the output module** -- mute, level
        and polarity are already applied. It is NOT the plugin's output: those are the same thing
        only until the mixer matrix exists.

        Holds silence until prepareToPlay() has run and a block has been rendered.
    */
    [[nodiscard]] const AudioTap& getOutputTap() const noexcept { return outputTap; }

    /**
        The semitone offset from `notePitch` that a given set of tuning values and scale settings
        produces. Pure: it reads nothing and is safe to call from any thread.

        **The order is the whole contract.** The snap consumes the STEPPED transposition -- the
        octave and semitone controls, plus coarse pitch when `snapConsumesCoarsePitch` says so --
        and cent detune is applied afterwards, on top of the corrected pitch. Snapping the raw MIDI
        note before transposition is the conventional order and defeats the feature: the transpose
        would then happen after the correction and walk straight back out of the scale. Snapping the
        whole tuned total including cents is the other wrong answer -- it silently zeroes the fine
        controls whenever a scale is active, so they keep moving in the UI and change nothing.

        With `snapConsumesCoarsePitch` true (the shipping default) sliding coarse pitch walks the
        scale in steps; with it false, coarse pitch glides freely over the snapped note. Cent is
        never folded in either way, because a detune control's entire purpose is being off-pitch.

        With `scaleChoice.scale` set to Off the result is **bit-identical** to the plain sum of the
        four tuning contributions, not merely close to it: the snap is applied as a delta that is
        exactly 0.0 when nothing is selected. That is what keeps recorded null-test baselines valid.

        Units: `notePitch` and the result are semitones; `octave` is octaves, `semitone` and
        `coarsePitch` semitones, `cent` hundredths of a semitone. The result is an OFFSET from
        `notePitch`, not an absolute pitch.

        Static and free of the engine's state so the pitch rule can be tested as arithmetic rather
        than inferred from rendered audio -- the same split `WaveformTrigger` and
        `WaveformReconstruction` already make.

        @param notePitch               the sounding note in MIDI semitones, fractional while gliding;
                                       the snap needs it because a key is a pitch class, so where the
                                       note sits within its octave matters.
        @param octave                  the octave transposition control.
        @param semitone                the stepped semitone transposition control.
        @param cent                    the fine detune control, in hundredths of a semitone.
        @param coarsePitch             the continuous pitch control, in semitones.
        @param scaleChoice             the key, collection and rotation to correct into.
        @param snapConsumesCoarsePitch whether coarse pitch enters the snap or is added after it.
    */
    [[nodiscard]] static double tunedSemitoneOffset(double notePitch, int octave, int semitone, int cent,
                                                    float coarsePitch, MusicalScale::Choice scaleChoice,
                                                    bool snapConsumesCoarsePitch);

    /**
        `cycles` reduced into the 0..1 cycle fraction every phase in this engine is expressed as.

        Pure and static for the same reason tunedSemitoneOffset() is: it is a rule, so it can be
        checked as arithmetic instead of being inferred from wherever rendered audio happens to be
        sensitive to it.

        A value already in 0..1 comes back BIT-IDENTICAL, not merely close, which is what keeps a
        patch made before the harmonic chain existed rendering exactly the samples it always did.
        Negative inputs wrap into the top of the range rather than staying negative -- std::fmod
        alone does not, and a symmetric randomization roll produces negative inputs constantly.

        An input of exactly 1.0 becomes 0.0. The two are the same phase, and the harmonic arrays'
        range does include 1.0, so a stored phase of exactly one full cycle is the one input whose
        rendered samples move by a rounding error rather than not at all.
    */
    [[nodiscard]] static float wrappedPhaseCycles(float cycles) noexcept;

    /** How many samples `onsetCycles` of a harmonic at `harmonicFrequency` Hz last, rounded; 0 for no onset or a non-positive frequency. */
    [[nodiscard]] static int onsetSamplesFor(float onsetCycles, double harmonicFrequency, double sampleRate) noexcept;

    /**
        `phaseCycles` rotated by `rotationCycles` of the WAVEFORM, for a harmonic at `ratio`.

        Not an offset added to every harmonic equally -- that rotates the fundamental and
        progressively less of each partial above it, which is audible as the control affecting only
        the first harmonic. A rotation of the whole cycle is a TIME SHIFT, so harmonic h advances by
        `rotationCycles * ratio`.

        Takes the ratio rather than the harmonic index, because the remap insert can write a
        non-integer ratio and `h + 1` is only equivalent while the series is perfectly harmonic.
        Stated as a time shift the rule stays correct for an inharmonic series, where there is no
        wavecycle to rotate but there is still a delay.

        Exact at `rotationCycles == 0`: the result is `phaseCycles` bit for bit, which is what keeps
        a patch at the default phase rendering the samples it always did.

        @param phaseCycles    the harmonic's phase as a 0..1 cycle fraction.
        @param ratio          the harmonic's frequency as a multiple of the fundamental.
        @param rotationCycles how far the whole waveform moves, in cycles of the fundamental.
    */
    [[nodiscard]] static float rotatedPhaseCycles(float phaseCycles, float ratio,
                                                  float rotationCycles) noexcept;

    /**
        Harmonic `harmonicIndex`'s volume after the harmonic-count truncation: its drawn value below
        the count, zero at or above it.

        Truncating by ZEROING a volume rather than by shortening a loop, because a zero-volume
        harmonic already costs nothing meaningful downstream and the retune path already has a
        zeroed-state branch. A loop bound would have to agree with computeActiveHarmonicCount(),
        which is a second place to get it wrong.

        @param drawnVolume   the harmonic's volume before truncation.
        @param harmonicIndex the harmonic's 0-based index.
        @param harmonicCount how many harmonics survive, counted from the fundamental.
    */
    [[nodiscard]] static float cookedHarmonicVolume(float drawnVolume, int harmonicIndex, int harmonicCount) noexcept;

    /**
        computeActiveHarmonicCount()'s rule, as arithmetic over a ratio array.

        Pure and static for the same reason wrappedPhaseCycles() is: it is a rule, so it can be
        checked directly instead of being inferred from wherever rendered audio happens to be
        sensitive to it -- and the voice it would otherwise have to be read out of is private.

        Returns the index of the HIGHEST harmonic below Nyquist, plus one. It scans the whole array
        rather than stopping at the first miss, so it is correct for a ratio array that is not
        monotonic in h -- which the remap insert's ratio target is the first thing able to produce.
        The result is therefore an upper bound with gaps allowed below it, not a run of audible
        harmonics; retuneHarmonics() zeroes each harmonic inside the bound that does not sound.

        Returns 0 when nothing fits, which is what a fundamental above Nyquist produces.

        An upper bound in the other sense too. The test is `< sampleRate / 2`, which every negative
        frequency passes, so a counted harmonic is not guaranteed to have a positive frequency. What
        keeps the magnitude below Nyquist at the bottom end is ParameterConfigs::frequencyOffsetMin,
        not anything here -- retuneHarmonics() relies on that when it recovers a sine's sign.

        @param ratios            the per-harmonic frequency ratios, in element order.
        @param frequency         the fundamental those ratios multiply.
        @param offsetRatio       the frequency offset expressed as a multiple of that fundamental.
        @param fundamentalLocked whether element 0 is exempt from the offset.
        @param sampleRate        the rate whose half is Nyquist.
    */
    [[nodiscard]] static int audibleHarmonicCount(const std::array<float, Constants::harmonicAmount>& ratios,
                                                  double frequency, double offsetRatio,
                                                  bool fundamentalLocked, double sampleRate) noexcept;

    /**
        Runs the whole shared cook over `arrays`: every insert in chain order, then the locked slot.

        A pure static for the same reason wrappedPhaseCycles() and cookedHarmonicVolume() are ones:
        the cooked arrays are private and nothing reports them, so the only way to assert what the
        chain DID is to hand the arithmetic its inputs directly. The engine's own cook is then this
        call plus the reads that feed it.

        `arrays` arrives holding the DRAWN values and leaves holding the cooked ones -- in place, so
        a chain of effects needs no intermediate buffers on the audio thread.

        **The locked slot runs last, and that is the signal order rather than an implementation
        detail.** Two of its controls are per-note, so drawing it first would claim randomization
        happens before the inserts. The accepted cost is that harmonic count truncates after
        everything, so a curve drawn over the harmonic axis still spans the full axis when few
        partials survive.

        A block is skipped entirely when its three depths are all zero, so an effect never has to
        implement its own no-op -- and placing an effect cannot change the sound until a depth is
        raised. An order entry naming no real block is skipped too: the permutation invariant lives
        in the code that writes the list, and a preset from another build is not obliged to respect
        it.

        Audio thread. Allocates nothing, locks nothing, and calls no trig.

        @param arrays         the three harmonic arrays, transformed in place.
        @param blocks         the five insert blocks, each holding its live effect, depths and params.
        @param order          block indices in processing order; entries outside 0..4 are skipped.
        @param phaseOffsetCycles the locked slot's phase offset, already converted to a cycle fraction.
        @param harmonicCount  the locked slot's harmonic count, applied as the very last step.
    */
    /**
        One block's three depths, converted from percent and masked by their face toggles.

        The one place both conversions happen. A DISENGAGED target arrives as exactly 0, which is
        what earns the toggles their place over "just set the depth to 0": the depth VALUE survives
        an A/B where zeroing it would not. A block with all three off is then indistinguishable from
        a block at zero depth, so the chain walk skips it -- which is the intended behaviour and not
        a coincidence worth removing.

        A pure static so the masking can be asserted directly; readInsertBlocks(), which feeds it, is
        private and reads live registries.

        @param volumePercent the volume depth as its parameter holds it, 0..100.
        @param phasePercent  the phase depth as its parameter holds it, 0..100.
        @param ratioPercent  the ratio depth as its parameter holds it, 0..100.
        @param targets       which of the three are engaged on the face.
        @param phaseCycles   whether the block's Phase Cycles toggle is on, copied through.
    */
    [[nodiscard]] static InsertDepths insertDepthsFrom(float volumePercent, float phasePercent,
                                                      float ratioPercent, InsertTargets targets,
                                                      bool phaseCycles = false) noexcept;

    static void cookHarmonicArrays(CookedArrays& arrays,
                                   const std::array<InsertSlot, ParameterConfigs::insertBlockCount>& blocks,
                                   const std::array<int, ParameterConfigs::insertBlockCount>& order,
                                   float phaseOffsetCycles,
                                   int harmonicCount,
                                   std::array<std::array<float, Constants::harmonicAmount>, ParameterConfigs::insertBlockCount>* ratiosAtBlock = nullptr) noexcept;

    /**
        One note's phase roll, in cycles: `randomUnit` mapped onto a symmetric interval whose
        half-width is `randomizePercent` of half a cycle.

        Symmetric around zero, so raising the depth widens the spread without dragging the average
        start point off the phase setting. Exactly 0 at zero depth for every draw, so a note with
        randomization off starts exactly on the phase setting rather than very near it.

        Takes the random draw rather than making one, which is what lets the mapping be tested
        without a seeded generator and keeps the engine's own generator the only source of
        randomness on the audio path.

        @param randomUnit       a uniform draw in 0..1.
        @param randomizePercent the depth, 0..100.
    */
    [[nodiscard]] static float phaseRollCycles(float randomUnit, float randomizePercent) noexcept;

    /** Copy `copyIndex` of `cell`'s own draw in 0..1, hashed from its owner's `ownerDraw` so a copy takes nothing from the generator's sequence. */
    [[nodiscard]] static float copyDraw(float ownerDraw, int cell, int copyIndex) noexcept;

    /**
        `sample` shaped by whichever clip is engaged, or returned unchanged when neither is.

        Hard wins when both read engaged, which the module's own exclusion never produces and a pair
        of modulators can: two curves cannot both apply, and the harder of them is the one that still
        bounds the signal.

        @param sample the summed oscillator output, before the host sees it.
        @param hardOn whether hard clip is engaged.
        @param softOn whether soft clip is engaged.
    */
    [[nodiscard]] static double clipped(double sample, bool hardOn, bool softOn) noexcept;

    /**
        Starts this generator's harmonics on pool voice `voice`.

        Snapshots all Constants::harmonicAmount cooked values unconditionally -- the cheap array
        copy is deliberately not gated by the Nyquist test that limits the expensive coefficient
        math, because a harmonic that only drops below Nyquist mid-note would otherwise keep a zero
        volume forever.

        **This is the per-voice tail of the chain.** One randomization draw per note, scaled by each
        harmonic's own ratio so the whole waveform rotates and the phase relationships drawn in the
        harmonic editor survive. Everything else the chain does was already computed once, for every
        voice, by the cook.

        Not the only place the roll is applied: applyCookedArraysToActiveNotes() re-derives it from
        the stored draw whenever the cook is pushed, which is what lets the depth reach a note that
        is already sounding. This is the only place the draw is TAKEN.

        `velocity` is currently ignored. Allocates nothing, and advances the engine's random
        generator by exactly one draw.
    */
    void startVoice(int voice, float velocity);

    /** Retunes `voice` and its copies after the pool moved it. */
    void moveVoice(int voice);

    /** Starts a copy of `voice` for slot and channel `cell` at `detuneSemitones`, with its own phase roll; false when the pool is empty. */
    bool startCopy(int voice, int cell, int copyIndex, double detuneSemitones);

    /** Frees every copy of `voice`. */
    void releaseCopies(int voice);

    /** Overwrites `output` with the copy's gained harmonic sum, `phaseOffset` as in renderVoice(); false when that copy is not running. */
    bool renderCopy(int voice, int cell, int copyIndex, const float* envelopeGains, const double* phaseOffset, double* output, int numSamples);

    /** How many copies could not start this block, for the processor's log. */
    [[nodiscard]] int getCopiesRefusedThisBlock() const noexcept { return copiesRefusedThisBlock; }

    /** Recooks when the chain changed; once per block, before any note event. */
    void beginBlock();

    /** Retunes voices whose tuning moved; once per segment. */
    void beginSegment();

    /**
        Overwrites `output[0..numSamples)` with `voice`'s gained harmonic sum; `envelopeGains` is that voice's anchor.

        `numSamples` is 1..Constants::modulationChunkSamples, and the caller guarantees that no chunk
        boundary or MIDI event falls inside the segment -- which is what lets every chunk-constant
        read happen once here rather than once per sample.
    */
    void renderVoice(int voice, const float* envelopeGains, double* output, int numSamples);

    /**
        As renderVoice(), with `phaseOffset` in cycles of the fundamental per sample; nullptr renders by recurrence.

        `samplesBehind` above 0 re-renders from that many samples before the voice's position without moving it, for a
        voice heard at several offsets; a render at 0 moves it on by `numSamples`.
    */
    void renderVoice(int voice, const float* envelopeGains, const double* phaseOffset, double* output, int numSamples,
                     int samplesBehind = 0);

    /** Applies mute, polarity and clip to `output` in place, one sample set per voice. */
    void applyOutputStage(double* output, int numSamples) const noexcept;

    /** Pushes `numSamples` of this generator's sum to the tap; once per segment. */
    void publishTap(const float* samples, int numSamples);

private:
    /**
        One voice's complete harmonic state, at the pool voice's own index.

        Everything is sized to Constants::harmonicAmount up front and reset in place, so a
        voice never allocates. Reusing a slot means assigning a default VoiceHarmonics over it.


        Three groups of per-harmonic state, and the distinction between the last two matters:
        - volumes/phases/ratios are this voice's copy of the cooked arrays, refreshed whenever the
          cook is, with this voice's own phase roll folded into the phases.
        - recurrenceCoefficients/lastSample/secondLastSample are the live oscillator state,
          which renderVoiceHarmonics() steps.
        - phaseAccumulator is a parallel, trig-free record of where each harmonic's phase
          *would* be, advanced for every harmonic whether or not it is currently audible. That
          is what lets a harmonic which fell silent and came back resume at the correct phase
          instead of at its note-on phase; an approximation from elapsed time cannot, because it
          has no record of the frequency path taken while dormant.

        frequency and frequencyOffsetAtLastRetune together describe the interval since the last
        retune, and must stay the *outgoing* values until the accumulators have been advanced
        over that interval.
    */
    struct VoiceHarmonics
    {
        /** Whether this generator started the voice; a generator added mid-note stays silent on it. */
        bool isStarted = false;

        double frequency = 0.0;

        /**
            The pool voice this state sounds, which is the voice index the router knows it by.

            Stored rather than derived from the slot's address, because startVoice() default-assigns over
            the slot and every read of it afterwards would otherwise have to know where the pool
            begins. A unison copy holds its owner's index, which is what lets it share every retune and cook.
        */
        int voiceIndex = 0;

        /** A unison copy's offset from the tuned pitch, applied after any scale snap; 0 on a base voice. */
        double unisonDetuneSemitones = 0.0;

        /** Where `copySlots` names this copy, or -1 on a base voice. */
        int copyTableIndex = -1;

        /** Whether the last render took the modulated kernel, so the recurrence has to restart from the accumulators. */
        bool modulatedLastSegment = false;

        /** The last phase offset a modulated segment received, so the next segment's first step is measured too. */
        double lastPhaseOffset = 0.0;

        /** Each harmonic's PM/FM band-limit gain, 0..1, as the modulated render last smoothed it. */
        std::array<float, Constants::harmonicAmount> bandLimitGains {};

        /**
            The last output level this voice converted, in decibels, and the gain it converted to.

            A one-entry cache, because the conversion is a std::pow and the value it converts moves at
            most once per modulation chunk -- so 31 samples out of 32 reuse the answer. The decibel
            field starts at a value no parameter can hold, which is what makes the first sample of a
            note always convert rather than trust a gain nothing produced.
        */
        float volumeDbAtLastConversion = std::numeric_limits<float>::lowest();
        float volumeGain = 1.0f;


        int activeHarmonicCount = 0;
        std::uint64_t samplesSinceLastRetune = 0;
        double frequencyOffsetAtLastRetune = 0.0;

        /**
            Whether harmonic 1 was exempt from the offset over the interval just elapsed.

            Stored beside frequencyOffsetAtLastRetune and for exactly the same reason: the phase
            accumulators are advanced along the frequency path that was ACTUALLY in effect, so
            toggling the lock mid-note must not make the reconstruction describe a path the voice
            never took.
        */
        bool fundamentalLockedAtLastRetune = false;

        /**
            This voice's raw randomization draw, in 0..1, taken once at note-on.

            Kept ALONGSIDE phaseRoll rather than instead of it, because the two answer different
            questions: the draw is what makes this voice's randomization its own, and the roll is
            that draw scaled by whatever the depth currently reads. Storing only the roll would
            freeze the depth at the value it had when the note started, so turning the knob would do
            nothing to anything already sounding.
        */
        float randomUnit = 0.0f;

        /**
            This voice's randomization roll, in cycles: randomUnit at the depth last seen.

            Kept rather than discarded after it is applied, because a re-cook re-derives every
            harmonic's phase from the cooked array and would otherwise throw the roll away -- the
            note would silently jump back onto the phase setting the first time anything else in the
            chain moved.
        */
        float phaseRoll = 0.0f;

        /**
            Set when the cooked phases have been pushed into this voice, cleared by the next retune.

            What makes a phase change audible without making a PITCH change clicky.
            retuneHarmonics() leaves a running harmonic's oscillator state alone precisely so a
            retune does not jump; this flag is the one condition under which it must jump, because a
            phase that cannot be heard is not a control.
        */
        bool phasesNeedReseed = false;

        /** Samples each harmonic stays silent before its Phase Cycles onset, set at note start only. */
        std::array<int, Constants::harmonicAmount> onsetSamplesRemaining {};

        /** `volumes` with every harmonic still before its onset at 0, rebuilt per segment while an onset is pending. */
        std::array<float, Constants::harmonicAmount> gatedVolumes {};

        /** Whether any harmonic is still before its onset, so a note without one renders straight from `volumes`. */
        bool onsetPending = false;

        std::array<float, Constants::harmonicAmount> volumes{};
        std::array<float, Constants::harmonicAmount> phases{};

        /**
            Each harmonic's frequency as a multiple of this voice's fundamental.

            Snapshotted at note-on beside volumes and phases, and read by every frequency
            computation in place of the harmonic number it replaced. Defaults to element + 1, so a
            voice that has never been touched by an insert sounds exactly as it did before this
            array existed.
        */
        std::array<float, Constants::harmonicAmount> ratios{};

        /** Each harmonic's per-voice insert response: gain, phase in cycles and onset in cycles. */
        std::array<float, Constants::harmonicAmount> responseGains {}, responsePhases {}, responseOnsets {};

        /** Each block's eight reads at the last refresh. */
        std::array<std::array<float, 3 + ParameterConfigs::insertParamCount>, ParameterConfigs::insertBlockCount> responseInputs {};

        /** The fundamental and Hz offset at the last refresh. */
        double responseFrequency = 0.0, responseOffset = 0.0;

        /** The cook the last refresh read, so a new cook recomputes. */
        std::uint32_t responseGeneration = 0;

        std::array<double, Constants::harmonicAmount> recurrenceCoefficients{};

        std::array<double, Constants::harmonicAmount> lastSample{};
        std::array<double, Constants::harmonicAmount> secondLastSample{};

        std::array<bool, Constants::harmonicAmount> harmonicIsAudible{};
        std::array<double, Constants::harmonicAmount> phaseAccumulator{};
    };

    /**
        The sounding frequency in Hz for `notePitch`, with all four pitch parameters and the
        oscillator's scale correction applied.

        Reads the four tuning parameters and the four scale entries, then defers the whole rule to
        tunedSemitoneOffset() and applies the result as one 2^(n/12) ratio -- so the contributions
        compose rather than being applied in stages, and the ordering between them is stated in one
        place rather than here.

        frequencyOffset is deliberately absent. It is applied per harmonic as an additive Hz shift
        rather than to the fundamental -- an inharmonicity control, not a transposition -- so it sits
        downstream of the correction and has nothing to do with which semitone is being played.

        Allocates nothing; called on the audio thread from note-on and from every retune.
    */
    double computeTunedFrequency(double notePitch, int voice) const;

    /** `note`'s tuned frequency with its unison detune, exactly computeTunedFrequency() at a detune of 0. */
    [[nodiscard]] double tunedFrequencyOf(const VoiceHarmonics& note) const;

    /** Fills a claimed `note` from the cook and tunes it; its voice index, copy fields and draw are already set. */
    void initialiseNote(VoiceHarmonics& note);

    /** Renders `note` through its gain stage into `output`; `phaseOffset` as in renderVoice(). */
    void renderNote(VoiceHarmonics& note, const float* envelopeGains, const double* phaseOffset, double* output,
                    int numSamples, int samplesBehind);

    /**
        Renders `note` through the modulated kernel from its phase accumulators, which hold its unmodulated path.

        Fades each harmonic by the share of the segment's samples on which the offset pushes it past Nyquist, so a
        sustained sweep loses its top harmonics while a one-sample jump, as at a square's edge, keeps the note.
    */
    void renderModulatedHarmonics(VoiceHarmonics& note, const double* phaseOffset, double* output, int numSamples, int samplesBehind);

    /** Where `copySlots` keeps a copy. */
    [[nodiscard]] static int copyTableIndexOf(int voice, int cell, int copyIndex) noexcept;

    /** Empties the copy table and refills the free list. */
    void resetCopies();

    /** Recomputes `note`'s response when any input moved and pushes it; returns whether its phases moved. */
    bool refreshVoiceResponse(VoiceHarmonics& note) noexcept;

    /** The key, collection and rotation the three scale handles currently hold. Allocation-free. */
    [[nodiscard]] MusicalScale::Choice currentScaleChoice() const;

    /** Whether the coarse-pitch toggle is on, read the way every boolean domain-state entry is. */
    [[nodiscard]] bool snapConsumesCoarsePitch() const;

    /**
        Whether harmonic 1 is exempt from frequencyOffset, so the played note keeps its scale pitch.

        False whenever the collection is Off, however the toggle is set: there is no key to lock to,
        and that is what keeps a scale-less patch bit-identical to one built before any of this
        existed.
    */
    [[nodiscard]] bool locksFundamentalToScale() const;

    /**
        How many harmonics this voice's ratios put below Nyquist at `frequency`, counted from the
        first.

        The engine-side wrapper around audibleHarmonicCount(): it reads the frequency-offset
        parameter and this engine's sample rate, and the rule itself lives there. See that
        declaration for what the count does and does not promise.

        @param note              the voice whose ratios decide where each harmonic sits.
        @param frequency         the fundamental those ratios multiply.
        @param fundamentalLocked whether element 0 is exempt from the offset.
    */
    int computeActiveHarmonicCount(const VoiceHarmonics& note, double frequency, bool fundamentalLocked) const;

    /**
        Repoints one voice at `newFrequency`, preserving each harmonic's audible continuity.

        Must be called while note.frequency and note.frequencyOffsetAtLastRetune still hold the
        *outgoing* values: the phase accumulators are advanced over the elapsed interval using
        them before anything is overwritten. It updates all four of frequency,
        activeHarmonicCount, frequencyOffsetAtLastRetune and samplesSinceLastRetune on the way
        out, so a caller must not pre-set them.

        Calls sin()/cos() per harmonic, so it is far more expensive than a sample of playback,
        but allocates nothing.
    */
    void retuneHarmonics(VoiceHarmonics& note, double newFrequency);

    /**
        Retunes every active voice whose tuned frequency or frequency offset has moved.

        Replaces a global latch of the five tuning parameters, which cannot answer the question any
        more: with pitch per voice, two voices can disagree about whether anything changed, so the
        comparison has to be per voice. Each note's own cached frequency and offset are what it is
        compared against, so nothing extra is stored to keep in step.

        Cost scales with polyphony, and with the number of voices that actually moved -- an unmodulated
        patch computes one frequency per voice and retunes none of them.
    */
    void retuneNotesWhoseTuningMoved();

    /**
        Overwrites output[0..numSamples) with the voice's volume-weighted harmonic sum, stepping its
        recurrence state numSamples times, silencing a harmonic still before its onset and counting
        every onset down by numSamples. Touches nothing else on the note.

        Summation order follows the selected kernel, so output agrees across CPUs to rounding, not
        bit for bit.
    */
    void renderVoiceHarmonics(VoiceHarmonics& note, double* output, int numSamples) const noexcept;

    /** Retunes every active voice to its freshly computed frequency. Cost scales with polyphony. */
    void retuneAllActiveNotes();

    /**
        Whether any input to the shared cook has changed since the last call.

        Not a pure query: it latches the current values, so a change is reported once and a second
        call returns false.

        Randomization was deliberately ABSENT from the tuple until 2026-09-06, on the reasoning
        that a note rolls its value at note-on and randomization must therefore not invalidate the
        cook. That reasoning no longer holds: the roll is re-derived from the note's stored draw
        whenever the cook is pushed, so a depth change has to reach sounding voices, and this is the
        tuple that decides whether anything is pushed at all.
    */
    bool chainInputsChanged();

    /**
        Which effect is live in `block`, or nullptr when the block is empty.

        Reads the occupant entry and answers nullptr for anything this build's library does not hold
        -- a preset written by a later build can name a type that does not exist here, and an empty
        slot is the honest answer to that rather than an out-of-range lookup.

        Audio thread: one domain-state read and an array index, no allocation and no lifetime
        question, because every instance was constructed in this engine's constructor.

        @param block the block's 0-based index.
    */
    [[nodiscard]] const HarmonicInsert* liveInsertFor(int block) const noexcept;

    /**
        Reads the five blocks' live effects, depths and parameter values into a plain array.

        Split out of recookArrays() so the cook's two halves stay separable: this one touches
        parameters and domain state, cookHarmonicArrays() touches only arithmetic. Converts each
        depth from its 0..100 percentage to a 0..1 fraction, which is the same
        conversion-at-the-boundary rule the locked slot's degrees follow.

        Audio thread. Allocates nothing.
    */
    [[nodiscard]] std::array<InsertSlot, ParameterConfigs::insertBlockCount> readInsertBlocks() const noexcept;

    /** Which of `block`'s three targets are engaged. Audio thread; allocates nothing. */
    [[nodiscard]] InsertTargets readTargets(int block) const noexcept;

    /** The order list as five block indices. Audio thread; allocates nothing. */
    [[nodiscard]] std::array<int, ParameterConfigs::insertBlockCount> readChainOrder() const noexcept;

    /**
        Recomputes the three cooked arrays from the harmonic arrays, the insert chain and the locked
        slot's shared controls.

        The shared half of the chain: everything that is identical for every sounding voice is
        computed here, once, rather than per voice at note-on. Allocates nothing and calls no trig,
        but it does touch 3 x Constants::harmonicAmount values -- more once effects are placed -- so
        it belongs behind chainInputsChanged() rather than on any unconditional path.

        Reads the state; cookHarmonicArrays() is the arithmetic. The split is what lets the chain's
        ordering rules be asserted directly, since the cooked arrays themselves stay private.
    */
    void recookArrays();

    /**
        Copies the freshly cooked arrays into every sounding voice and retunes it.

        What makes a chain edit audible on a note that is already held. The cost is not uniform, and
        the difference is worth knowing before adding an insert: a volume change is free, because
        renderVoice() multiplies by the array every sample anyway, while a phase or ratio change
        pays a retuneHarmonics() per voice.

        A phase change reaches only harmonics that are not currently running. retuneHarmonics()
        rebuilds a running harmonic's state from its own amplitude and angle rather than from
        note.phases, which is exactly what stops a retune clicking -- so this is a property of the
        design rather than a gap in it.

        Each voice's own phase roll is preserved and re-applied, so the note keeps the start
        position it drew rather than snapping back onto the phase setting.
    */
    void applyCookedArraysToActiveNotes();


    /**
        The five tuning values, resolved once through the router in the constructor.

        Modulated reads rather than raw atomics, which is what makes pitch PER-VOICE: each is asked
        for a voice index, so a per-voice modulator gives every note its own tuning. An unmodulated
        one still costs a relaxed load and a predictable compare, so the common case is unchanged.
    */
    struct TuningReads
    {
        ModulatedRead octave;
        ModulatedRead semitone;
        ModulatedRead cent;
        ModulatedRead coarsePitch;
        ModulatedRead frequencyOffset;
    };
    TuningReads tuningParams;


    /**
        The locked slot's three values, resolved once through the router in the constructor.

        Read VOICELESSLY, unlike the tuning five: all three feed the cook, whose output is one set of
        arrays shared by every voice, so there is no voice to read them for. Modulating them per voice
        would need per-voice spectra, which is a different and far larger decision.
    */
    struct BasicsReads
    {
        ModulatedRead phase;
        ModulatedRead randomize;
        ModulatedRead count;
    };
    BasicsReads basicsParams;

    /**
        The output module's three values, resolved once through the router in the constructor.

        The level is read PER VOICE, which is why the multiply that applies it lives in renderVoice().

        Mute, polarity and the two clips are read VOICELESSLY, because all are oscillator-level
        gestures -- rhythmically gating the whole oscillator is the wanted effect, where gating one
        note of a chord is not.
    */
    ModulatedRead outputVolume;
    ModulatedRead outputMute;
    ModulatedRead outputPolarity;
    ModulatedRead outputHardClip;
    ModulatedRead outputSoftClip;
    ModulatedRead outputAmpEnv;


    /**
        The four scale entries' handles, resolved once by string in the constructor.

        Read per note rather than snapshotted per block, because computeTunedFrequency() already runs
        on note-on and on retune and nothing else needs them -- a per-block snapshot would add state
        to keep in step for no gain.
    */
    DomainStateRegistry::Handle scaleKeyHandle;
    DomainStateRegistry::Handle scaleTypeHandle;
    DomainStateRegistry::Handle scaleModeHandle;
    DomainStateRegistry::Handle scaleCoarseHandle;
    DomainStateRegistry::Handle scaleFreqOffsetHandle;

    /**
        The three harmonic arrays' handles, resolved once by string in the constructor.

        One handle each for all Constants::harmonicAmount values, where the 1,024 parameters the
        first two replaced each needed their own cached pointer -- an entry is addressed as
        (handle, element), so the element index is the only thing that varies per harmonic.
    */
    // The chain's topology, read on the audio thread and written only from the message thread by
    // HarmonicChainState. Handles rather than lookups, for the same reason every other one here is.
    DomainStateRegistry::Handle chainOccupantHandle;
    DomainStateRegistry::Handle chainOrderHandle;
    DomainStateRegistry::Handle chainTargetEnableHandle;
    DomainStateRegistry::Handle chainPhaseCyclesHandle;
    DomainStateRegistry::Handle chainBypassHandle;
    DomainStateRegistry::Handle chainOptionsHandle;

    DomainStateRegistry::Handle harmonicVolumeHandle;
    DomainStateRegistry::Handle harmonicPhaseHandle;
    DomainStateRegistry::Handle harmonicRatioHandle;


    /**
        The three harmonic arrays after the shared half of the chain has run.

        Private, and they stay private. Nothing outside the engine may observe an intermediate stage
        of the chain, because later work inserts stages into it -- a consumer that had learned to
        read "the cooked arrays" would silently start reading a different point of the chain.

        Meaningful only after the first recookArrays(), which prepareToPlay() guarantees.
    */
    /**
        One insert block's eight modulated reads.

        Read VOICELESSLY, for the same reason the locked slot's three are: they feed the cook, whose
        output is one set of arrays shared by every voice. That is also what makes these the
        intermediary harmonic-domain modulation reaches the arrays through -- one assignment onto a
        depth moves every harmonic the curve touches, where a target per partial would exhaust the
        assignment cap after three.
    */
    struct InsertBlockReads
    {
        ModulatedRead depthVolume;
        ModulatedRead depthPhase;
        ModulatedRead depthRatio;
        std::array<ModulatedRead, ParameterConfigs::insertParamCount> params {};
    };

    std::array<InsertBlockReads, ParameterConfigs::insertBlockCount> insertBlockParams {};

    /**
        One handle per block's curve entry, resolved once in the constructor.

        Held by the ENGINE rather than only by the insert that reads it, because the cook's
        change detection has to notice a curve edit and it cannot ask an effect it may not be
        holding -- an empty block has no instance at all. The insert resolves its own handle
        separately; the two are the same entry reached for two different reasons.
    */
    std::array<DomainStateRegistry::Handle, ParameterConfigs::insertBlockCount> insertCurveHandles {};

    /**
        Every effect instance this engine could ever need: one per library type, per block.

        Built once in the constructor and never touched again, which is what keeps an effect's
        LIFETIME out of the cook entirely -- placing an effect only changes which of these the
        occupant selects, and the audio thread never constructs, destroys or takes ownership of
        anything. One instance per block rather than one shared across blocks, because an effect may
        hold per-instance state later and two blocks running the same type must not share it.

        Empty today: the library holds no effects until the remap insert arrives.
    */
    std::array<std::array<std::unique_ptr<HarmonicInsert>, HarmonicInsertTypeInfo::libraryCount>,
               ParameterConfigs::insertBlockCount> insertInstances;

    std::array<float, Constants::harmonicAmount> cookedVolumes {};
    std::array<float, Constants::harmonicAmount> cookedPhases {};
    std::array<float, Constants::harmonicAmount> cookedRatios {};

    // How many of its own cycles each harmonic starts late, refilled with 0 before every chain walk.
    std::array<float, Constants::harmonicAmount> cookedOnsetCycles {};

    /** The ratios as they stood at each per-voice block's position, written by the cook. */
    std::array<std::array<float, Constants::harmonicAmount>, ParameterConfigs::insertBlockCount> ratiosAtBlock {};

    /** The blocks holding a live per-voice insert, in chain order, rebuilt by the cook. */
    std::array<int, ParameterConfigs::insertBlockCount> voiceBlocks {};
    int voiceBlockCount = 0;

    // What the last cook read, so a refresh has each block's instance and options without reading them again.
    std::array<InsertSlot, ParameterConfigs::insertBlockCount> cookedBlocks {};

    /** One past the highest harmonic the cook left sounding. */
    int cookedHarmonicCount = 0;

    /** Bumped by every cook, so each voice knows its response is stale. */
    std::uint32_t cookGeneration = 0;

    // Scratch for one refresh.
    std::array<double, Constants::harmonicAmount> responseHz {};

    /**
        Everything the cook reads, snapshotted so a change can be detected without recooking.

        The array versions are DomainStateRegistry change counters, which are documented as
        compare-for-inequality-only: they wrap, and a wrap is indistinguishable from a change. That
        is exactly the comparison made here.
    */
    struct ChainInputs
    {
        float phaseDegrees = 0.0f;
        float harmonicCount = 0.0f;

        /**
            The randomization depth.

            In the tuple because a note's roll is now re-derived from its stored draw every time the
            cook is pushed, so a depth change has to mark the cook dirty or it reaches nothing that
            is already sounding.
        */
        float randomizePercent = 0.0f;

        std::uint32_t volumeVersion = 0;
        std::uint32_t phaseVersion = 0;
        std::uint32_t ratioVersion = 0;

        // The chain's topology and its forty values. Touching any insert parameter therefore
        // re-cooks and, if phase or ratio moved, retunes every sounding voice -- which is the
        // intended behaviour and the same cost a tuning change already pays.
        std::uint32_t occupantVersion = 0;
        std::uint32_t orderVersion = 0;
        std::uint32_t targetEnableVersion = 0;
        std::uint32_t phaseCyclesVersion = 0;
        std::uint32_t bypassVersion = 0;
        std::uint32_t optionsVersion = 0;
        std::array<float, ParameterConfigs::insertBlockCount
                          * (3 + ParameterConfigs::insertParamCount)> insertValues {};

        // One per block, because an effect's own bulk state lives in its own domain-state entry and
        // is read inside the cook. A curve edit must re-cook exactly as a depth change does; nothing
        // else here would notice it.
        std::array<std::uint32_t, ParameterConfigs::insertBlockCount> curveVersions {};

        bool operator== (const ChainInputs& other) const = default;
    };
    ChainInputs lastSeenChainInputs {};

    /**
        The source of every randomization roll.

        Seeded with a fixed value in prepareToPlay() rather than from the clock, so a render is
        reproducible: two runs of the same notes through the same patch produce the same audio,
        which is what a recorded null-test baseline requires. There is no user-facing seed control
        and no separate reset hook -- preparing the engine IS the reset.
    */
    juce::Random harmonicRandom;

    // Which generator this is, 0-based.
    int generator = 0;

    // Shared by every generator; a voice index here names that pool's note.
    VoicePool& pool;

    ParameterRegistry& registry;
    DomainStateRegistry& domainState;

    // Held rather than owned: one router serves the whole plugin, and the reads resolve through it.
    ModulationRouter& router;

    // Chosen once in prepareToPlay() from the CPU's features; the portable kernel until then, which every CPU runs.
    HarmonicKernels::Function harmonicKernel = HarmonicKernels::renderPortable;

    // Scratch for one modulated render.
    std::array<double, Constants::harmonicAmount> modulatedPhases {};
    std::array<double, Constants::harmonicAmount> modulatedIncrements {};
    std::array<double, Constants::modulationChunkSamples> modulatedSteps {};
    std::array<double, Constants::modulationChunkSamples + 1> modulatedStepSums {};

    // How far a band-limit gain glides toward its target over a segment of N samples, filled in prepareToPlay().
    std::array<double, Constants::modulationChunkSamples + 1> bandLimitGlides {};
    HarmonicKernels::ModulatedFunction modulatedKernel = HarmonicKernels::renderModulatedPortable;

    // Base voices at their pool index, then the copies past them.
    std::vector<VoiceHarmonics> voiceHarmonics;

    // The storage index of each running copy, -1 for none.
    std::vector<int> copySlots;
    std::vector<int> freeCopies;
    int baseVoiceCount = 0;
    int copiesRefusedThisBlock = 0;

    /**
        Publishes the rendered block for analyzers to read.

        Owned by the engine rather than reached through a registry because a tap sits at a fixed,
        architecturally significant point that a consumer already has a typed path to -- there is
        no lookup problem here for an id-keyed registry to solve.
    */
    AudioTap outputTap;

    double sampleRate = 44100.0;

};
