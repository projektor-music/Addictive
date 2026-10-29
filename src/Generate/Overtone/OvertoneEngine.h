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

#include "Modulation/Ahdsr/AhdsrEnvelope.h"
#include "Modulation/Ahdsr/AmpEnvelopeSource.h"

//==============================================================================
/**
    The additive DSP engine: a fixed pool of voices, each running up to
    Constants::harmonicAmount harmonic oscillators, summed to one mono signal.

    Each harmonic is a two-pole recurrence, y[n] = 2*cos(theta)*y[n-1] - y[n-2], so the
    per-sample cost is one multiply and one subtract with no trigonometry at all. Trig is paid
    only at note-on and at retunes, where a harmonic needs one cos() and two sin() to establish
    its coefficient and its two seed samples. That is the design's entire performance argument,
    and it is why per-sample work must never be added back into renderSegment(). The recurrence
    runs across harmonics in SIMD registers, through the kernel HarmonicKernels::select() picks.

    Call order:
    - prepareToPlay() must run before anything else. Before it, the voice pool is empty, and
      noteOn() on an empty pool dereferences the end iterator -- undefined behaviour, not a
      no-op.
    - The registry passed to the constructor must outlive this object: the engine holds it by
      reference and caches raw atomic pointers into it.

    Threading and real-time safety:
    - prepareToPlay() allocates the whole voice pool and must not be called from the audio
      thread.
    - processBlock()/noteOn()/noteOff()/renderSegment() allocate nothing, and the pool is never
      resized afterwards. Every parameter any of them reads is addressed through a pointer
      resolved in the constructor, so no path reaching the audio thread looks a parameter up
      by name.
    - Nothing here is safe to call concurrently with itself. Parameters are read through
      atomics, but voice state is plain memory.

    Units: frequencies are Hz, angles radians, phases stored as a 0..1 fraction of a cycle and
    converted on use. renderSegment() writes an unnormalised sum -- it grows with harmonic count
    and voice count and is not bounded to [-1, 1].

    Voice lifetime, which is not the obvious one: a voice is sounding from note-on until its
    envelope reaches Idle, NOT until note-off. noteOff() only begins the release. So isActive
    stays true through the whole release tail, and renderSegment() is what finally clears it. A
    second flag, isHeld, is what distinguishes "still held down" from "released and ringing
    out" -- see ActiveNote::midiNote for why every pitch lookup has to test it.

    Gain is applied at two points, and which one a value uses follows from what it is. The
    anchor amplitude envelope applies PER VOICE, because its stage is per voice -- renderSegment()
    multiplies each voice's harmonic sum by that voice's envelope at one named point, and that
    is this oscillator's output stage rather than a stand-in for somewhere else. The output
    level, the mute and the polarity all apply to the SUM, because each is one per-oscillator
    scalar and multiplying the sum by it is arithmetically identical to multiplying every voice
    by it, for one multiply per sample instead of one per voice per sample. That identity holds
    only while they are static: once the modulation router can target them, a modulated value
    becomes per-voice and has to move inside the loop.

    Mute silences the OUTPUT, not the voices. Every envelope keeps advancing and every voice
    still retires on schedule while muted, so unmuting resumes what is actually playing rather
    than a frozen snapshot of whatever was sounding when mute engaged -- and a note released
    during a mute does not come back when it ends.

    What is still provisional is the envelope's WIRING, not its position: it is hardwired here
    rather than reaching this point through a router connection.

    Deliberately not handled: velocity is ignored -- a known gap, not a design decision.
*/
class OvertoneEngine
{
public:
    /**
        Caches every value this engine ever reads by name: from `registryReference`, the five
        tuning parameters, the anchor envelope's eight, the output level and the locked slot's
        three; from `domainStateReference`, handles for the output module's mute and polarity and
        for all three harmonic arrays.

        Resolving all of them here is what keeps the audio path free of name lookups. It is valid
        because neither registry can exist without its whole set: each builds it in its own
        member-initialiser list. Asserts if any name fails to resolve, so a typo fails at
        construction rather than as a null dereference on the first note.

        `routerReference` is held rather than read here: the modulated reads it vends are resolved in
        this same constructor, but the router is also what this class ADVANCES, since the engine is
        the only thing that walks samples.

        Does not size the voice pool -- prepareToPlay() does that, and until it runs this object
        cannot accept notes.
    */
    OvertoneEngine(ParameterRegistry& registryReference, DomainStateRegistry& domainStateReference,
                   ModulationRouter& routerReference);

