# Engine 1 — Segment rendering

Renders each voice over a whole segment between events instead of one sample across all voices, bit-identically, so that plan 2's SIMD kernel has a loop to replace.

Plan 1 of 2 in the engine-optimisation set; `2026-10-06_engine-2-simd-kernels.md` follows it.

## Status

- **FINISHED 2026-10-06**; `2026-10-06_engine-2-simd-kernels.md` is now the active plan.
- **Last completed:** chapter 2.
- **Next:** nothing; plan finished.
- **Drift:** none; validated against the code on 2026-10-06.
- **Null tests before:** overtone #0–#6 PASS 0.000000; aliasing #0 FAIL 0.552892 (needs the hand-flipped flag); modulation #0 NEW, #1 PASS 0.000000, #2 NEW, #3 PASS 0.000000.
- **Benchmark before (CPU / worst block):** #0 1.60% / 2.78%; #1 8.55% / 14.95%; #2 39.68% / 64.44%; #3 1.91% / 7.35%; #4 39.74% / 65.23%.
- **Null tests after:** identical to before, every PASS at RMS 0.000000.
- **Benchmark after (CPU / worst block):** #0 1.17% / 2.24%; #1 6.12% / 10.81%; #2 29.57% / 41.69%; #3 1.19% / 5.75%; #4 29.62% / 37.37%.
- **Unit tests:** all pass except `UserSettingsManager`'s standalone-default check, which reads this machine's saved settings and fails without the engine change too.

## Settled decisions

- The optimisation is un-deferred because the 8 oscillator slots after the demo will multiply the audio load by 8, before effects are added.
- The algorithm stays the same two-pole recurrence in `double`; the developer likes the sound and only wants it faster.
- This plan must stay bit-identical: every null case that passes today passes at RMS 0.000000.
- A segment ends at the next modulation chunk boundary, the next MIDI event, or the block end, whichever comes first, because every tuning, gain and output-stage input is constant between those points.
- Cross-oscillator per-sample FM evaluation (vision M4) does not constrain this, since it only exists once the oscillator matrix is built, post-demo.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/OvertoneEngine.h` | `readSample()` removed; `renderSegment()`, `renderVoiceHarmonics()` and three scratch arrays added; comments naming `readSample()` updated. |
| `src/Generate/Overtone/OvertoneEngine.cpp` | `processBlock()` walks segments; `readSample()` becomes `renderSegment()`. |
| `src/Core/Parameters/ParameterConfigs.h` | `PitchUpdateStrategy` comment describes checks per segment. |
| `src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp`, `OvertoneEngineTapTests.cpp`, `OvertoneEngineVoiceTests.cpp`, `OvertoneNyquistTests.cpp` | Comments naming `readSample()` renamed. |
| `docs/conventions.md`, `docs/glossary.md`, `docs/structure.md`, `docs/plugin-vision.md` | `readSample()` mentions renamed to `renderSegment()`. |
| `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` | One appended line. |

---

## Chapter 1 — Segment rendering

This chapter swaps the sample-outer, voice-inner loop for a voice-outer loop over each segment, keeping every addition in the same order.

Not unit-testable: it is a behaviour-preserving restructure, verified bit-for-bit by the null tests.

### Declarations — `OvertoneEngine.h`

Delete the public `double readSample();` and its comment. Add to the private section, beside `retuneNotesWhoseTuningMoved()`:

```cpp
    /**
        Renders every active voice over `numSamples` samples into `output`, overwriting it, then
        applies the output stage (mute, polarity, clip).

        `numSamples` is 1..Constants::modulationChunkSamples, and the caller guarantees that no chunk
        boundary or MIDI event falls inside the segment -- which is what lets every chunk-constant
        read happen once here rather than once per sample.

        Mutates exactly as rendering that many samples one at a time would: steps every harmonic,
        advances every envelope, adds the rendered count to each voice's retune counter, and retires
        a voice on the sample its envelope reaches Idle, which is the only place a voice retires.
    */
    void renderSegment(double* output, int numSamples);

    /**
        Overwrites output[0..numSamples) with the voice's volume-weighted harmonic sum, stepping its
        recurrence state numSamples times. Touches nothing else on the note.
    */
    void renderVoiceHarmonics(ActiveNote& note, double* output, int numSamples) const noexcept;
```

Add beside `samplesUntilNextChunk`:

```cpp
    // Scratch for one segment, sized to the longest one possible, so the audio thread never allocates.
    std::array<double, Constants::modulationChunkSamples> segmentOutput {};
    std::array<double, Constants::modulationChunkSamples> voiceOutput {};
    std::array<float, Constants::modulationChunkSamples> envelopeGains {};
```

### `processBlock()` sample loop

The chunk-advance body and the MIDI dispatch stay exactly as they are; only the loop around them changes.

```cpp
const int numSamples = buffer.getNumSamples();
int sample = 0;

