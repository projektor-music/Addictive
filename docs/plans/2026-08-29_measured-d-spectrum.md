# Measured views, plan D — the measured spectrum

⛔ **Do not start this plan yet.** It is plan **D of four**, the last, written in one session on
2026-08-29 and meant to run in order: **A → B → C → D**. Plans A, B and C must finish first —
`docs/plans/2026-08-29_measured-a-view-host.md`,
`docs/plans/2026-08-29_measured-b-audio-ui-tap.md`,
`docs/plans/2026-08-29_measured-c-oscilloscope.md`. All four carry the same date, so "the most recently
touched plan is active" would otherwise pick the wrong file after a context reset.

**Status: not started. Blocked on A, B and C.**

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md` decisions **W3** (the
fixed 20 Hz – 22.5 kHz analyser over the summed output) and **W4** (there is no computed spectrum, and
there will not be one), plus the 2026-08-29 grilling session. The full twelve-decision record lives in
plan B.

**Why this is last.** It is the only view in the set that needs nothing new invented — the tap exists
by B, the view socket by A, and C has already proved the timer, the read path and the false-return
handling in a view that is easier to eyeball. What is left here is a transform and an axis, both of
which are well-trodden. Sequencing it last means the one genuinely novel thing it carries — the
temporal smoothing that gives the view its character — lands on machinery that has already been shown
to work.

**What this plan must not do.** W4 is a *held constraint*, not an absence: there is no computed
spectrum and this plan may not invent one. The Hz axis needs a fundamental, the arrays only say
"harmonic *h* sits at ratio × f0", and every candidate fix invented a reference-pitch concept existing
for one view alone. `WaveformReconstruction`'s header already states this deliberately, so that a later
session cannot reintroduce a reference pitch without first deleting a sentence saying not to. **This
plan adds the third menu leaf and nothing else to the `View` folder.**

---

## The decisions this plan rests on

**From the design record:**

- **W3 — a fixed 20 Hz – 22.5 kHz axis over the generator's summed output.** The load-bearing argument
  is comparability, in the developer's words: a standard full-range axis "allows the user to actually
  put it into context — it would for example allow them to compare it to a similar scope later in the
  effects chain and deduce what the effects & mixer in the middle are doing to the sound." This view is
  a **measurement instrument**, not a picture of the generator's data. *Rejected:* a harmonic-index
  axis sharing the harmonic editor's X-axis (it would read as input-above/output-below on one aligned
  axis, and §22.8's original wording did say "harmonic spectrum view" — it loses because an index axis
  cannot be compared with anything else in the plugin), and index-with-all-voices-overlaid (honest only
  when every voice is at the same pitch).

**From the 2026-08-29 grilling:**

9. **The spectrum smooths asymmetrically — fast attack, slow decay.** A raw FFT frame redrawn at 60 Hz
   jitters several dB per frame even on a steady tone, because each frame is a different window over a
   signal that is not periodic in it. Symmetric smoothing must choose between smearing transients and
   staying twitchy; a psytrance/percussion use case is transient-heavy by nature, and W5's own
   justification was watching a kick. Fast attack keeps a kick's spectrum legible; slow decay is what
   stops the flicker. Two constants, both **authored in config from the start** — the developer's
   stated intent is to decide *later*, once there is something to play with, whether they become
   menu-selectable options: *"maybe multiple smoothing options in the menu, we will decide that later
   once I have a design to play with."* So promoting them must be a config change, not a refactor.

   *Rejected:* no smoothing (maximally honest, maximally twitchy) and symmetric per-bin exponential
   smoothing (one constant instead of two, the standard answer, but it cannot be both transient-legible
   and steady). **Deliberately held back:** a separate peak-hold trace — the single most useful
   addition to an analyser, and still not shipped first, because it is a second trace, a second colour
   role, a reset rule and a hold time, none of which is needed to answer whether the tap works.

10. **The view averages the tap's channels to mono** — see plan B, including the phase-cancellation
    caveat that must appear in the header.

**Settled in the same session as technical detail, defensible but open to being overridden at
implementation — flag any of them in the plan review rather than changing them silently:**

- **4096-point FFT, Hann window.** At 48 kHz that is ~11.7 Hz bins and ~85 ms of history. 8192 would
  roughly halve the low-end bin spacing but smears 170 ms into one frame, which fights the fast-attack
  behaviour decision 9 exists for.
- **Log frequency axis, dB vertical, −100 dB floor.**
- **The axis outruns Nyquist below 45 kHz sample rate.** At 44.1 kHz everything above 22.05 kHz is
  unreachable. **The axis stays fixed anyway** — W3's whole argument is comparability, and an axis that
  changes width with the host's sample rate is not comparable. The unreachable sliver reads empty, and
  the header says why rather than leaving it looking like a bug.

**Silence needs no special case, and that is a decision rather than an oversight.** Under decision 9 the
spectrum decays smoothly to the floor when the note stops. Neither measured view freezes and neither
shows a "no signal" message — that keeps W4's rejected "freeze the last measured frame while silent"
rejected for the reason it was rejected there: it shows history when you asked what is happening now.

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Core/Analysis/SpectrumAnalyser.h` / `.cpp` | Window, FFT, magnitude, asymmetric per-bin smoothing. Free-standing and testable; no component, no JUCE UI. |
| `src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h` / `.cpp` | The view: owns its timer, reads the tap, analyses, draws the log/dB axes. |
| `src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h` | Its style/behaviour config, including both smoothing constants. |
| `src/Tests/UnitTests/SpectrumAnalyserTests.cpp` | Bin placement, windowing, and the smoothing's asymmetry. |
| `docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md` | Mirrored doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md`, `.../SpectrumMeasuredViewConfig.md` | Mirrored docs. |

**Modified:**

| File | What |
|---|---|
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | The `View` folder's third leaf becomes real. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp` | The new view's keys and config registration. |
| `src/Tests/ScreenshotTestRunner.h` / `.cpp` | A spectrum entry over a posed, silent tap. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trip case. |
| `docs/structure.md`, `docs/glossary.md`, `docs/lessons.md`, `docs/plugin-vision.md` | As the work makes them stale. |