    /**
        Stores the sample rate, allocates a fixed pool of `maxNotes` voices, and prepares the
        output tap.

        Allocates, so it must not run on the audio thread. `maxNotes` is both the polyphony
        ceiling and the allocation size: the pool is never resized afterwards, which is what
        keeps the audio path allocation-free. `samplesPerBlock` is accepted for signature
        symmetry with JUCE and is unused.

        Also cooks the harmonic arrays for the first time and reseeds the randomization generator,
        so a prepared engine is immediately ready to take a note and two identically prepared
        engines roll identical sequences. Preparing IS the random reset: there is no separate hook.

        Calling it again re-allocates the voice pool and silences everything currently sounding.
        **The tap is not re-allocated** -- it keeps the ring built by the first call and only
        learns the new rate, which is what lets a view read it without being stopped first.
    */
    void prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes);

    /** Silences every voice by resetting each slot to a default state. Keeps the pool size. */
    void clear();

    /**
        The generator's output, published for display.

        Read-only to callers: only processBlock() writes it, and a consumer that could push would
        break the tap's single-producer invariant. The reference is valid for this engine's
        lifetime, and reading it is safe from any thread.

        **What it holds is the generator's summed output after the output module** -- mute, level
        and polarity are already applied, since renderSegment() applies them before writing. It is
        NOT the plugin's output: those are the same thing only until the mixer matrix exists.

        Holds silence until prepareToPlay() has run and a block has been rendered.
    */
    [[nodiscard]] const AudioTap& getOutputTap() const noexcept { return outputTap; }

    /** The source the anchor envelope's levels are published to, for the processor to register. */
    [[nodiscard]] AmpEnvelopeSource& getAmpEnvelopeSource() noexcept { return ampEnvelopeSource; }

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
        The semitones a pitch-wheel position adds, scaling up and down separately.

        @param bend      the wheel, -1..1.
        @param upRange   semitones at bend 1.
        @param downRange semitones at bend -1, as a positive number.
    */
    [[nodiscard]] static double bendSemitones(float bend, int upRange, int downRange) noexcept;

    /**
        How many semitones per sample a glide moves, always positive; 0 when there is nothing to glide.

        @param fromPitch  where the glide starts, in MIDI semitones.
        @param toPitch    where it ends.
        @param glideMs    the glide time; per octave when `scaled`.
        @param scaled     whether the time applies per octave rather than to the whole glide.
        @param sampleRate samples per second.
    */
    [[nodiscard]] static double glideRatePerSample(double fromPitch, double toPitch, float glideMs,
                                                   bool scaled, double sampleRate) noexcept;

    /**
        The pitch a new note glides from, or std::nullopt when it does not glide.

        Always glides from the previous note even after it has finished sounding; Overlap only when a
        key was held as the new note arrived.

        @param glideOn         whether the glide time is above zero and a previous note exists.
        @param overlapOnly     whether the glide-overlap switch reads Overlap.
        @param overHeldKey     whether another key was held when this note arrived.
        @param previousActive  whether the previous note's voice is still sounding.
        @param previousPitch   that voice's current, possibly mid-glide, pitch.
        @param previousNote    that voice's MIDI note, used once it has stopped sounding.
    */
    [[nodiscard]] static std::optional<double> glideOrigin(bool glideOn, bool overlapOnly, bool overHeldKey,
                                                           bool previousActive, double previousPitch,
                                                           int previousNote) noexcept;

    /** `pitch` moved toward `target` by `rate * samples`, stopping exactly on the target. */
    [[nodiscard]] static double advanceGlide(double pitch, double target, double rate, int samples) noexcept;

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
                                   int harmonicCount) noexcept;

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
        Renders `buffer`, consumes `midiMessages`, and publishes the rendered block to the
        output tap.

        Per sample: dispatches any MIDI events at that position, applies the pitch-update
        strategy, then writes one value to every channel -- the engine is mono by construction,
        and the same sample is duplicated rather than a stereo image being generated.

        Overwrites `buffer` rather than adding to it. `midiMessages` is read, not modified. The
        tap is written once at the end, from the region this call just filled, so it carries the
        generator's own output rather than whatever the buffer happens to hold.
    */
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);

    /**
        Starts a note, taking a free voice or stealing the oldest-triggered one.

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

        In mono with Legato on, a key arriving while the voice is held moves that voice instead of
        starting one, so its envelope and modulators run on.
    */
    void noteOn(int noteNumber, float velocity);

    /**
        Begins the release of exactly one voice: the oldest-triggered one still HELD on
        `noteNumber`.

        It does not stop the voice. The slot keeps sounding -- and keeps isActive -- for the
        whole release tail, and only renderSegment() retires it once the envelope reaches Idle.

        One pitch can occupy several slots, because noteOn() does not check whether it is
        already sounding. Each note-off therefore pairs with the earliest note-on it has not
        already answered, leaving any later voices on that pitch untouched. A pitch with no
        held voice is a no-op -- including when a slot is still ringing out its release on that
        same note number, which is exactly why the match tests isHeld and not just isActive.

        In mono, releasing the sounding key while another is held hands the voice to the most
        recently pressed of them instead -- sliding there with Legato on, retriggering with it off.

        Allocates nothing.
    */
    void noteOff(int noteNumber);

    /**
        How many notes this block had to cut short because every voice was busy.

        Reset to zero at the start of processBlock(). Audio thread only.
    */
    [[nodiscard]] int getStealCountThisBlock() const noexcept { return stealCountThisBlock; }

    /** The most recent note-on's MIDI note, 60 before any; written on the audio thread, readable from any. */
    [[nodiscard]] const std::atomic<int>& getLastTriggeredNote() const noexcept { return lastTriggeredNote; }

