# gm-2: Voice pool

⛔ Do not start until gm-1 is finished; order: gm-1, gm-2, gm-3, gm-4, gm-5, gm-6, gm-7, gm-8, gm-9, gm-10, gm-11, gm-12.

Moves note lifetime out of `OvertoneEngine` so voice N of every generator is one note.

Design: `docs/plugin-vision.md` §4.2 "Demo slice".

## Status

- **Finished** 2026-10-31, committed as `a000443` and `3a73938`.
- Last completed: chapter 2.
- Next: nothing in this plan.
- Drift: the chunk grid and the periodic-retune counter live in the render loop, not the pool, so gm-3's bank holds both; `NullTestRunner.cpp` and `ScreenshotTestRunner.cpp` needed no change.
- Null tests: every baselined case matches gm-1's result; the aliasing case fails the same way without its hand flip, and cases with no approved baseline report NEW.
- Benchmark `--compare`: #0 0.32% (-5.6%), #1 1.29% (-3.4%), #2 5.85% (+1.0%), #3 0.38% (-2.8%), #4 6.11% (+3.2%).

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/VoicePool.h/.cpp` | New: notes, keys, stealing, legato, glide, the anchor envelope per voice. |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | Loses all of the above and gains the voice-event API. |
| `src/PluginProcessor.h/.cpp` | Owns the pool and forwards through a thin render call. |
| `src/Tests/UnitTests/OvertoneEngine*Tests.cpp`, `AudioTapTests.cpp`, `OvertoneNyquistTests.cpp` | Drive the pool plus one engine through a shared helper. |
| `src/Tests/UnitTests/GeneratorBankTests.cpp` | Pool behaviour. |
| `src/Tests/NullTestRunner.cpp`, `src/Tests/ScreenshotTestRunner.cpp` | Follow the new owner. |
| `docs/structure.md`, `docs/human-documentation/` | Sync. |

## Chapter 1: The pool

The allocator, held keys, legato, glide and the envelope are one note's lifetime and have nothing to do with harmonics.

```cpp
// src/Generate/VoicePool.h
/**
    The fixed pool of notes every generator renders against, so a voice index names one note everywhere.

    prepare() allocates and runs off the audio thread; everything else is audio thread and allocates nothing.
*/
class VoicePool
{
public:
    /** One note's lifetime; harmonic state lives in each generator, at the same index. */
    struct Voice
    {
        int midiNote = 0;
        double pitch = 0.0;
        double glideRate = 0.0;
        int voiceIndex = 0;
        bool isActive = false;
        bool isHeld = false;
        AhdsrEnvelope envelope;
        std::uint64_t noteOnSequence = 0;
    };

    /** Told of what the pool does to a voice, on the audio thread. */
    class Listener
    {
    public:
        virtual ~Listener() = default;

        /** `voice` starts; `continueFromVoice` is the voice it takes over, or -1. */
        virtual void voiceStarted(int voice, float velocity, int continueFromVoice) = 0;

        /** `voice` moved to a new pitch without restarting. */
        virtual void voiceMoved(int voice) = 0;
    };

    /** Resolves every handle; all three references must outlive this. */
    VoicePool(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router);

    /** Allocates `maxNotes` voices. Off the audio thread. */
    void prepare(double sampleRate, int maxNotes);

    /** Silences every voice, keeping the pool size. */
    void clear();

    /** The one listener, set before prepare(). */
    void setListener(Listener* newListener) noexcept { listener = newListener; }

    void noteOn(int noteNumber, float velocity);
    void noteOff(int noteNumber);

    /** Advances the anchor's parameters, the router and glides at a chunk boundary, publishing envelope levels first. */
    void advanceChunk(int chunkLength);

    /** Re-reads the eight envelope parameters; once per block. */
    void refreshEnvelopeSettings();

    /** Fills `gains` with `voice`'s next `numSamples` envelope levels and retires it when the envelope reaches Idle. */
    void stepEnvelope(int voice, float* gains, int numSamples) noexcept;

    /** Pointers to every voice, in pool order. */
    [[nodiscard]] Voice& voice(int index) noexcept { return voices[(size_t) index]; }
    [[nodiscard]] const Voice& voice(int index) const noexcept { return voices[(size_t) index]; }
    [[nodiscard]] int size() const noexcept { return (int) voices.size(); }

