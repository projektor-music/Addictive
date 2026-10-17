# Effects 9 — Compressor

Builds the single-band compressor with downward and upward compression, four character modes, a sidechain input and an editable transfer-curve graph.

## Status

- **Finished 2026-10-17.**
- Order: fx-1-daw-limit-research → fx-2-patch-model → fx-3-parameters → fx-4-engine → fx-5-canvas → fx-6-canvas-keyboard → fx-7-filter → fx-8-eq → **fx-9-compressor** → fx-10-distortion → fx-11-chorus → fx-12-delay → fx-13-reverb → fx-14-reverb-special-modes.
- Last completed: chapter 5.
- Next: none; fx-10-distortion is the active plan.
- Null test: `effects_tests.json` #2 and #3 (Compressor) report NEW and stay unapproved for the developer's listen; #0 and #1 still report NEW as before.
- Benchmark (`--compare`, Release, 5800X AVX2+FMA): #0 0.30 %, #1 1.26 %, #2 5.62 %, #3 0.38 %, #4 5.65 % CPU.
- Drift: fx-2 to fx-8 shipped as declared, plus `ManualAnchors` entries for every manual anchor a type's own chapter writes (the orphan check accepts only hand-written anchors), so this effect's anchors must be added the same way.
- Drift found while implementing: Glue's release reaches its x3 at 12 dB of reduction; a ratio handle dragged to or past its threshold sets the ratio to 20; `CompressorGraphComponent` gained private `currentSettings()`, `plotArea()`, `handleCentre()` and `rowOf()`; and the grilling recorded no reason for multiband being its own effect, so the mirror records the decision alone.

## Settled decisions

- Single band, downward and upward compression in every mode; modes Clean, Glue, FET, Opto; detector Internal, Sidechain or both; multiband is a later effect of its own; no lookahead (2026-10-16 grilling).
- The graph shows each mode's curve with both segments, editable (both thresholds and both ratios) in the window and display-only on the face (2026-10-16 grilling).
- The detector is feed-forward: low cut, then peak (Clean, FET) or 10 ms RMS (Glue, Opto), then stereo link, in dB.
- The gain computer is the standard soft-knee curve; upward boost is capped at +24 dB and fades out between −80 and −90 dB, so silence is never pumped up.
- Ballistics smooth the gain in dB; FET quarters the attack and halves the release, Opto doubles the attack and releases fast (×0.3) while more than 3 dB down and slow (×3) after, Glue lengthens its release by up to ×3 with the reduction, Glue's knee is at least 6 dB and FET's is halved.
- FET adds a 30 % blend of `tanh(1.5x)/tanh(1.5)` after the gain, its harmonic bite.
- Both detector "Both" signals combine as the larger absolute value per channel.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Compressor/CompressorCurve.h` / `.cpp` | New: the static curve and ballistics, pure. |
| `src/Effects/Compressor/CompressorEffect.h` / `.cpp` | New. |
| `src/Effects/Compressor/CompressorGraphComponent.h` / `.cpp` | New: face visualizer and window graph in one. |
| `src/Effects/Compressor/CompressorEditorComponent.h` / `.cpp` | New. |
| `src/Effects/Engine/EffectProcessorFactory.cpp`, `src/Effects/Canvas/EffectUi.cpp` | Compressor cases. |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | Curve and ballistics tests. |
| `src/Tests/NullTestRunner.cpp`, `tests/audio/effects_tests.json`, `tests/presets/fx_comp.xml`, `tests/presets/fx_comp_sidechain.xml` | Two null cases. |
| `res/manual/compressor.md`, `res/manual/contents.md` | New chapter. |
| `docs/structure.md`, `docs/human-documentation/src/Effects/` | See chapter 5. |

---

## Chapter 1 — Curve, ballistics and tests

This chapter pins the compressor's static curve and timing with tests, then implements them.

Testable under rule 1 (DSP math).

### Declaration — `src/Effects/Compressor/CompressorCurve.h`

```cpp
/** The compressor's static curve and gain smoothing, as pure functions of their inputs. */
class CompressorCurve
{
public:
    CompressorCurve() = delete;

    struct Settings
    {
        CompressorMode mode = CompressorMode::Clean;
        float thresholdDb = -18.0f, ratio = 4.0f, kneeDb = 6.0f;
        float upThresholdDb = -40.0f, upRatio = 1.0f;
    };

