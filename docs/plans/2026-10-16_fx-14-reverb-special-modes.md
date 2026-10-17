# Effects 14 — Reverb special modes

Adds the reverb's Shimmer, Gated and Reverse modes with their tonalities, then closes the set with the Effects tab's screenshot key.

## Status

- **Finished 2026-10-17; the effects set fx-1..fx-14 is finished.**
- Order: fx-1-daw-limit-research → fx-2-patch-model → fx-3-parameters → fx-4-engine → fx-5-canvas → fx-6-canvas-keyboard → fx-7-filter → fx-8-eq → fx-9-compressor → fx-10-distortion → fx-11-chorus → fx-12-delay → fx-13-reverb → **fx-14-reverb-special-modes**.
- Last completed: chapter 4.
- Next: none; no plan of the set remains.
- Null test: `effects_tests.json` #12 and #13 (Shimmer, Reverse) report NEW and stay unapproved for the developer's listen, as #0 to #11 still do; the three earlier files report as before.
- Screenshot: `EffectsCanvas` approved as the new fourth key; the three earlier keys passed unchanged, so none was re-approved.
- Benchmark (`--compare --record`, Release, 5800X AVX2+FMA): #0 0.34 %, #1 1.33 %, #2 5.79 %, #3 0.39 %, #4 5.91 % CPU, now the recorded baseline.
- pluginval: passed at strictness 5.
- Drift: fx-2 to fx-13 shipped as declared, plus `ManualAnchors` entries for every manual anchor a type's own chapter writes (the orphan check accepts only hand-written anchors); `ReverbCore` normalises each FDN group's output by the root of 1 - g^2 and reads reflections from its pre-delay line, and `ReverbEffect::settingsFrom()` is the shared parameter mapping.
- Drift found while implementing: the screenshot showed every effect face empty, because `PanelComponent::resized()` hid the face's children before they were placed, so `EffectFaceComponent::resized()` now runs the base pass last and the screenshot ran a second time to approve the fixed picture; a tap's envelope reads u = tap / (count - 1), so Snap's last tap reaches zero; Shimmer feeds the long group's mean, not its sum; the tap modes' right channel runs its own four diffusers, `rightTapDiffusers`, beside `inputDiffusers` on the left; and `ReverbCore` gained `tapLengthMs()`, `rebuildTaps()`, `resetFdn()` and the shifter, tap and tone members.

## Settled decisions

- Shimmer is the FDN with a pitch shifter in its feedback loop; Gated and Reverse are dense tap networks, flat-then-cut and rise-then-cut (2026-10-16 grilling).
- Tonalities: Shimmer — Octave, Fifth, Choir, Crystal; Gated — Snap, Punch, Drum, Long; Reverse — Swell, Suck, Ghost, Rise (2026-10-16 grilling).
- In Gated and Reverse, Decay is the gate or swell length, clamped to 50–2000 ms (2026-10-16 grilling).
- Shimmer runs on Hall's lines; its shifted signal is taken from the long group's sum and fed back into the long group at Shimmer Amount × 0.5.
- The pitch shifter is a two-grain granular shifter (80 ms Hann grains half a grain apart, 0.2 s buffer); Choir runs two, +12 and +19 semitones, mixed 0.6 / 0.4.
- The tap network is 48 taps per channel spread evenly over the length with ±4 % deterministic jitter (seeds 1234 left, 5678 right), its gains shaped by the tonality and normalised to unit energy, then the four input diffusers and the late cuts; Early/Late is ignored there.
- The developer approved a fourth screenshot key for the Effects tab (2026-10-16).

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Dsp/GranularPitchShifter.h` / `.cpp` | New. |
| `src/Effects/Reverb/ReverbVoicings.h` / `.cpp` | Shimmer and tap voicings. |
| `src/Effects/Reverb/ReverbCore.h` / `.cpp` | Shimmer injection and the tap network. |
| `src/Effects/Reverb/ReverbVisualizerComponent.cpp`, `ReverbEditorComponent.cpp` | The three modes. |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | Shifter and tap tests. |
| `src/Tests/NullTestRunner.cpp`, `tests/audio/effects_tests.json`, `tests/presets/fx_reverb_shimmer.xml`, `tests/presets/fx_reverb_reverse.xml` | Two null cases. |
| `src/Tests/ScreenshotTestRunner.cpp`, `tests/screenshots/EffectsCanvasComponent/` | The Effects key. |
| `res/manual/reverb.md` | The three modes. |
| `docs/conventions.md`, `docs/plugin-vision.md`, `docs/structure.md`, `docs/human-documentation/src/Effects/` | See chapter 4. |

---

## Chapter 1 — Shifter, tap shapes and their tests

This chapter pins the shifter's pitch and the tap envelopes with tests, then implements them.

Testable under rule 1 (DSP math).

### Declaration — `src/Effects/Dsp/GranularPitchShifter.h`

```cpp
/** A two-grain granular pitch shifter, one channel. Audio-thread safe after prepare(). */
class GranularPitchShifter
{
public:
    static constexpr double grainSeconds = 0.08;
    static constexpr double bufferSeconds = 0.2;

