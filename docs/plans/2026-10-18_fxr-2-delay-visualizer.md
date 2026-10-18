# fxr-2 — Delay visualizer

The delay picture is redrawn as a dry line at the far left with the repeats spaced out from it by Time, per the 2026-10-18 effects-testing notes.

## Status

- **Active.** Second of the sequenced set fxr-1 → fxr-2 → fxr-3 → fxr-4 → fxr-5; fxr-1 finished 2026-10-18.
- Last completed: nothing yet.
- Next: chapter 1.
- Drift: none; validated against the code on 2026-10-18.

## Settled decisions

- Each time mode's horizontal axis is linear from 0 to that mode's longest Time (developer, 2026-10-18).
- The dry line draws at the far left on both sides, so every mode's repeats come off the same point (developer, 2026-10-18).
- A repeat's height is Mix × its feedback level, and the dry line's height is 1 − Mix, the delay's own mix law.
- Triangles draw only in Diffuse, always, and at 0 % Diffusion they are a bar's width wide so they read as lines (developer, 2026-10-18).
- Repeats draw until they fall below −60 dB or pass the right edge, capped at 512, so high feedback shows its whole tail (developer, 2026-10-18).
- The dry line draws in the text grey, so it reads apart from the accent repeats.
- The time shows as text in the top-right corner, both times in Dual and Mid/Side (developer, 2026-10-18).

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Delay/DelayVisualizerComponent.h/.cpp` | The new axis, dry line, tail, triangles and label |
| `res/manual/delay.md` | The face picture's sentence |
| `docs/human-documentation/src/Effects/Delay/DelayVisualizerComponent.md` | Append |

## 1. The new picture

The repeats currently sit on the Time knob's skewed curve, so they move by different rules in each time mode and the dry signal is not shown.

Not testable: the chapter is a picture whose positions are read off the implementation (testing rule 2).

- [ ] Replace the anonymous namespace in `DelayVisualizerComponent.cpp` with:
  ```cpp
  namespace
  {
      constexpr int maxRepeats = 512;
      constexpr float barWidth = 3.0f;
      /** -60 dB, below which a repeat is not drawn and the tail ends. */
      constexpr float floorLevel = 0.001f;

      /** The rate a Samples-mode time is shown at; the engine's rate is not visible here. */
      constexpr double displaySampleRate = 48000.0;

      /** Table rows, in fx-3's frozen order. */
      enum Parameter { TimeRow, Time2Row };

      /** The axis's span in seconds: the longest Time `timeMode` reaches at `bpm`. */
      double axisSeconds(const DelayTimeMode timeMode, const double bpm)
      {
          switch (timeMode)
          {
              case DelayTimeMode::Synced:    return DelayTimeMapping::divisions().back().beats * 60.0 / juce::jmax(1.0, bpm);
              case DelayTimeMode::Samples:   return (double) DelayTimeMapping::maxSamples / displaySampleRate;
              case DelayTimeMode::Frequency: return 1.0 / (double) DelayTimeMapping::minHz;
              case DelayTimeMode::Milliseconds:
              default:                       return (double) DelayTimeMapping::maxMs / 1000.0;
          }
      }
  }
  ```
- [ ] Add `#include "Core/Managers/FontManager.h"` to the .cpp.
- [ ] Rewrite `paintVisualization` in this order:
  - Read `values`, `mode`, `timeMode` and `settings` as it does now, and take `bpm = context.tempo.getBpmOrFallback()` once.
  - `const double span = axisSeconds(timeMode, bpm);` and `xFor(seconds) = area.getX() + (float) (seconds / span) * area.getWidth()`.
  - Draw the centre line in `gridColour()` as now.
  - Draw the dry line in `textColour()`: one `barWidth`-wide rect from `area.getX()` above the centre and one below it, each `(1 − settings.mix) × halfHeight` tall.
  - Switch to `traceColour()` and loop `repeat = 1 .. maxRepeats`: take `repeatTimes`, `repeatLevels` and `repeatSmearSeconds` as now, scale each level by `settings.mix`, and `break` once both scaled levels are below `floorLevel` or both times exceed `span`.
  - Draw each side whose time is within `span` and whose scaled level is at least `floorLevel`: outside Diffuse a rect from `x` to `x + barWidth`; in Diffuse the triangle `(x, centre)`, `(x, apexY)`, `(x + barWidth + smearPixels, centre)`, where `smearPixels = (float) (smear / span) * area.getWidth()`.
  - Draw the label in `textColour()` with `FontManager::getInstance().get(FontManager::Small).withHeight(12.0f)`, justified top-right in `area.reduced(4.0f)`: `DelayTimeMapping::format(timeMode, values[TimeRow])`, followed by `"  |  "` and the Time 2 text when `mode` is Dual or Mid/Side.
- [ ] Replace the class comment in the .h with "/** The dry signal at the far left and the repeats spaced out from it on a linear axis as long as the time mode's longest Time: left above the centre line, right below, each bar Mix x its level tall, down to -60 dB or 512 repeats, as triangles in Diffuse, with the time in the top-right corner. */".
- [ ] Replace `paintVisualization`'s comment in the .h with "/** The centre line, the dry line, one bar or triangle per repeat from DelayCore::repeatLevels(), repeatTimes() and repeatSmearSeconds(), then the time label. */".
- [ ] Commit: `feat(effects): the delay picture starts at the dry line and spaces its repeats by Time`.

## 2. Docs and verification

The manual still describes the old picture.

- [ ] In `res/manual/delay.md`, replace the Beginner paragraph's second sentence with "The face's picture shows the dry sound at the far left and each repeat spaced out from it by Time, left side above the line and right below, as tall as Feedback and Mix make it. In Diffuse the repeats are triangles that smear further the higher Diffusion is."
- [ ] Append to `docs/human-documentation/src/Effects/Delay/DelayVisualizerComponent.md`: "Since 2026-10-18 the axis is linear from 0 to the time mode's longest Time with the dry line at its left, because on the Time knob's curve the repeats moved by a different rule in every time mode (TODO 2026-10-18)." and "The tail now runs to -60 dB or 512 repeats instead of eight, and Diffuse always draws triangles, so 0 % to 1 % no longer jumps from bars to triangles (TODO 2026-10-18)."
- [ ] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report TOTAL 0.
- [ ] Run `python scripts/run_unit_tests.py`.
- [ ] Run `python scripts/run_screenshot_tests.py --details` once; approve each changed key after checking that only the delay picture moved.
- [ ] Commit: `docs(effects): delay picture manual and design notes; fxr-2 finished`, with this plan ticked, Status set to finished, and fxr-3 activated.