    static constexpr float maxBoostDb = 24.0f;
    static constexpr float boostFadeTopDb = -80.0f, boostFadeBottomDb = -90.0f;

    /** The knee a mode actually uses: Glue at least 6 dB, FET half, otherwise as set. */
    [[nodiscard]] static float effectiveKneeDb(CompressorMode mode, float kneeDb) noexcept;

    /** The downward curve's output level for `inputDb`. */
    [[nodiscard]] static float downwardDb(const Settings& settings, float inputDb) noexcept;

    /** The upward boost in dB for `inputDb`: 0 at or above the upward threshold, capped and faded as settled. */
    [[nodiscard]] static float upwardBoostDb(const Settings& settings, float inputDb) noexcept;

    /** The total static gain in dB: (downwardDb - inputDb) + upwardBoostDb. */
    [[nodiscard]] static float gainDb(const Settings& settings, float inputDb) noexcept;

    /** One-pole coefficient exp(-1 / (seconds * sampleRate)). */
    [[nodiscard]] static float coefficient(double seconds, double sampleRate) noexcept;

    /** One smoothing step from `currentDb` toward `targetDb`, choosing the mode's attack or release. */
    [[nodiscard]] static float smooth(CompressorMode mode, float currentDb, float targetDb,
                                      float attackMs, float releaseMs, double sampleRate) noexcept;
};
```

Downward with T, R and knee W: if 2(x − T) < −W, y = x; if |2(x − T)| ≤ W, y = x + (1/R − 1)(x − T + W/2)² / (2W); else y = T + (x − T)/R. Upward with Tu, Ru: below Tu the boost is `(Tu + (x − Tu)/Ru) − x`, capped at `maxBoostDb`, multiplied by `clamp((x − boostFadeBottomDb) / (boostFadeTopDb − boostFadeBottomDb), 0, 1)`.

### Tests — added to `EffectsDspTests.cpp`

- `beginTest("Compressor curve sits on the ratio above its knee")`: Clean, T −20, R 4, knee 0: input −8 gives −17; input −30 gives −30.
- `beginTest("Compressor soft knee meets its formula at the threshold")`: knee 12 at input −20 gives −21.125 ± 0.001.
- `beginTest("Upward compression lifts quiet signal and leaves silence alone")`: Tu −40, Ru 2: −60 gains +10 dB; −95 gains 0.
- `beginTest("Compressor attack reaches 63 % of a step in its attack time")`: from 0 dB toward −20 dB with attack 10 ms at 48 kHz, `smooth` reaches −12.64 ± 0.5 dB after 480 steps.

### Checkboxes

- [x] Write the tests, then `CompressorCurve`.
- [x] Run `python scripts/run_unit_tests.py --filter "Effects DSP"`; all must pass.
- [x] Commit `feat(effects): compressor curve and ballistics`.

---

## Chapter 2 — The processor

This chapter renders the compressor with its sidechain.

Not testable beyond chapter 1: verified by the null tests.

### Declaration — `src/Effects/Compressor/CompressorEffect.h`

```cpp
/** Feed-forward compressor: detector, static curve, ballistics, FET colour, makeup and mix. Reads channels 2-3 as the sidechain. */
class CompressorEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