    void prepare(double sampleRate);
    void reset() noexcept;
    void setSemitones(float semitones) noexcept;   // ratio = 2^(semitones / 12)
    [[nodiscard]] float process(float input) noexcept;

private:
    std::vector<float> buffer;
    int writeIndex = 0;
    double readOffset = 0.0;    // grain phase 0..grainSamples, advancing by (1 - ratio) per sample
    double ratio = 1.0, grainSamples = 0.0;
};
```

Two read heads sit `readOffset` and `readOffset + grainSamples / 2` (mod `grainSamples`) behind the write head, read with linear interpolation, each weighted by a Hann window of its own phase, so the weights always sum to 1.

### Voicing additions — `ReverbVoicings.h`

```cpp
/** A Shimmer tonality: a space voicing plus its intervals. */
struct ShimmerVoicing
{
    ReverbVoicing base;
    float semitonesA;
    float semitonesB;   // 0 for one shifter
    float mixB;         // the second shifter's share, 0 for one
};

/** A Gated or Reverse tonality's tap envelope over u = 0..1 across the length. */
struct TapVoicing
{
    bool reverse;           // true: gain = u^exponent; false: rise, flat, fade
    float riseEnd;          // gated: linear rise from 0 to here
    float fadeStart;        // gated: linear fade from here to 0 at u = 1
    float exponent;         // reverse
    float diffusionScale;
    float toneHz;           // the taps' low-pass corner
    bool alternateSign;     // Ghost's hollow, flipping taps
};

/** Shimmer's tonality `index`, clamped. */
[[nodiscard]] static const ShimmerVoicing& shimmerVoicing(int index) noexcept;

/** Gated's or Reverse's tonality `index`, clamped. */
[[nodiscard]] static const TapVoicing& tapVoicing(ReverbMode mode, int index) noexcept;