while (sample < numSamples)
{
    if (samplesUntilNextChunk <= 0)
    {
        // Unchanged body, with `remaining = numSamples - sample`.
    }

    while (midiIterator != midiEnd && (*midiIterator).samplePosition == sample)
    {
        // Unchanged note-on / note-off dispatch.
    }

    // Retune check: the existing switch, see below.

    int segmentEnd = juce::jmin(numSamples, sample + samplesUntilNextChunk);
    if (midiIterator != midiEnd && (*midiIterator).samplePosition > sample)
        segmentEnd = juce::jmin(segmentEnd, (*midiIterator).samplePosition);

    const int length = segmentEnd - sample;
    renderSegment(segmentOutput.data(), length);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < length; ++i)
            buffer.setSample(channel, sample + i, (float) segmentOutput[(size_t) i]);

    samplesUntilNextChunk -= length;
    sample = segmentEnd;
}
```

- The `--samplesUntilNextChunk;` per-sample line is deleted; the subtraction of `length` replaces it.
- `SampleAccurate` calls `retuneNotesWhoseTuningMoved()` at every segment start, which is every point a tuning input can move.
- `Periodic` becomes: if `samplesSinceLastPeriodicRetune >= ParameterConfigs::pitchRetunePeriodSamples`, reset it to 0 and retune; after `renderSegment()`, add `length` to it.

### `renderSegment()` body

```cpp
std::fill(output, output + numSamples, 0.0);

for (auto& note : activeNotes)
{
    if (! note.isActive)
        continue;

    // Envelope first, so a voice that reaches Idle mid-segment renders only up to that sample.
    int rendered = numSamples;
    for (int s = 0; s < numSamples; ++s)
    {
        envelopeGains[(size_t) s] = note.envelope.nextSample(envelopeSettings);
        if (! note.envelope.isActive())
        {
            rendered = s + 1;
            break;
        }
    }

    // The existing one-entry decibel cache, read once per segment.
    // ... volumeDb / volumeGain lines moved unchanged from readSample() ...

    renderVoiceHarmonics(note, voiceOutput.data(), rendered);

    for (int s = 0; s < rendered; ++s)
        output[s] += voiceOutput[(size_t) s] * (double) envelopeGains[(size_t) s] * (double) note.volumeGain;

    if (! note.envelope.isActive())
        note.isActive = false;

    note.samplesSinceLastRetune += (std::uint64_t) rendered;
}
```

- Mute, polarity, hard clip and soft clip are each read once after the voice loop, then applied per sample exactly as `readSample()` applied them: muted writes `0.0`, otherwise `clipped(output[s] * sign, hardOn, softOn)`.
- The `==== THE PER-VOICE GAIN POINT ====` block and its comments move with the multiplication; the voice-retirement and mute comments move with their lines.
- `renderVoiceHarmonics()` is the old inner loop, sample-outer and harmonic-inner, so every sum keeps its order:

```cpp
for (int s = 0; s < numSamples; ++s)
{
    double noteOut = 0.0;
    for (int h = 0; h < note.activeHarmonicCount; ++h)
    {
        const double y = note.recurrenceCoefficients[h] * note.lastSample[h] - note.secondLastSample[h];
        note.secondLastSample[h] = note.lastSample[h];
        note.lastSample[h] = y;
        noteOut += y * note.volumes[h];
    }
    output[s] = noteOut;
}
```

`renderVoiceHarmonics()` is `const` but writes through `note`, which is a reference into `activeNotes` passed in by the caller.

### Checkboxes

- [x] Run `python scripts/run_null_tests.py` on `tests/audio/overtone_tests.json`, `overtone_aliasing_tests.json` and `modulation_tests.json`, and write each case's outcome and RMS into this Status.
- [x] Run `python scripts/run_benchmark.py --compare` and write the five CPU figures into this Status.
- [x] Add the declarations and scratch arrays above to `OvertoneEngine.h`, and delete `readSample()` from its public section.
- [x] Implement `renderSegment()` and `renderVoiceHarmonics()` in `OvertoneEngine.cpp` where `readSample()` was, moving its comments with the lines they describe.
- [x] Rewrite the `processBlock()` sample loop as specified.
- [x] Update the `PitchUpdateStrategy` comment in `ParameterConfigs.h`: SampleAccurate checks at every segment start (each chunk boundary and each MIDI event), Periodic at the first segment start after `pitchRetunePeriodSamples` have elapsed.
- [x] Rename every `readSample()` mention in `src/` comments to `renderSegment()`, rewording where "per sample" no longer holds (`grep -rn readSample src`).
- [x] Re-run the three null-test files: every PASS must still read RMS 0.000000, and the FAIL/NEW cases must match the Status record.
- [x] Run `python scripts/run_unit_tests.py`; every suite must pass.
- [x] Run `python scripts/run_benchmark.py --compare` and write the new figures into Status beside the old ones.
- [x] Commit `perf(engine): render voices per segment instead of per sample`.

---

## Chapter 2 — Documentation

This chapter keeps every doc naming the rendering function accurate.

Not testable: documentation.

### Checkboxes

- [x] Rename `readSample()` to `renderSegment()` in `docs/conventions.md`, `docs/glossary.md`, `docs/structure.md` and `docs/plugin-vision.md` (`grep -rn readSample docs --include=*.md`, skipping `docs/lessons.md`, `docs/human-documentation/` and `docs/plans/`).
- [x] Append one line to `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`, without reading it: "On 2026-10-06 `readSample()` became `renderSegment()`, which renders each voice over a whole segment between chunk boundaries and MIDI events, bit-identically, so the harmonic loop could be vectorised."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan finished in Status, change `2026-10-06_engine-2-simd-kernels.md`'s banner to say it is now the active plan, and commit `docs: segment rendering replaces readSample`.