protected:
    void prepareEffect(double sampleRate, int maximumBlockSize) override;
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    static constexpr double rmsWindowSeconds = 0.010;

    std::array<SvfCore, 2> detectorFilters;    // 12 dB high pass at Detector Low Cut, per channel
    std::array<float, 2> rmsState { 0.0f, 0.0f };
    std::array<float, 2> gainStateDb { 0.0f, 0.0f };
    float lastMakeup = 1.0f, lastMix = 1.0f;
};
```

Per sample and channel: pick the detector input by `DetectorSource`, filter it, measure peak or RMS in dB, link, compute `gainDb`, `smooth` it, apply it to the main input, add FET colour, makeup, and mix against the dry main input. A buffer with fewer than four channels reads the sidechain as silence.

### Checkboxes

- [x] Write `CompressorEffect`; return it for `EffectType::Compressor` in the factory.
- [x] Commit `feat(effects): compressor processor with sidechain`.

---

## Chapter 3 — Graph and window

This chapter builds the transfer-curve graph and the window.

Not testable: drawing and interaction are verified by eye.

### Declarations

```cpp
/**
    The compressor's transfer curve, input −60..0 dB against output −60..0 dB, for the current mode with both segments.

    Editable when `editable`: four handles — threshold (on the curve at x = T), ratio (on the downward segment at x = 0, vertical drag),
    upward threshold (at x = Tu) and upward ratio (at x = −60, vertical drag) — which are also its navigation sub-items.
*/
class CompressorGraphComponent final : public EffectVisualizerComponent
{
public:
    CompressorGraphComponent(const EffectFaceConfig& config, int slot, EffectUiContext& context, bool editable);

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    [[nodiscard]] int getNavigationSubItemCount() const override { return editable ? 4 : 0; }
    [[nodiscard]] juce::Rectangle<int> getNavigationSubItemBounds(int index) const override;
    bool adjustNavigationSubItem(int index, int dx, int dy, bool fine) override;   // 0.5 dB or 0.1 ratio per step, fine x4

protected:
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;   // unity diagonal in grid colour, curve in trace colour

private:
    enum class Handle { None, Threshold, Ratio, UpThreshold, UpRatio };
    [[nodiscard]] Handle handleAt(juce::Point<float> point) const;                    // within 8 px
    void setParameter(int index, float plainValue);                                    // host gesture around a drag

    const bool editable;
    Handle dragged = Handle::None;
};

/** The compressor's window: Mode and Detector menus, the editable graph (240 x 240), and the eleven knobs in a 4-column grid beside it. */
class CompressorEditorComponent final : public BaseComponent
{
public:
    CompressorEditorComponent(int slot, EffectUiContext& context);
    void resized() override;
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    std::unique_ptr<MenuDropdownComponent> modeMenu, detectorMenu;
    std::unique_ptr<CompressorGraphComponent> graph;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
};
```

- The ratio handle sits at the curve's output y at x = 0, and a drag sets R = T / (T − y) for y between T and 0; the upward ratio handle sits at x = −60 and sets Ru = (−60 − Tu) / (y − Tu) for y between −60 and Tu; both clamp to 1..20.
- Anchors: `comp.graph`, `comp.mode`, `comp.detector`, and the eleven parameter anchors.

### Checkboxes

- [x] Write both components; `EffectUi` returns the graph (not editable) as the visualizer and the editor for `EffectType::Compressor`; `hasOwnManual(Compressor)` answers true.
- [x] Commit `feat(effects): compressor graph and window`.

---

## Chapter 4 — Manual, null tests and verification

This chapter documents the compressor and adds its baselines.

Testable under `ManualCoverageTests` and the null-test harness.

### Null-test recipes

- `fx_comp`: Audio In → Compressor → Audio Out replacing cable 0; mode Glue; threshold −30 dB, ratio 6, attack 5 ms, release 80 ms, makeup 6 dB, upward threshold −50 dB, upward ratio 2. Case "Compressor: Glue, downward and upward", note 48, 2.0 s, baseline `fx_comp.wav`.
- `fx_comp_sidechain`: Audio In → Compressor main and Audio In → Filter (low pass 300 Hz) → Compressor sidechain, Compressor → Audio Out; detector Sidechain; mode Clean; threshold −24 dB, ratio 8. Case "Compressor: sidechain from a low-passed copy", note 48, 2.0 s, baseline `fx_comp_sidechain.wav`.

### Checkboxes

- [x] Write `res/manual/compressor.md` (`# Compressor {#comp}` and the fourteen entries); add `    - compressor.md` under `effects.md` in `contents.md`.
- [x] Run `python scripts/run_unit_tests.py`; everything that passed before must pass.
- [x] Add both recipes and cases, write both presets, run `effects_tests.json`: earlier cases unchanged, the two new ones NEW and left for the developer's listen, noted in Status.
- [x] Run `python scripts/run_benchmark.py --compare` and record the figures in Status.
- [x] Commit `feat(effects): compressor manual and null cases`.

---

## Chapter 5 — Documentation

This chapter records the compressor.

Not testable: documentation.

### Checkboxes

- [x] Add the new files to `docs/structure.md`, one line each.
- [x] Write the human-documentation mirror docs, recording why lookahead was left out (latency changing at runtime) and why multiband is its own effect.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan finished in Status, make fx-10 active, and commit `docs: compressor structure`.