/** Tap `tap`'s gain (before normalising) for `voicing` among `count` taps. */
[[nodiscard]] static float tapEnvelope(const TapVoicing& voicing, int tap, int count) noexcept;
```

`shape()` gains Shimmer as Hall's row with diffusion scale 1.3 and mod scale 1.2, and Gated and Reverse as Plate's lines (unused) with 0 taps; `tonalityCount` answers 4 for all three.

| Shimmer | base (erTone, erTime, shortRatio, shortMix, damping, bass, mod, diffusion) | semitones A | semitones B | mix B |
|---|---|---|---|---|
| Octave | 8000, 1.0, 0.6, 0.10, 0.8, 1.0, 1.2, 1.2 | +12 | 0 | 0 |
| Fifth | 8000, 1.0, 0.6, 0.10, 0.8, 1.0, 1.2, 1.2 | +7 | 0 | 0 |
| Choir | 6000, 1.1, 0.7, 0.05, 1.0, 1.1, 1.5, 1.3 | +12 | +19 | 0.4 |
| Crystal | 12000, 1.0, 0.7, 0.05, 0.5, 0.8, 1.0, 1.3 | +24 | 0 | 0 |

| Mode | Tonality | reverse | riseEnd | fadeStart | exponent | diffusion | toneHz | alternate |
|---|---|---|---|---|---|---|---|---|
| Gated | Snap | no | 0 | 0.95 | — | 0.8 | 12000 | no |
| Gated | Punch | no | 0.1 | 0.90 | — | 0.8 | 9000 | no |
| Gated | Drum | no | 0 | 0.70 | — | 1.0 | 7000 | no |
| Gated | Long | no | 0 | 0.85 | — | 1.0 | 10000 | no |
| Reverse | Swell | yes | — | — | 1 | 1.0 | 10000 | no |
| Reverse | Suck | yes | — | — | 3 | 0.8 | 9000 | no |
| Reverse | Ghost | yes | — | — | 0.5 | 1.4 | 8000 | yes |
| Reverse | Rise | yes | — | — | 2 | 1.0 | 14000 | no |

### Tests — added to `EffectsDspTests.cpp`

- `beginTest("The shifter raises a sine an octave")`: a 440 Hz sine through +12 semitones at 48 kHz; after 0.3 s, the zero-crossing rate over the next 0.5 s gives 880 Hz ± 2 %.
- `beginTest("Gated taps cut at the end and reverse taps rise")`: Snap's last of 48 taps is below 0.05 × its first; Swell's 48 gains strictly increase.
- `beginTest("Reverb tonality lists match the menu in every mode")`: the fx-13 count test widened to all nine modes.

### Checkboxes

- [x] Write the tests, then `GranularPitchShifter` and the voicing additions.
- [x] Run `python scripts/run_unit_tests.py --filter "Effects DSP"`; all must pass.
- [x] Commit `feat(effects): granular pitch shifter and reverb tap envelopes`.

---

## Chapter 2 — The three modes in the core and surfaces

This chapter renders Shimmer, Gated and Reverse and shows them.

Not testable beyond chapter 1: drawing by eye, audio by the null tests.

### `ReverbCore` changes

- Private members added: `std::array<GranularPitchShifter, 2> shifters;`, two `juce::dsp::DelayLine<float, None>` tap buffers of 2.1 s, `std::array<std::array<float, 48>, 2> tapSamples, tapGains;` rebuilt when the length, mode or tonality changes (no allocation: fixed arrays).
- Shimmer: route as Hall, then each sample feed `shimmer × 0.5 × (shifterA + mixB × (shifterB − shifterA))` of the long group's mono sum into the long group's input; set the shifters' semitones from `shimmerVoicing(tonality)`.
- Gated and Reverse: wet = the tap network's output per channel (after its diffusers at `0.6 × diffusion × diffusionScale`, its `toneHz` low pass and the late cuts), skipping early reflections and the FDN, whose state is reset when the mode switches into these.
- `tailLevel` answers the tap envelope for these two modes.
- The fx-13 fallback of modes 6–8 to Hall is removed.

### Surfaces

- The editor's mode menu lists all nine modes; the Shimmer Amount knob shows only in Shimmer.
- The visualizer draws Gated and Reverse as 48 bars of their tap gains across the length.

### Checkboxes

- [x] Make the core and surface changes.
- [x] Commit `feat(effects): Shimmer, Gated and Reverse reverb modes`.

---

## Chapter 3 — Manual, null tests, screenshot and verification

This chapter documents the three modes, adds their baselines and the Effects screenshot, and checks everything once.

Testable under `ManualCoverageTests`, the null-test harness and the screenshot suite.

### Null-test recipes

- `fx_reverb_shimmer`: Audio In → Reverb → Audio Out replacing cable 0; Shimmer / Octave; decay 4000 ms, shimmer 60 %, mix 40 %. Case "Reverb: Shimmer, octave", note 60, 4.0 s, baseline `fx_reverb_shimmer.wav`.
- `fx_reverb_reverse`: Reverse / Swell; decay 600 ms, mix 50 %. Case "Reverb: Reverse, swell", note 60, 2.0 s, baseline `fx_reverb_reverse.wav`.

### Screenshot entry

In `ScreenshotTestRunner::registerEntries()`, after the generator entry, an entry `{ "EffectsCanvasComponent", "EffectsCanvas", 1200, 400, ... }` whose lambda: resets the patch, moves Audio In to (−420, 0) and Audio Out to (420, 0), disconnects cable 0, adds a Filter at (−200, −110), a Reverb at (20, −110) and a Compressor at (20, 110), cables Audio In → Filter → Reverb → Audio Out and Filter → Compressor → Audio Out, mutes the Compressor's output cable, and returns an `EffectsCanvasComponent` over a function-local static `EffectUiContext` (no modulation, no floating layer) at zoom 1 and pan (0, 0).

### Checkboxes

- [x] Add the three modes' entries to `res/manual/reverb.md`'s `reverb.mode` and `reverb.tonality` bands.
- [x] Run `python scripts/run_unit_tests.py`; everything that passed before must pass.
- [x] Add both recipes and cases, write both presets, run `effects_tests.json`: earlier cases unchanged, the two new ones NEW and left for the developer's listen, noted in Status.
- [x] Run the three earlier null-test files; every case must report what it did before.
- [x] Add the screenshot entry; run `python scripts/run_screenshot_tests.py` once — this is the set's one screenshot run — approve the new `EffectsCanvas` baseline with `--approve EffectsCanvas`, and re-approve any earlier key only if its change was caused by this set and looks right, noting each in Status.
- [x] Run `python scripts/run_benchmark.py --compare --record` and record the figures in Status.
- [x] Run `python scripts/run_pluginval.py`; it must pass at strictness 5.
- [x] Commit `feat(effects): reverb special-mode manual, null cases and the Effects screenshot`.

---

## Chapter 4 — Documentation and closing the set

This chapter records the last effect and marks the Effects tab built.

Not testable: documentation.

### Checkboxes

- [x] In `docs/conventions.md` → Testing rule 3, append "A fourth key, `EffectsCanvas`, was approved by the developer on 2026-10-16 for the Effects tab."
- [x] Append to `docs/plugin-vision.md` §21 item 9: "**Status 2026-10-16 -- BUILT** by the fx-1..fx-14 plan set."
- [x] Add the new files to `docs/structure.md`, one line each.
- [x] Write the human-documentation mirror docs, recording why Gated and Reverse are tap networks (latency-free, the classic way to fake a reverse in real time).
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan and the set finished in Status, and commit `docs: effects set finished`.