private:
    /**
        One voice's complete state.

        Everything is sized to Constants::harmonicAmount up front and reset in place, so a
        voice never allocates. Reusing a slot means assigning a default ActiveNote over it.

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
    struct ActiveNote
    {
        /**
            The pitch this slot was last started on. Stale on a retired slot by design: the
            slot keeps this untouched, because a finished voice's pitch is what voice stealing,
            legato and same-note restrike need to know.

            So this must never be matched on its own. Which flags a lookup tests alongside it
            depends on what the lookup is for, and the two are not interchangeable:
            - **isActive && midiNote** finds every voice still producing sound, releasing ones
              included -- what a retune wants.
            - **isActive && isHeld && midiNote** finds only voices still held down -- what a
              note-off wants. Testing isActive alone here would let a second note-off land on a
              voice already releasing, cutting its tail off and leaving the genuinely held
              voice sounding forever.
        */
        int midiNote = 0;

        /** The pitch the note sounds at now, in MIDI semitones; differs from midiNote only while gliding. */
        double pitch = 0.0;

        /** How far `pitch` moves toward midiNote per sample, in semitones. */
        double glideRate = 0.0;

        double frequency = 0.0;

        /**
            This slot's position in the pool, which is the voice index the router knows it by.

            Stored rather than derived from the slot's address, because noteOn() default-assigns over
            the slot and every read of it afterwards would otherwise have to know where the pool
            begins. Set once per note-on and never stale, since the slot's position cannot move.
        */
        int voiceIndex = 0;

        /**
            The last output level this voice converted, in decibels, and the gain it converted to.

            A one-entry cache, because the conversion is a std::pow and the value it converts moves at
            most once per modulation chunk -- so 31 samples out of 32 reuse the answer. The decibel
            field starts at a value no parameter can hold, which is what makes the first sample of a
            note always convert rather than trust a gain nothing produced.
        */
        float volumeDbAtLastConversion = std::numeric_limits<float>::lowest();
        float volumeGain = 1.0f;

        /**
            The slot is producing sound, INCLUDING while it releases. Cleared only by
            renderSegment(), when the envelope reaches Idle.
        */
        bool isActive = false;

        /**
            The note has not received its note-off yet.

            Meaningful only while isActive: a retired slot's value is stale like midiNote's.
            isActive && !isHeld is exactly "releasing", which is what voice stealing prefers to
            take and what a note-off must not match.
        */
        bool isHeld = false;

        /**
            This voice's amplitude envelope. Per-voice because the stage it is in is per-voice,
            even though the eight parameters driving it are global -- which is why the settings
            are passed to nextSample() rather than stored in here.
        */
        AhdsrEnvelope envelope;

        int activeHarmonicCount = 0;
        std::uint64_t noteOnSequence = 0;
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

        std::array<double, Constants::harmonicAmount> recurrenceCoefficients{};

        std::array<double, Constants::harmonicAmount> lastSample{};
        std::array<double, Constants::harmonicAmount> secondLastSample{};

        std::array<bool, Constants::harmonicAmount> harmonicIsAudible{};
        std::array<double, Constants::harmonicAmount> phaseAccumulator{};
    };

    /**
        Returns a slot to use for a new note, in a three-step order of preference: the first
        inactive slot, else the oldest-triggered slot that is only **releasing**, else the
        oldest-triggered slot of all.

        The middle step is the one worth stating. Stealing a note the user is still holding
        down is a far more audible failure than cutting short one that is already fading out,
        so a releasing voice is always taken first however old the held ones are.

        Searches and steals only among the first voiceLimit() slots, so a lowered voice count lets the
        slots above it finish rather than cutting them.

        The returned reference is not reset -- the caller owns clearing it. Undefined behaviour
        if the pool is empty, i.e. before prepareToPlay(). `noteNumber` is ignored; it is kept
        because a smarter policy would want it.
    */
    ActiveNote& allocateNote(int noteNumber);

    /** How many slots a note may use: the voice-count entry, clamped to 1..the pool's size. */
    [[nodiscard]] int voiceLimit() const noexcept;

    /** Whether Legato is on and the engine is mono. */
    [[nodiscard]] bool monoLegato() const noexcept;

    /** Whether the Legato switch is on, at any voice count. */
    [[nodiscard]] bool legatoOn() const noexcept;

    /** The held, sounding voice started most recently, or -1 when no key is held. */
    [[nodiscard]] int mostRecentHeldVoice() const noexcept;

    /** The most recently pressed key still held, or -1. */
    [[nodiscard]] int mostRecentHeldKey() const noexcept;

    /** Moves the sounding mono voice to `noteNumber` without restarting its envelope or its modulators. */
    void legatoTo(int noteNumber);

    /**
        noteOn()'s former body: takes a slot within voiceLimit() and starts `noteNumber`.

        `continueFromVoice`, when not -1, is the voice whose envelope and modulators this note takes over.
    */
    void startNote(int noteNumber, float velocity, int continueFromVoice = -1);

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

    /** The pitch a note starting now glides from, or std::nullopt when it should not glide. */
    [[nodiscard]] std::optional<double> glideStartPitch(bool overHeldKey) const noexcept;

    /** Sets `note`'s pitch and glide rate for a note arriving on its midiNote, then makes it the latest started voice. */
    void beginPitch(ActiveNote& note, std::optional<double> glideFrom);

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
    int computeActiveHarmonicCount(const ActiveNote& note, double frequency, bool fundamentalLocked) const;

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
    void retuneHarmonics(ActiveNote& note, double newFrequency);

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
        Renders every active voice over `numSamples` samples into `output`, overwriting it, then
        applies the output stage (mute, polarity, clip).

        `numSamples` is 1..Constants::modulationChunkSamples, and the caller guarantees that no chunk
        boundary or MIDI event falls inside the segment -- which is what lets every chunk-constant
        read happen once here rather than once per sample.

        Mutates exactly as rendering that many samples one at a time would: steps every harmonic,
        advances every envelope, adds the rendered count to each voice's retune counter, and retires
        a voice on the sample its envelope reaches Idle, which is the only place a voice retires.

        Uses the envelope settings resolved by the last processBlock() call. The result is
        unnormalised, and scales with how many harmonics and voices are sounding.
    */
    void renderSegment(double* output, int numSamples);

    /**
        Overwrites output[0..numSamples) with the voice's volume-weighted harmonic sum, stepping its
        recurrence state numSamples times, silencing a harmonic still before its onset and counting
        every onset down by numSamples. Touches nothing else on the note.

        Summation order follows the selected kernel, so output agrees across CPUs to rounding, not
        bit for bit.
    */
    void renderVoiceHarmonics(ActiveNote& note, double* output, int numSamples) const noexcept;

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
        renderSegment() multiplies by the array every sample anyway, while a phase or ratio change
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
        Re-reads the eight envelope parameters into `envelopeSettings`.

        Called once per processBlock(), not per sample or per voice: the parameters are global
        while the envelopes are per-voice, so one resolution per block serves every voice. This
        is also where the sustain parameter's decibels become the linear gain the envelope
        works in -- one conversion per block rather than one per voice per sample.
    */
    void refreshEnvelopeSettings();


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
        The anchor envelope's eight atomics, resolved once by name in the constructor for the
        same reason the tuning five are: no string lookup may reach the audio thread.
    */
    struct AmpEnvelopeParameterPointers
    {
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* hold = nullptr;
        std::atomic<float>* decay = nullptr;
        std::atomic<float>* sustain = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* attackTension = nullptr;
        std::atomic<float>* decayTension = nullptr;
        std::atomic<float>* releaseTension = nullptr;
    };
    AmpEnvelopeParameterPointers ampEnvParams;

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

    // One block's envelope settings, shared by every voice. Refreshed at the top of each
    // processBlock(); before the first one it holds AhdsrEnvelope::Settings' own defaults.
    AhdsrEnvelope::Settings envelopeSettings;

    /**
        The output module's three values, resolved once through the router in the constructor.

        The level is read PER VOICE, which is why the multiply that applies it lives inside the voice
        loop rather than on the sum: a per-voice modulator makes the two stop being equivalent.

        Mute, polarity and the two clips are read VOICELESSLY and stay on the sum, because all are
        oscillator-level gestures -- rhythmically gating the whole oscillator is the wanted effect,
        where gating one note of a chord is not.
    */
    ModulatedRead outputVolume;
    ModulatedRead outputMute;
    ModulatedRead outputPolarity;
    ModulatedRead outputHardClip;
    ModulatedRead outputSoftClip;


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

    // The pitch wheel and its two ranges, resolved once in the constructor.
    std::atomic<float>* pitchBendValue = nullptr;
    DomainStateRegistry::Handle bendUpHandle;
    DomainStateRegistry::Handle bendDownHandle;

    // Refreshed at each modulation chunk, so every voice retunes against one bend per chunk.
    double currentBendSemitones = 0.0;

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

    int samplesSinceLastPeriodicRetune = 0;

    ParameterRegistry& registry;
    DomainStateRegistry& domainState;

    // Held rather than owned: one router serves the whole plugin, and this class is simply the thing
    // that happens to walk samples and so the thing that advances it.
    ModulationRouter& router;

    /**
        Samples left before the next modulation chunk, carried ACROSS blocks rather than reset per
        block.

        That is what anchors the grid to the render rather than to the host's buffer: resetting it
        would make a 64-sample buffer advance modulation twice as often as a 128-sample one, and two
        renders of one preset would stop matching.

        The engine drives the grid rather than the processor because the processor would have to slice
        the MIDI buffer per chunk to do it -- which allocates, and is unworkable at a chunk size of
        one. This is also the only renderer today; the call moves above the engine the moment a second
        one exists.
    */
    int samplesUntilNextChunk = 0;

    // Scratch for one segment, sized to the longest one possible, so the audio thread never allocates.
    std::array<double, Constants::modulationChunkSamples> segmentOutput {};
    std::array<double, Constants::modulationChunkSamples> voiceOutput {};
    std::array<float, Constants::modulationChunkSamples> envelopeGains {};

    // Chosen once in prepareToPlay() from the CPU's features; SSE2 until then, which every x64 CPU runs.
    HarmonicKernels::Function harmonicKernel = HarmonicKernels::renderSse2;

    std::vector<ActiveNote> activeNotes;

    /**
        Publishes the rendered block for analyzers to read.

        Owned by the engine rather than reached through a registry because a tap sits at a fixed,
        architecturally significant point that a consumer already has a typed path to -- there is
        no lookup problem here for an id-keyed registry to solve.
    */
    AudioTap outputTap;

    AmpEnvelopeSource ampEnvelopeSource;

    std::uint64_t nextNoteOnSequence = 0;

    DomainStateRegistry::Handle voiceCountHandle;
    DomainStateRegistry::Handle legatoHandle;

    // Per key, the order it was pressed in, 0 while up; what mono falls back to on a release. Audio thread only.
    std::array<juce::uint32, 128> heldKeySequence {};
    juce::uint32 nextHeldSequence = 1;

    // Whether another key was held when the note being started arrived, which Overlap glides on. Audio thread only.
    bool arrivedOverHeldKey = false;

    // The glide time and its two switches, resolved once in the constructor.
    std::atomic<float>* glideTimeValue = nullptr;
    DomainStateRegistry::Handle glideOverlapHandle;
    DomainStateRegistry::Handle glideScaledHandle;

    // The voice most recently started or moved by legato, whose current pitch the next glide starts from.
    int lastStartedVoice = -1;

    double sampleRate = 44100.0;

    // Counted here and logged by the processor, which owns the log.
    int stealCountThisBlock = 0;

    // Stored by noteOn() for the filter's key tracking, which has no voice of its own.
    std::atomic<int> lastTriggeredNote { 60 };
};