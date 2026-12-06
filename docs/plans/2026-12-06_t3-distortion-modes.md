# t3 — Distortion modes keep their identity from Drive alone

Plan 3 of the set t1..t9, run in order t1 → t9.

## Status

- Finished: chapters 1–3 done (0de0f2b, bb45c1d, 1dc7cb7).
- Null tests: "Distortion: Tube, 18 dB" (RMS diff 0.0728) and "psytrance bass" (0.0414, its slot 25 is a Distortion) differ on purpose and are left unapproved for the developer to hear; every other case matches.
- Benchmark: no case isolates the distortion; "psytrance bass", which runs one, measured 11.41 % CPU against a 12.26 % baseline.
- Drift: none found at writing (2026-12-06).

## Decisions (developer, 2026-12-06)

- Hard Clip's Character is centred: 50 % is a pure clip, below it a softening knee, above it a slight fold.
- Every mode keeps its own sound at Character 0 and Bias 0, with Drive doing more than raising the input; Character only adds the mode's secondary.
- Claude designs the per-mode behaviour without reference renders; *rejected:* tuning against Serum 2 renders.
- Overdrive stays as it is, being the one mode the developer heard as its own.

## The design

Each uneven mode subtracts a share of its own level envelope (10 ms, at the oversampled rate) from the driven signal before its curve, so its zero crossings stay skewed and its even harmonics survive at any Drive; Tape and Distortion lose top end as Drive rises.

| Mode | Curve at Character 0 | What Drive adds | Character |
|---|---|---|---|
| Tube | positive `tanh(x)`, negative a p = 6 soft clip at ceiling −1/k, k = 1.5 | level shift 0.25 (sag) | k rises to 3 |
| Tape | `(2/π) atan(x)` | a one-pole low pass after the curve at 20 kHz × 2^(−3d) | hysteresis, as now |
| Diode | unchanged | level shift 0.1 | knee, as now |
| Overdrive | unchanged | unchanged | tone, as now |
| Distortion | `opAmp` | a one-pole low pass before the curve at 20 kHz / (1 + 15d) | tone, as now |
| Fuzz | unchanged | level shift 0.5 (starved bias) | gate, as now |
| Soft Clip | unchanged | — | hardness, as now |
| Hard Clip | knee w = 0.5 | — | 0–50 % knee 0.5 → 0, 50–100 % fold depth 0 → 0.5 |
| Asymmetric | positive `min(x, 1)`, negative `a tanh(x / a)`, a = 0.5 | level shift 0.15 | a falls to 0.2, shift rises to 0.5 |
| Rectify, Wavefold, Sine Fold | unchanged | — | as now |

