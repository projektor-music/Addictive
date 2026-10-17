# Effects 10 — Distortion

Builds the twelve-mode distortion — analog, pedal, clipping, shaping and folding families — oversampled at its own per-type factor, with pre- and post-filters and a transfer-curve Visualizer.

## Status

- **Finished 2026-10-17.**
- Order: fx-1-daw-limit-research → fx-2-patch-model → fx-3-parameters → fx-4-engine → fx-5-canvas → fx-6-canvas-keyboard → fx-7-filter → fx-8-eq → fx-9-compressor → **fx-10-distortion** → fx-11-chorus → fx-12-delay → fx-13-reverb → fx-14-reverb-special-modes.
- Last completed: chapter 5.
- Next: none; fx-11-chorus is the active plan.
- Null test: `effects_tests.json` #4 and #5 (Distortion) report NEW and stay unapproved for the developer's listen; #0 to #3 still report NEW as before.
- Benchmark (`--compare`, Release, 5800X AVX2+FMA): #0 0.32 %, #1 1.41 %, #2 5.83 %, #3 0.39 %, #4 6.18 % CPU.
- Drift: fx-2 to fx-9 shipped as declared, plus `ManualAnchors` entries for every manual anchor a type's own chapter writes (the orphan check accepts only hand-written anchors), so this effect's anchors must be added the same way.
- Drift found while implementing: Bias adds Bias / 100 before the shaper; `setDistortionOversamplingFactor()` also falls back to 4 for a value outside 1, 2, 4, 8, 16; `DistortionEffect` gained a private `Parameter` enum, the oversampled rate, the fuzz envelope coefficient and the mix and output ramps; and the vision note dates the build 2026-10-17, the day it was built.

## Settled decisions

- Twelve modes in five families: Tube, Tape, Diode · Overdrive, Distortion, Fuzz · Soft Clip, Hard Clip · Asymmetric, Rectify · Wavefold, Sine Fold, leaning dirtier than Phase Plant; bitcrush stays a V2 effect (2026-10-16 grilling).
- Overdrive, Distortion and Fuzz are the three classic pedal categories; Overdrive is the Tube Screamer style (2026-10-16 grilling).
- Character is one per-mode secondary, and the pre/post cuts are fixed 12 dB/oct (2026-10-16 grilling).
- Oversampling is per element type (§18): the distortion's factor is a machine setting, `distortionOversamplingFactor` in `UserSettingsManager` (1, 2, 4, 8 or 16, default 4), read when the processor prepares.
- Oversampling uses `juce::dsp::Oversampling` with polyphase IIR half-band filters at integer latency, and the effect reports that latency so the graph compensates it.
- Order per sample: pre-filters → drive and bias → upsample → shaper → downsample → 10 Hz DC blocker → post-filters → tilt → auto gain → mix with the latency-aligned dry → output.
- Auto gain multiplies by (1/√drive gain)^(Auto Gain/100).
- The mode menu groups the twelve modes in their five families as folders.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Managers/UserSettingsManager.h` / `.cpp` | `distortionOversamplingFactor`. |
| `src/Effects/Distortion/DistortionShapers.h` / `.cpp` | New: the static shapers, pure. |
| `src/Effects/Distortion/DistortionEffect.h` / `.cpp` | New. |
| `src/Effects/Distortion/DistortionVisualizerComponent.h` / `.cpp` | New. |
| `src/Effects/Distortion/DistortionEditorComponent.h` / `.cpp` | New. |
| `src/Effects/Engine/EffectProcessorFactory.cpp`, `src/Effects/Canvas/EffectUi.cpp` | Distortion cases. |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | Shaper tests. |
| `src/Tests/NullTestRunner.cpp`, `tests/audio/effects_tests.json`, `tests/presets/fx_dist_tube.xml`, `tests/presets/fx_dist_fold.xml` | Two null cases. |
| `res/manual/distortion.md`, `res/manual/contents.md` | New chapter. |
| `docs/plugin-vision.md`, `docs/structure.md`, `docs/human-documentation/src/` | See chapter 5. |

---

## Chapter 1 — Shapers and their tests

This chapter pins the static shapers with tests, then implements them.

Testable under rule 1 (DSP math).

### Declaration — `src/Effects/Distortion/DistortionShapers.h`

```cpp
/** The distortion's memoryless curves; `c` is Character as 0..1. Pure and audio-thread safe. */
class DistortionShapers
{
public:
    DistortionShapers() = delete;

    /** Positive half tanh(x); negative half tanh(kx)/k with k = 1 + 2c, so it clips lower and adds even harmonics. */
    [[nodiscard]] static float tube(float x, float c) noexcept;

