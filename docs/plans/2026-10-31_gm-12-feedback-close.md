# gm-12: Feedback and close-out

⛔ Do not start until gm-11 is finished; order: gm-1 to gm-12.

Makes FM and PM cycles sample-accurate, then closes the set.

Design: `docs/plugin-vision.md` §6.2 M4.

## Status

- **Finished** 2026-10-31, except the manual PDF: pandoc and Typst are not installed, so `build_manual_pdf.py` could not run and its box stays open.
- Last completed: chapter 2.
- Next: build the manual PDF once pandoc and Typst are installed.
- Drift: `compute()` places a cycle group whole after whatever feeds it; `renderVoice()`'s `advances` became `samplesBehind`, so a generator can sit in a group and outside it; a group member takes a never-null offset, so it stays on the modulated kernel.
- Null tests: every baselined case passes except the aliasing case, which needs its hand flip; `feedback PM on M1` and the cases with no approved baseline report NEW.
- Screenshot: four keys pass, and the `MixTab` baseline is re-approved with its mode boxes after a check against the Layout spec.
- Benchmark `--compare` before `--record`: #0 0.56% (+65.5%), #1 1.72% (+28.7%), #2 7.17% (+23.9%), #3 0.62% (+58.9%), #4 7.20% (+21.8%), #5 10.60%, #6 10.65%, #7 21.61%, #8 77.43% with a worst block of 105.68%.
- Pluginval: strictness 5, all checks passed.

## Files to be touched

| File | Change |
|---|---|
| `src/Mix/MixerTopology.h/.cpp` | Cycle groups. |
| `src/Mix/MixerEngine.h/.cpp` | Lock-step sample loop. |
| `src/Generate/GeneratorBank.h/.cpp` | Renders a cycle one sample at a time. |
| `src/Tests/UnitTests/MixerEngineTests.cpp` | Groups and self-feedback. |
| `tests/audio/`, `tests/audio/bench_cases.json` | Cases. |
| `docs/plugin-vision.md` | Demo status. |

## Chapter 1: Lock step

Slots joined by a feedback edge must advance together, one sample at a time.

```cpp
// MixerTopology::Result, added
/** Each slot's cycle group, or -1 when it is in no cycle; slots of one group render in lock step. */
std::array<int, slots> group {};
```

- [x] Write the tests first in `MixerEngineTests`: a two-slot cycle shares one group; a forward chain has none; a self-edge is a group of one; self-feedback PM of a sine at index 1 turns saw-like, with the second harmonic within 3 dB of the expected Bessel value.
- [x] Add groups to `compute()` with Tarjan's algorithm over fixed arrays.
- [x] In the voice walk, render a slot outside any group by segment as gm-11 does.
- [x] Render a group's slots with `numSamples` = 1 in a loop across the segment, each reading the others' previous sample, through the same `renderVoice()` path.
- [x] Average the last two samples on a self-edge, per M4.
- [x] Delete gm-11's held-constant feedback read.

## Chapter 2: Set close

The whole set is proved here; screens are verified by eye.

- [x] Add null case `feedback PM on M1` and bench case `feedback on 8 voices`, leaving baselines unapproved for the developer's listen.
- [x] Run every unit and null test, `LayoutLintTests`, and the screenshot suite once, checking every image against the design standard.
- [x] Run the benchmark with `--compare`, record it in Status and `--record` a new baseline.
- [x] Run pluginval at strictness 5 and record the result here.
- [x] Add "Status: BUILT by the gm set" to vision §21 item 11 and to §6.2's opening line.
- [x] Update `docs/structure.md`, append human docs without reading them, and run `check_comments.py` and `check_doc_links.py`.
- [ ] Build the manual PDF.
- [x] Commit `feat(mix): sample-accurate matrix feedback`.