    /** The pitch wheel's semitones at this chunk. */
    [[nodiscard]] double getBendSemitones() const noexcept { return currentBendSemitones; }

    [[nodiscard]] int getStealCountThisBlock() const noexcept { return stealCountThisBlock; }
    void beginBlock() noexcept { stealCountThisBlock = 0; }
    [[nodiscard]] const std::atomic<int>& getLastTriggeredNote() const noexcept { return lastTriggeredNote; }
    [[nodiscard]] AmpEnvelopeSource& getAmpEnvelopeSource() noexcept { return ampEnvelopeSource; }

    // Moved from OvertoneEngine unchanged.
    [[nodiscard]] static double bendSemitones(float bend, int upRange, int downRange) noexcept;
    [[nodiscard]] static double glideRatePerSample(double fromPitch, double toPitch, float glideMs, bool scaled, double sampleRate) noexcept;
    [[nodiscard]] static std::optional<double> glideOrigin(bool glideOn, bool overlapOnly, bool overHeldKey,
                                                           bool previousActive, double previousPitch, int previousNote) noexcept;
    [[nodiscard]] static double advanceGlide(double pitch, double target, double rate, int samples) noexcept;

private:
    // Moved from OvertoneEngine with their bodies and comments: allocateNote(), voiceLimit(), monoLegato(),
    // legatoOn(), mostRecentHeldVoice(), mostRecentHeldKey(), legatoTo(), startNote(), glideStartPitch(),
    // beginPitch(), and every member they read.
};
```

```cpp
// OvertoneEngine, the new surface
OvertoneEngine(int generator, VoicePool& pool, ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router);

/** Sizes one harmonic state per pool voice and cooks. Off the audio thread. */
void prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes);

/** Starts this generator's harmonics on pool voice `voice`. */
void startVoice(int voice, float velocity);

/** Retunes `voice` after the pool moved it. */
void moveVoice(int voice);

/** Recooks when the chain changed; once per block, before any note event. */
void beginBlock();

/** Retunes voices whose tuning moved; once per segment. */
void beginSegment();

/** Overwrites `output[0..numSamples)` with `voice`'s gained harmonic sum; `envelopeGains` is that voice's anchor. */
void renderVoice(int voice, const float* envelopeGains, double* output, int numSamples);

/** Applies mute, polarity and clip to `sum` in place, one sample set per voice. */
void applyOutputStage(double* output, int numSamples) const noexcept;

/** Pushes `numSamples` of this generator's sum to the tap; once per block. */
void publishTap(const float* samples, int numSamples);
```

- [x] Write pool tests first in `GeneratorBankTests`, rule 1 state transitions: stealing prefers a releasing voice, a lowered limit spares upper slots, mono legato moves the voice, and retiring happens only at Idle.
- [x] Rename `OvertoneEngine::ActiveNote` fields out as above, keeping the harmonic fields in a struct `VoiceHarmonics`, indexed by voice, with `frequency`, gain cache, phase roll and retune fields.
- [x] Move the clip, mute and polarity application from the sum into `applyOutputStage()`, called per voice, because the matrix is per voice; this makes a clip per note, which `tests/audio` cases do not exercise.
- [x] Add a test helper `src/Tests/UnitTests/TestVoiceRig.h` holding a pool and one engine with a `render(buffer, midi)` loop, and port every engine test to it.
- [x] Delete `OvertoneEngine::processBlock()`, since the render loop lives in the processor for this plan and moves to the bank in gm-3.
- [x] In `AddictiveAudioProcessor::processBlock`, replace the `overtoneEngine.processBlock` line with a private `renderGenerators(subBlock, subBlockMidi)` holding the loop that was `OvertoneEngine::processBlock`, sample positions, MIDI dispatch and chunk handling unchanged.
- [x] Keep every comment that still applies and relocate the rest per the code-comment rules.
- [x] Update `EffectsEngine`'s construction to take `pool.getLastTriggeredNote()`.

## Chapter 2: Proof

The split must be silent: not testable beyond the existing suites.

- [x] Run unit tests and null tests; a changed null case is a bug here, not an approval.
- [x] Run the benchmark with `--compare` and record it in Status.
- [x] Update `docs/structure.md`, add *voice pool* to `docs/glossary.md`, append the human docs without reading them, and run `check_comments.py` and `check_doc_links.py`.
- [x] Commit `refactor(generate): one voice pool under the engine`.