`d` is Drive over its 48 dB maximum, read from `EffectParameterSpecs::specsFor(EffectType::Distortion)[Drive].max`.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Distortion/DistortionShapers.h/.cpp` | `tube`, `hardClip`, `asymmetric` reshaped, `levelShift()` added |
| `src/Effects/Distortion/DistortionEffect.h/.cpp` | level envelope, `bandwidthFilter`, Tape and Distortion drive filters |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | shaper cases rewritten first |
| `res/manual/distortion.md`, `docs/plugin-vision.md` | wording |
| `docs/human-documentation/src/Effects/Distortion/DistortionShapers.md`, `…/DistortionEffect.md` | one sentence each |

## 1. The curves

The three memoryless curves the notes named change shape, tested first.

- [x] In `EffectsDspTests.cpp`, replace "Hard clip is a pure clip at full character and continuous at its knee" with "Hard clip is a pure clip at half character, softens below and folds above": `hardClip(2, 0.5) == 1`, `hardClip(0.3, 0) == 0.3`, continuity across 0.75 and 1.25 at c = 0.25, `hardClip(1, 1) == 1`, `hardClip(2, 1) == 0.5` within 1e-6, `hardClip(3, 1) == 1` within 1e-6.
- [x] Replace "Tube is asymmetric only with character" with "Tube is asymmetric at zero character": `tube(-0.8, 0) != -tube(0.8, 0)` and `std::abs(tube(-3, 0)) < tube(3, 0)`.
- [x] Add "Asymmetric is uneven at zero character": `asymmetric(3, 0) == 1` and `std::abs(asymmetric(-3, 0)) < 0.5`; "Asymmetric is silent at rest" stays.
- [x] `DistortionShapers::tube`: negative half becomes `softClipSix(k * x) / k` with `k = 1.5f + 1.5f * c` and `softClipSix(v) = v / std::pow(1 + std::pow(std::abs(v), 6), 1 / 6.0f)`, a file-local helper; header comment "Positive half tanh(x); negative half a p = 6 soft clip of kx over k, k = 1.5 + 1.5c, so it clips harder and lower and is uneven at every character."
- [x] `DistortionShapers::hardClip`: for `c <= 0.5` the existing knee with `w = 0.5f * (1 - 2 * c)` (no knee when `w` is 0); for `c > 0.5`, `|x| <= 1` passes and beyond it `1 - (c - 0.5f) * tri(|x| - 1)` with `tri(t) = 1 - std::abs(1 - std::fmod(t, 2))`; header comment "A pure clip at c = 0.5; below it a quadratic knee of half-width 0.5 (1 - 2c), above it the ceiling folds back by up to c - 0.5 every unit past one."
- [x] `DistortionShapers::asymmetric`: `x >= 0 ? std::min(x, 1.0f) : a * std::tanh(x / a)` with `a = 0.5f - 0.3f * c`; header comment "A hard positive clip at 1 against a soft negative one at -a, a = 0.5 - 0.3c: uneven at every character and zero at rest."
- [x] Add to `DistortionShapers.h`:

  ```cpp
  /** The share of its own level envelope `mode` subtracts from the driven signal before its curve: Tube 0.25, Diode 0.1, Fuzz 0.5, Asymmetric 0.15 + 0.35c, every other mode 0. */
  [[nodiscard]] static float levelShift(DistortionMode mode, float c) noexcept;
  ```

- [x] `staticCurve` stays the memoryless curve, so the Visualizer shows the new shapes without the level shift and the drive filters; its comment adds "and without the level shift and drive filters".
- [x] Run `python scripts/run_unit_tests.py --filter EffectsDspTests` behind the banner; it passes.
- [x] Commit `feat(effects): Hard Clip centred on its Character, and Tube and Asymmetric uneven at rest`.

## 2. Drive in the effect

The effect adds the level shift and the two drive-dependent filters.

- [x] `DistortionEffect.h` members become `std::array<OnePoleTpt, 2> overdriveSplit, toneFilter, bandwidthFilter;` (comment "Overdrive's 720 Hz split, the pedal and Tape tone low pass, and Distortion's gain-bandwidth low pass, run at the oversampled rate."), `std::array<float, 2> tapePrevious { 0, 0 }, fuzzEnvelope { 0, 0 }, levelEnvelope { 0, 0 };` and `float levelCoefficient = 0.0f;`.
- [x] `prepareEffect`: `levelCoefficient = std::exp(-1.0f / (float) (levelSeconds * oversampledRate));` with `constexpr double levelSeconds = 0.01;` in the file's namespace, and `bandwidthFilter[c].reset()` and `levelEnvelope = { 0, 0 }` beside the other resets.
- [x] `processEffect`: `const float driveAmount = parameter(Drive) / EffectParameterSpecs::specsFor(EffectType::Distortion)[(size_t) Drive].max;`; Tape sets `toneFilter` to `20000.0 * std::exp2(-3.0 * driveAmount)`; Distortion sets `bandwidthFilter` to `20000.0 / (1.0 + 15.0 * driveAmount)` beside its existing `toneFilter` setup.
- [x] `shape()` opens with `auto& level = levelEnvelope[ch]; level = levelCoefficient * level + (1.0f - levelCoefficient) * std::abs(x); x -= DistortionShapers::levelShift(mode, c) * level;` (x taken by value).
- [x] `shape()`'s Tape case returns `toneFilter[ch].process(output).lowPass`, and its Distortion case runs `DistortionShapers::opAmp(bandwidthFilter[ch].process(x).lowPass, c)` into the tone filter.
- [x] Not testable beyond chapter 1: the envelope and filters are judged by ear.
- [x] Run `python scripts/run_null_tests.py` behind the banner; the distortion cases differ on purpose and stay unapproved for the developer to hear, recorded in Status.
- [x] Run `python scripts/run_benchmark.py --compare` behind the banner and record the distortion line in Status.
- [x] Commit `feat(effects): every distortion mode keeps its own sound from Drive alone`.

## 3. Docs

- [x] `res/manual/distortion.md` Mode Expert: "…Tube clips its negative half harder and lower and sags with level, Tape loses top end as Drive rises, Diode bites sharply and unevenly, Overdrive clips only the highs and keeps the lows clean, Distortion is an op-amp clip that narrows its bandwidth as Drive rises, before a darkening tone filter, Fuzz runs starved and lopsided and gates out as notes decay, and Asymmetric clips its top hard and its bottom soft and low."
- [x] `res/manual/distortion.md` Drive Advanced gains "Each mode keeps its own sound from Drive alone, so the uneven modes stay uneven and Tape and Distortion darken as you push them."
- [x] `res/manual/distortion.md` Character Advanced: "It sets the asymmetry for Tube and Asymmetric, the hardness for Soft Clip, a softer knee below 50 % or a slight fold above it for Hard Clip, the tone for the pedals and the fold offset for the folders, so sweep it after choosing a mode."
- [x] `docs/plugin-vision.md` §4.3 "Distortion": add "Every mode keeps its identity from Drive alone at Character 0 and Bias 0, and Hard Clip's Character is centred, 50 % a pure clip, below a softer knee, above a slight fold (developer, 2026-12-06); Claude designed the per-mode behaviour, *rejected:* tuning against Serum 2 renders."
- [x] Human docs: `DistortionShapers.md` gains the level-shift sentence, `DistortionEffect.md` the drive-filter sentence.
- [x] Commit `docs: distortion modes from Drive alone`.