    /** (2/pi) atan(x (1 + c)): Tape's static half; its hysteresis lives in the effect. */
    [[nodiscard]] static float tapeStatic(float x, float c) noexcept;

    /** Positive 1 - e^(-x(1 + 3c)); negative -0.3 (1 - e^x): a sharp asymmetric bite. */
    [[nodiscard]] static float diode(float x, float c) noexcept;

    /** v / (1 + v^4)^(1/4) with v = x (1 + 4c): Distortion's op-amp clip before its tone filter. */
    [[nodiscard]] static float opAmp(float x, float c) noexcept;

    /** sign(x) (1 - e^(-4|x|)): Fuzz's static half; its gate lives in the effect. */
    [[nodiscard]] static float fuzzStatic(float x) noexcept;

    /** x / (1 + |x|^p)^(1/p), p = 1 + 7c: soft at 0, nearly hard at 1. */
    [[nodiscard]] static float softClip(float x, float c) noexcept;

    /** Linear to 1 - w, quadratic knee to 1 + w, then 1, with w = 0.5 (1 - c); a pure clip at c = 1. */
    [[nodiscard]] static float hardClip(float x, float c) noexcept;

    /** tanh(x + b) - tanh(b), b = 1.5c: zero at rest, ever more even harmonics. */
    [[nodiscard]] static float asymmetric(float x, float c) noexcept;

    /** tanh(c |x| + (1 - c) max(x, 0)): half-wave at 0, full-wave at 1. */
    [[nodiscard]] static float rectify(float x, float c) noexcept;

    /** A triangle fold into -1..1 of v = x + (c - 0.5): 4 |t - floor(t + 0.5)| - 1, t = (v + 1) / 4. */
    [[nodiscard]] static float wavefold(float x, float c) noexcept;

    /** sin((pi / 2) (x + (c - 0.5))). */
    [[nodiscard]] static float sineFold(float x, float c) noexcept;

    /** The mode's static curve, the one the Visualizer draws: Tape, Overdrive and Fuzz without their memory. */
    [[nodiscard]] static float staticCurve(DistortionMode mode, float x, float c) noexcept;
};
```

`staticCurve` maps Overdrive to `tanh(x)` (its clipping path alone) and Distortion to `opAmp`.

### Tests — added to `EffectsDspTests.cpp`

- `beginTest("Hard clip is a pure clip at full character and continuous at its knee")`: `hardClip(2, 1) == 1`, `hardClip(0.3, 0) == 0.3`, and at c = 0.5 the values just either side of 0.75 and 1.25 differ by under 1e-4.
- `beginTest("Wavefold folds back at one")`: `wavefold(1.5, 0.5)` is 0.5 and `wavefold(-1.5, 0.5)` is −0.5, each within 1e-6.
- `beginTest("Tube is asymmetric only with character")`: `tube(-0.8, 0) == -tube(0.8, 0)` and `tube(-0.8, 1) != -tube(0.8, 1)`.
- `beginTest("Asymmetric is silent at rest")`: `asymmetric(0, c)` is 0 within 1e-7 for c in {0, 0.5, 1}.
- `beginTest("Soft clip halves one at zero character")`: `softClip(1, 0)` is 0.5.

### Checkboxes

- [x] Write the tests, then `DistortionShapers`.
- [x] Run `python scripts/run_unit_tests.py --filter "Effects DSP"`; all must pass.
- [x] Commit `feat(effects): distortion shapers`.

---

## Chapter 2 — The processor and its oversampling setting

This chapter renders the distortion.

Not testable beyond chapter 1: verified by the null tests.

### `UserSettingsManager`

Add `int getDistortionOversamplingFactor() const;` and `void setDistortionOversamplingFactor(int value);` beside the oversampling pair, persisted under the JSON key `"distortionOversamplingFactor"` the same way `oversamplingFactor` is, default 4; a read value not in {1, 2, 4, 8, 16} falls back to 4.

### Declaration — `src/Effects/Distortion/DistortionEffect.h`

```cpp
/** The twelve-mode distortion, its shaper run oversampled and its dry path delayed to match. */
class DistortionEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

