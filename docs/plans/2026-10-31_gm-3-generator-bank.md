# gm-3: Generator bank

⛔ Do not start until gm-2 is finished; order: gm-1 to gm-12.

Runs eight engines against one pool, summing held generators into the host buffer, with the Amp Env toggle.

Design: `docs/plugin-vision.md` §4.2 "Demo slice".

## Status

- **Finished** 2026-10-31, committed as `942d61a`.
- Last completed: chapter 3.
- Next: nothing in this plan.
- Drift: the scale entries stay one shared set, each tap is pushed per segment, and an engine tracks which voices it started so a generator added mid-note stays silent on them.
- Null tests: every baselined case passes except the aliasing case, which needs its hand flip; `two generators, detuned` and the cases with no approved baseline report NEW.
- Benchmark `--compare`: #0 0.36% (+6.2%), #1 1.48% (+11.0%), #2 6.32% (+9.2%), #3 0.40% (+2.2%), #4 6.16% (+4.2%), #5 9.74% (new case).

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/GeneratorBank.h/.cpp` | New: the engines and the render loop. |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | Reads ids through its generator index, and the Amp Env toggle. |
| `src/Generate/Overtone/Inserts/*`, `InsertLibrary.h` | Inserts built with the generator index. |
| `src/PluginProcessor.h/.cpp` | Owns the bank, one tap per generator. |
| `src/Tests/UnitTests/GeneratorBankTests.cpp` | Bank tests. |
| `src/Tests/NullTestRunner.cpp`, `tests/audio/overtone_tests.json`, `tests/presets/` | Two-generator case. |
| `tests/audio/bench_cases.json` | Eight-generator case. |
| `docs/plugin-vision.md` | The VCA seam stays, by the Amp Env decision. |

## Chapter 1: Bank

The render loop leaves the processor and gains a voice loop over held generators.

```cpp
// src/Generate/GeneratorBank.h
/**
    Every generator against one voice pool: dispatches MIDI, walks the chunk grid and renders per voice.

    prepare() is off the audio thread; processBlock() allocates nothing.
*/
class GeneratorBank : private VoicePool::Listener
{
public:
    /** All four references must outlive this. */
    GeneratorBank(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router, GeneratorRoster& roster);

    /** Prepares the pool and every engine, held or not, so adding a generator allocates nothing. */
    void prepareToPlay(double sampleRate, int samplesPerBlock);

    /** Overwrites `buffer` with the held generators' sum and consumes `midi`. */
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    [[nodiscard]] VoicePool& getPool() noexcept { return pool; }
    [[nodiscard]] const AudioTap& getOutputTap(int generator) const noexcept;

private:
    void voiceStarted(int voice, float velocity, int continueFromVoice) override;
    void voiceMoved(int voice) override;

    /** Renders one segment; every held generator's sum lands in `generatorSums`. */
    void renderSegment(int numSamples);

    VoicePool pool;
    std::array<std::unique_ptr<OvertoneEngine>, Constants::generatorSlotCount> engines;
    GeneratorRoster& roster;

    // Scratch for one segment.
    std::array<std::array<double, Constants::modulationChunkSamples>, Constants::generatorSlotCount> generatorSums {};
    std::array<double, Constants::modulationChunkSamples> voiceScratch {};
    std::array<float, Constants::modulationChunkSamples> envelopeGains {};

    int samplesUntilNextChunk = 0;
    int samplesSinceLastPeriodicRetune = 0;
};
```

- [x] Write tests first in `GeneratorBankTests`, rule 1 DSP: two generators with identical settings render exactly twice one, a generator added mid-note starts on the next note, and removing a generator mid-note goes silent without changing the other's samples.
- [x] Move the processor's `renderGenerators()` here and delete it.
- [x] Pass `generator` through every `OvertoneEngine` name lookup: `ParameterConfigs::generatorID()`, `DomainStateConfigs::generatorEntryID()` and `ModulationTargets::generatorTarget()`.
- [x] Give `HarmonicInsert` construction the generator index wherever `InsertLibrary` resolves a curve or parameter id.
- [x] Skip a generator not held with `roster.isHeldAudio()` at segment start, and have `voiceStarted()` start harmonics on held generators only.
- [x] A voice started on a generator added later never sounds on it, by design of the line above.
- [x] Give each generator's tap its own sum.
- [x] Swap the processor's `overtoneEngine` for `generatorBank`, and keep `getGeneratorOutputTap(int generator = 0)`.

## Chapter 2: Amp Env toggle

A modulator must be able to leave the anchor.

```cpp
// OvertoneEngine::renderVoice: the seam stays one multiply, skipped when this generator's toggle is off
const bool followsAnchor = domainState.get(ampEnvHandle, 0) >= 0.5f;
```

- [x] Write the test first in `GeneratorBankTests`: with the toggle off a sounding voice holds level through the release and stops when the anchor retires it.
- [x] Read `oscAmpEnvID` once per segment and skip the multiply.
- [x] Record in vision §6.1's VCA paragraph, in one sentence, that the seam stays per generator behind the Amp Env toggle by the developer's 2026-10-31 choice.

## Chapter 3: Proof

- [x] Add a null case `two generators, detuned` from a new `tests/presets/two_generators.xml`, and leave its baseline unapproved for the developer's listen.
- [x] Add a bench case with 8 generators and 8 voices.
- [x] Run unit and null tests; the existing cases must not move.
- [x] Run the benchmark with `--compare` and record it in Status.
- [x] Update `docs/structure.md`, append the human docs without reading them, run `check_comments.py`, and commit `feat(generate): eight engines over one voice pool`.