---

## Chapter 1 — The analyser, headless

Free-standing for the same reason the trigger was: this view is not screenshot-testable in any
meaningful sense, so correctness has to come from unit tests. `juce::dsp::FFT` is already in the
project — `WaveformReconstruction` uses it — so the type is not new here, only the direction.

### The interface

```cpp
class SpectrumAnalyser
{
public:
    void prepare(double sampleRate);

    /** Windows, transforms, converts to dB, and folds the result into the smoothed state.
        Message thread; allocation-free after prepare(). */
    void process(const float* samples, int numSamples) noexcept;

    /** The smoothed magnitudes in dB, one per bin, floor-clamped. */
    [[nodiscard]] const std::vector<float>& getMagnitudesDb() const noexcept;

    [[nodiscard]] double getBinFrequency(int bin) const noexcept;
};
```

The smoothing, stated precisely: for each bin, if the new value exceeds the held value, move by the
**attack** coefficient; otherwise move by the **decay** coefficient. Both are per-frame coefficients
authored in config, and both must be expressed so that changing the refresh rate does not silently
change the feel — derive them from a time constant and the frame interval rather than hardcoding a
per-frame fraction.

**One trap to avoid, inherited from the computed half.** `WaveformReconstruction` found that a
real-only inverse FFT silently drops the phase of the bin at half the transform size. This is the
forward direction and does not hit that case, but it is the same family of mistake — assert the
expected output length rather than assuming it, and `static_assert` the order against the size the way
the reconstruction does.

### Steps

- [ ] Create `SpectrumAnalyser.h` / `.cpp`.
- [ ] Tests: a sine at a bin centre lands in that bin and its neighbours are far below it; the same
      sine off-centre spreads as the Hann window predicts; `getBinFrequency()` maps bin 0 to DC and the
      last bin to Nyquist; **the smoothing is asymmetric** — a step up settles in materially fewer
      frames than a step down, which is the one test that pins decision 9; silence decays to the floor
      and clamps rather than running to negative infinity.
- [ ] `python scripts/run_unit_tests.py --filter SpectrumAnalyser` passes.
- [ ] Commit.

---

## Chapter 2 — The view

A third `WaveformViewComponent`, structurally a twin of C's: owns a timer, reads the tap on each tick,
keeps its previous frame on a false return, and draws. What is new is only the axes.

The log frequency axis needs its mapping written once and used by both the trace and the gridlines, or
they will disagree — the same "one place decides, or the loser loses silently" argument the block
already applied to its padding. Gridlines at decade boundaries with the conventional 1/2/5 intermediate
marks; the dB axis at a fixed interval down to the floor.

### Steps

- [ ] Create the view, its config and its keys; register in `ConfigFactory`.
- [ ] One shared frequency→x mapping used by trace and grid alike.
- [ ] Draw grid, axes, and the smoothed trace.
- [ ] Wire the `View` folder's third leaf.
- [ ] A screenshot baseline over a **posed, silent** tap — the decayed-to-floor state is deterministic
      and pins the axes, grid and label without live audio.
- [ ] `run_screenshot_tests.py --details`, `run_unit_tests.py`, `run_null_tests.py`.
- [ ] Commit.

---

## Chapter 3 — Documentation, and closing the set

- [ ] `docs/glossary.md` — **analyser** vs **scope**, since the plugin now has both and W3's argument
      turns on the difference.
- [ ] `docs/lessons.md` — whatever the FFT/axis work turns up.
- [ ] Mirrored docs for the analyser, the view and its config, carrying W3, W4 and decision 9 **with
      their rejected alternatives**. W4 especially: restate that the absence of a computed spectrum is
      a held constraint, so this file too resists a later session reintroducing a reference pitch.
- [ ] `docs/plugin-vision.md` §22.8 — **the display's three views are complete.** Its "two measured
      views remain blocked on P2" line and its "chrome deliberately built to absorb them" line both
      become history; W2's toggles-vs-selector question resolved as *menu*, which the vision does not
      yet record.
- [ ] `docs/plans/2026-08-25_overtone-generator-design.md` — tick **W3**; mark **W1 and W5 fully
      built**; **P2 closed**. With this the design record's waveform-display work is finished and what
      remains of that file is the chain: D1–D4, D7–D12, and O2's bus targeting.
- [ ] `check_doc_links.py`, `check_comments.py --details`.
- [ ] Commit.

---

## Known issues

*Appended to as work proceeds. First input to whatever plan follows the set.*

- **Peak hold is not built**, and menu-selectable smoothing options are not built. Both are deliberate
  and both are cheap follow-ups once the developer has played with the defaults — decision 9 records
  that as the explicit intent rather than as a maybe.
- **What is left of the OvertoneGenerator design after this set** is the harmonic-effects chain, and it
  is blocked on **D2, the engine algorithm benchmark**, which has never been run and for which no
  harness exists in `src/` — `ScopedTimer` is gone. D1, D3 and D4 depend on its result, D7/D8/D9 depend
  on those, and most of D11 depends on the chain existing. D11's harmonic-count control and O2's bus
  targeting are the two remaining items that do *not* route through the benchmark; the second needs the
  modulation router, which does not exist.