protected:
    void prepareEffect(double sampleRate, int maximumBlockSize) override;   // builds the oversampler at the setting's factor
    void processEffect(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getEffectLatency() const override { return latency; }

private:
    /** One oversampled sample through the mode's shaper, with the per-channel state the stateful modes keep. */
    [[nodiscard]] float shape(DistortionMode mode, float x, float c, int channel) noexcept;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> dryCopy;                                       // 2 x maximumBlockSize
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
    int latency = 0;

    std::array<SvfCore, 2> preLow, preHigh, postLow, postHigh;              // 12 dB, per channel
    std::array<OnePoleTpt, 2> dcBlocker, tilt;                              // 10 Hz high pass; 1 kHz tilt pair
    std::array<OnePoleTpt, 2> overdriveSplit, toneFilter;                   // run at the oversampled rate
    std::array<float, 2> tapePrevious { 0.0f, 0.0f }, fuzzEnvelope { 0.0f, 0.0f };
};
```

Stateful modes, at the oversampled rate:
- Tape: `raw = tapeStatic(x, c)`; output `raw + 0.15c (raw − previous raw)`.
- Overdrive: `hp` is a 720 Hz first-order high pass of x; output `(x − hp) + tanh(hp)`, then a first-order low pass at 1000 × 6^c Hz.
- Distortion: `opAmp(x, c)`, then a first-order low pass at 20000 × 2^(−5c) Hz.
- Fuzz: an envelope of |x| (first-order, 5 ms) gates `fuzzStatic(x)` by `smoothstep(0, 0.002 + 0.05c, envelope)`.

### Checkboxes

- [x] Add the setting, then write `DistortionEffect`; return it for `EffectType::Distortion` in the factory.
- [x] Commit `feat(effects): distortion processor with per-type oversampling`.

---

## Chapter 3 — Visualizer and window

This chapter draws the curve and builds the window.

Not testable: drawing is verified by eye.

### Declarations

```cpp
/** The current mode's static curve over input −1..1 with Drive and Bias applied, output −1.2..1.2, unity diagonal in grid colour. */
class DistortionVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;   // 128 points
};

/** The distortion's window: the mode menu (five family folders), a 240 x 160 curve, and the eleven knobs in two rows (pre and drive, post and output). */
class DistortionEditorComponent final : public BaseComponent
{
public:
    DistortionEditorComponent(int slot, EffectUiContext& context);
    void resized() override;
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    std::unique_ptr<MenuDropdownComponent> modeMenu;
    std::unique_ptr<DistortionVisualizerComponent> curve;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
};
```

- The mode menu's `MenuNode` tree is five folders — Analog (Tube, Tape, Diode), Pedal (Overdrive, Distortion, Fuzz), Clipping (Soft Clip, Hard Clip), Shaping (Asymmetric, Rectify), Folding (Wavefold, Sine Fold) — each leaf's id the mode's frozen number as text; anchor `dist.mode`.

### Checkboxes

- [x] Write both components; `EffectUi` returns them for `EffectType::Distortion`; `hasOwnManual(Distortion)` answers true.
- [x] Commit `feat(effects): distortion curve and window`.

---

## Chapter 4 — Manual, null tests and verification

This chapter documents the distortion and adds its baselines.

Testable under `ManualCoverageTests` and the null-test harness.

### Null-test recipes

- `fx_dist_tube`: Audio In → Distortion → Audio Out replacing cable 0; Tube; drive 18 dB, character 60 %, post high cut 9 kHz. Case "Distortion: Tube, 18 dB", note 48, 2.0 s, baseline `fx_dist_tube.wav`.
- `fx_dist_fold`: as above with Wavefold, drive 12 dB, character 30 %. Case "Distortion: Wavefold, 12 dB", note 48, 2.0 s, baseline `fx_dist_fold.wav`.

### Checkboxes

- [x] Write `res/manual/distortion.md` (`# Distortion {#dist}`, an entry for `dist.mode` whose Expert band describes every mode in one sentence, and one entry per parameter); add `    - distortion.md` under `effects.md` in `contents.md`.
- [x] Run `python scripts/run_unit_tests.py`; everything that passed before must pass.
- [x] Add both recipes and cases, write both presets, run `effects_tests.json`: earlier cases unchanged, the two new ones NEW and left for the developer's listen, noted in Status.
- [x] Run `python scripts/run_benchmark.py --compare` and record the figures in Status.
- [x] Commit `feat(effects): distortion manual and null cases`.

---

## Chapter 5 — Documentation

This chapter records the distortion and its setting.

Not testable: documentation.

### Checkboxes

- [x] Append to `docs/plugin-vision.md` §18: "The distortion's factor is the first per-type one, `distortionOversamplingFactor` (built 2026-10-16)."
- [x] Add the new files to `docs/structure.md`, one line each.
- [x] Write the human-documentation mirror docs, recording the five families and why Overdrive is modelled as a split clean-low / clipped-high path (it keeps dynamics and its mid hump).
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan finished in Status, make fx-11 active, and commit `docs: distortion structure and its oversampling setting`.
