# Effects Polish 3 — Visualizers

Fixes the EQ, Delay, Filter, Reverb and Chorus Visualizers from the 2026-10-17 testing notes; Distortion and Compressor stay as they are.

## Status

- **Finished 2026-10-17;** fxp-4-editor-windows is now active.
- Order: fxp-1-canvas-fixes → fxp-2-nodes-and-endpoints → **fxp-3-visualizers** → fxp-4-editor-windows → fxp-5-standard-header → fxp-6-window-detach → fxp-7-modulation-display.
- Last completed: chapter 6.
- Next: none; unit tests pass, the four new ones included, except `UserSettingsManager`'s standalone-qwerty default, which reads this machine's persisted settings.
- Drift: none; written against `03d090b` plus fxp-1 and fxp-2.

## Settled decisions

- The EQ face shows the curve alone; the pop-out curve editor keeps its numbered band dots (TODO 2026-10-17).
- The Delay timeline's x axis is the Time knob's own Milliseconds curve (0.1 ms – 5 s, 250 ms at centre), so the first repeat lines up with the knob and repeats past 5 s fall off the right edge (2026-10-17 question round).
- In Diffuse mode each repeat draws as a triangle instead of a bar, its tail reaching further right the higher Diffusion is and the later the repeat, since each pass through the loop smears it again (TODO 2026-10-17, later testing).
- The Filter curve includes Drive and Mix: Mix blends the dry and filtered paths as complex responses, and Drive scales the wet path by `tanh(g × 0.5) / 0.5` with `g` the Drive in linear gain, its gain on a −6 dBFS signal (TODO 2026-10-17).
- The Reverb picture is one full-width impulse response: early reflections as ticks in the accent colour, the tail as dense grey ticks behind them following its decay envelope (2026-10-17 question round, the developer's own colour split).
- The Reverb time axis spans 0 – 30 s, skewed so 2 s sits at mid-width like the Decay knob's centre (2026-10-17 question round).
- Gated and Reverse draw through the same picture, since `ReverbCore::tailLevel()` already returns their tap envelope.
- The Chorus traces fill the plot's height: the y range is the plotted delays' own minimum to maximum, padded 10 % each side, never under 0.5 ms (TODO 2026-10-17).

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Eq/EqVisualizerComponent.h` / `.cpp` | `showDots` argument. |
| `src/Effects/Eq/EqCurveEditorComponent.cpp` | Passes `true`. |
| `src/Core/Parameters/DelayTimeMapping.h` / `.cpp` | `normalisedForMs()`. |
| `src/Effects/Delay/DelayCore.h` / `.cpp` | `repeatSmearSeconds()`. |
| `src/Effects/Delay/DelayVisualizerComponent.h` / `.cpp` | Knob-curve axis, Diffuse triangles. |
| `src/Effects/Dsp/SvfCore.h` / `.cpp` | `response()`. |
| `src/Effects/Filter/FilterEffect.h` / `.cpp` | `displayResponseDb()`. |
| `src/Effects/Filter/FilterVisualizerComponent.cpp` | Uses it. |
| `src/Effects/Reverb/ReverbVisualizerComponent.h` / `.cpp` | Impulse picture. |
| `src/Effects/Chorus/ChorusVisualizerComponent.cpp` | Fitted y range. |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | Four tests. |
| `res/manual/eq.md`, `delay.md`, `filter.md`, `reverb.md`, `chorus.md` | Visualizer descriptions. |

---

## Chapter 1 — EQ face without dots

The face is display-only, so dots that cannot be dragged there only clutter the curve.

Not testable: a drawing change, verified by eye.

### Declaration — `EqVisualizerComponent`, replacing `paintCurve()`

```cpp
/** The curve drawn into `area`, plus a numbered dot per enabled band when `showDots`; shared with the curve editor so the two cannot disagree; `highlightedBand` -1 for none. */
static void paintCurve(juce::Graphics& g, juce::Rectangle<float> area, int slot, EffectUiContext& context,
                       juce::Colour trace, juce::Colour grid, juce::Colour text, int highlightedBand, bool showDots);
```

- [x] The dot loop runs only when `showDots`; `paintVisualization()` passes `false`, `EqCurveEditorComponent.cpp:136` passes `true`.
- [x] The class doc drops "with a numbered dot per enabled band".
- [x] Commit.

## Chapter 2 — Delay timeline on the Time knob's curve, with Diffuse triangles

The axis rescaled to the eighth repeat, so every Time drew the same bars and only the clamp at 4 s moved them, and Diffuse drew the same bars as every other mode.

Testable under rule 1 (DSP math): the inverse mapping round-trips.

### Declaration — `DelayTimeMapping` (public), added

```cpp
/** The Milliseconds-mode 0..1 value of `ms`, clamped to minMs..maxMs: the inverse of seconds() in that mode. */
[[nodiscard]] static float normalisedForMs(float ms) noexcept;
```

### Declaration — `DelayCore` (public), added

```cpp
/** How far repeat n (1-based) smears past its time, in seconds: diffusion x n x the four diffusers' summed delays in Diffuse, 0 in every other mode; what the Visualizer draws. */
[[nodiscard]] static double repeatSmearSeconds(const Settings& settings, int repeat) noexcept;
```

- [x] Test first, in `EffectsDspTests`: "Delay normalisedForMs inverts Milliseconds" — for 0.1, 1, 250, 1000 and 5000 ms, `seconds(Milliseconds, normalisedForMs(ms), 120, 48000) * 1000` is within 0.01 ms; 0 and 9000 ms clamp to 0 and 1.
- [x] Implement with `rangeFor(DelayTimeMode::Milliseconds).convertTo0to1(juce::jlimit(minMs, maxMs, ms))`.
- [x] `DelayVisualizerComponent::paintVisualization()`: drop `maxSpanSeconds` and the span; a repeat at `t` seconds draws at `area.getX() + normalisedForMs(t * 1000) * area.getWidth()`, and is skipped when `t * 1000 > maxMs`.
- [x] Implement `repeatSmearSeconds()` as `settings.mode == DelayMode::Diffuse ? settings.diffusion * repeat * smearSpanSeconds : 0.0`, with `smearSpanSeconds` a private `static constexpr double` summing `diffuserSeconds`.
- [x] In the Visualizer's repeat loop, when `repeatSmearSeconds(settings, repeat) > 0`, fill a `juce::Path` triangle per side instead of the bar: base from `x - barWidth` to `xEnd` on the centre line, apex at `x` on the bar's top (left) or bottom (right), with `xEnd = max(x, area.getX() + normalisedForMs((t + smear) * 1000) * area.getWidth())`.
- [x] The class doc adds "drawn as triangles whose tails grow with Diffusion in Diffuse"; `paintVisualization()`'s doc names `repeatSmearSeconds()`.
- [x] Commit.

## Chapter 3 — Filter curve with Drive and Mix

The curve showed the filter stages alone, so Mix at 0 % still drew a full low-pass.

Testable under rule 1 (DSP math): the blend's limits have answers independent of the code.

### Declaration — `SvfCore` (public), added

```cpp
/** The exact digital complex response of `response` at `hz`; magnitudeDb() is its magnitude in dB. */
[[nodiscard]] static std::complex<double> response(Response response, double cutoffHz, double q, double gainDb,
                                                   double sampleRate, double hz) noexcept;
```

### Declaration — `FilterEffect` (public), added

```cpp
/** The gain Drive applies to the Visualizer's reference level: tanh(g x) / x at x = displayDriveLevel, exactly 1 at 0 dB, where the processor skips the shaper. */
[[nodiscard]] static double displayDriveGain(float driveDb) noexcept;

/** The level, in dB, of the dry/wet blend at `hz`: (1 - mix) + mix x displayDriveGain(driveDb) x every stage's response; what the Visualizer draws. */
[[nodiscard]] static double displayResponseDb(FilterType type, FilterSlope slope, double cutoffHz, float resonance,
                                              float peakGainDb, float driveDb, float mixPercent,
                                              double sampleRate, double hz) noexcept;

static constexpr double displayDriveLevel = 0.5;
```

- [x] Tests first, in `EffectsDspTests`: "Filter display is flat at 0 % mix" (0 dB within 1e-6 at 50 Hz, 1 kHz and 15 kHz, low pass at 1 kHz, 24 dB); "Filter display at full mix and no drive is the stages' sum" (equals the summed `SvfCore::magnitudeDb()` of `stageSetup()`'s stages within 1e-6); "Filter display lifts by the drive's gain" (12 dB drive, full mix, sits `20 log10(tanh(10^(12/20) × 0.5) / 0.5)` above the undriven curve at 100 Hz within 1e-6).
- [x] `SvfCore::response()` takes the body of `magnitudeDb()` up to `h`, and `magnitudeDb()` becomes `20 log10(max(1e-12, |response(...)|))`.
- [x] `displayResponseDb()` multiplies each stage's `response()` (with `stageGainDb(slope, peakGainDb)` for Peak and 0 otherwise), scales by `displayDriveGain()`, blends with `1 - mix / 100`, and returns its magnitude in dB.
- [x] `FilterVisualizerComponent`: `drawCurve()` calls `displayResponseDb()` with the Drive and Mix base values; the Spread split stays.
- [x] Commit.

## Chapter 4 — Reverb as one impulse response

The left third's taps never moved with the face knobs, and the tail curve was normalised to its own length, so neither showed Decay.

Not testable: a drawing change, verified by eye.

### Declaration — `ReverbVisualizerComponent` (public), added

```cpp
/** Where `ms` after onset sits across `width`: 0 – 30 s, skewed so 2 s lands at mid-width like the Decay knob's centre. */
[[nodiscard]] static float xForMs(float ms, float width) noexcept;
```

- [x] Constants in the `.cpp`'s anonymous namespace: `axisMaxMs = 30000.0f`, `axisCentreMs = 2000.0f`, `floorDb = -60.0f`, `tailTickSpacing = 2.0f`; delete `earlySpanMs`, `earlyShare` and `pointCount`.
- [x] `xForMs()` uses a static `juce::NormalisableRange<float>(0, axisMaxMs)` with `setSkewForCentre(axisCentreMs)`.
- [x] `paintVisualization()` deletes the Gated/Reverse branch and the tail/early split; a level maps to a tick height of `jmap(gainToDecibels(level, floorDb), floorDb, 0, 0, area.getHeight())`.
- [x] Tail first, in `textColour()`: a tick every `tailTickSpacing` px from `xForMs(settings.preDelayMs)` to the right edge, its level `ReverbCore::tailLevel(settings, (ms - settings.preDelayMs) / 1000)`.
- [x] Reflections on top, in `traceColour()`: both channels' `ReverbCore::erTap()` ticks at `settings.preDelayMs + timeMs`, levels `|gain|`, skipping zero gains.
- [x] The class doc describes the impulse response and its axis.
- [x] Commit.

## Chapter 5 — Chorus traces fill the plot

The y range ran from 0 ms to 110 % of the longest delay, so the traces sat in the top third.

Not testable: a drawing change, verified by eye.

- [x] Constants: delete `headroom`; add `padding = 0.1f` and `minimumSpanMs = 0.5f`.
- [x] Track `smallest` beside `largest`; the y range is `smallest - pad` to `largest + pad`, with `pad = padding × max(minimumSpanMs, largest - smallest)` and the span widened about its centre to `minimumSpanMs` when narrower.
- [x] Commit.

## Chapter 6 — Manual, docs and verification

- [x] Each of `res/manual/eq.md`, `delay.md`, `filter.md`, `reverb.md` and `chorus.md` describes its Visualizer as built here, one sentence each, in the band that describes the face today.
- [x] Append one sentence per decision above to the mirrored docs of the five Visualizers, `DelayTimeMapping`, `SvfCore` and `FilterEffect` under `docs/human-documentation/src/`, without reading them.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes, including the four new tests.
- [x] `python scripts/run_screenshot_tests.py` once; approve `EffectsCanvas` if only the Visualizers changed.
- [x] Commit, tick, and set Status to finished with fxp-4 active.
