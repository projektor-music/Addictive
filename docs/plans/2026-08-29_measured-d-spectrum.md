# Measured views, plan D — the measured spectrum

**Status: ACTIVE, started 2026-08-29.** It is plan **D of four**, the last, written in one session on
2026-08-29 and meant to run in order: **A → B → C → D**. Plans A, B and C are all **finished and
committed** — `docs/plans/2026-08-29_measured-a-view-host.md`,
`docs/plans/2026-08-29_measured-b-audio-ui-tap.md`,
`docs/plans/2026-08-29_measured-c-oscilloscope.md`. **This is the last banner in the set.**

**FINISHED, and with it the whole A → B → C → D set.** All three chapters done and committed.
**No plan is active.** All four now await the developer's manual archiving.

**What landed across the set.** A view host (A), a lock-free audio→UI tap (B), a triggered
oscilloscope (C) and a spectrum analyser (D). **P2, W1, W3 and W5 are all closed**, and the waveform
display carries the three views the design record has described since 2026-08-25.

**Verification for D.** Eight analyser cases plus the full unit suite, eight screenshot baselines
(two new, six unchanged), null fixtures still bit-identical at RMS 0.000000, `check_doc_links.py` and
`check_comments.py` both at 0.

**Two deviations in D, both recorded in their chapters.** `SpectrumAnalyser::prepare()` takes the
smoothing constants and the frame interval — the sketched `prepare(double sampleRate)` had no way to
receive values the same chapter called config-authored. And `WaveformDisplayComponent::getMeasuredView()`
was **replaced** by `refreshCurrentView()` over a new defaulted `refreshNow()` on the view base, which
is an API reduction rather than an addition: the old accessor would have grown one per view.

**One correction D made to something it inherited.** Chapter 1's asymmetry test as specified would
have failed on correct behaviour — see that chapter.

**⚠ Nothing in this set has been run.** Every frame any measured view has drawn was posed by a test.
A full round of manual testing is the agreed next step before the following plan set.

**Drift check: none, and four things C left make this plan smaller than it reads.**
- **The `View` folder's third leaf needs no host redesign.** C made the host build its menu from
  **capability queries** on the current view — `supportsScaleModes()` / `supportsTimeBase()`, both
  defaulted to false — so a spectrum answering "no" to both gets neither folder without
  `WaveformDisplayComponent` being edited for it. What it *does* still need is a child key on
  `WaveformDisplayConfig`, an entry in the host's `ViewType`, and its leaf in `buildMenuNodes()`.
- **`getDisplayName()` is pure**, so this view cannot be added without a name.
- **A posed tap is a legitimate screenshot fixture**, proved in C — so this plan's "posed, silent tap"
  baseline is a known-good pattern rather than a hope. Note C's finding: pose silence **into** the tap
  rather than leaving it unprepared, or the view returns early and the picture proves nothing.
- **The measured view is the structural twin to copy**, including the false-return handling, the
  timer-follows-visibility rule, and `refreshNow()` for the harness.

**One thing to decide in Chapter 1 rather than inherit:** the sketched `prepare(double sampleRate)`
cannot receive the smoothing constants the same chapter says are config-authored — the same shape of
gap C's trigger signature had. Extended rather than worked around; see the chapter.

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

- [x] Create `SpectrumAnalyser.h` / `.cpp`. **Signature deviation, same shape as plan C's trigger:**
      `prepare()` also takes the frame interval, both smoothing time constants and the dB floor. The
      sketched `prepare(double sampleRate)` had no way to receive constants this chapter itself calls
      config-authored. **The constants are milliseconds, not per-frame fractions**, converted here —
      a fraction that looks right at 30 Hz is twice as fast at 60, which is exactly the silent
      feel-change this chapter warned against.
- [x] Tests: a sine at a bin centre lands in that bin and its neighbours are far below it;
      ~~the same sine off-centre spreads as the Hann window predicts~~; `getBinFrequency()` maps bin 0
      to DC and the last bin to Nyquist; **the smoothing is asymmetric** — a step up settles in
      materially fewer frames than a step down, which is the one test that pins decision 9; silence
      decays to the floor and clamps rather than running to negative infinity.

      **The off-centre spreading case was dropped deliberately.** Asserting a Hann window's exact
      leakage shape is asserting JUCE's window implementation, not this class's use of it, and it
      would fail on a future window change that was correct. What replaced it is stronger and is
      about *this* code: **a full-scale sine reads 0 dB**, and **a half-scale sine reads 6.02 dB
      lower**. The first pins the reference, the second pins it relatively, so a deliberate
      redefinition of 0 dB still leaves one assertion standing.

      Two more beyond the list: an over-long block is analysed from its **most recent** samples, and
      an unprepared analyser reports no frequencies while sitting at the floor.

- [x] `python scripts/run_unit_tests.py --filter SpectrumAnalyser` passes. Full suite passes too, and
      `check_comments.py` is at 0.
- [x] Commit.

**The asymmetry test needed correcting before it was right, and the correction is worth keeping.**
The first version timed a fall from 0 dB to −40 dB against a rise from the floor, and it **failed on
correct behaviour**. The dB scale compresses: −40 dB is only 40 of the 100 dB a decay has to cover,
and the last stretch to the floor is where nearly all of a slow decay's time goes. Comparing a short
fall against a long rise measures the scale rather than the smoothing. Both directions are now timed
across the **same 50 dB**, with the bin saturated first so the fall starts from a settled reading:
**1 frame up, 9 frames down** at 20 ms / 400 ms against a 33.3 ms frame.

**Two design points settled in the implementation, flagged here rather than changed silently:**
- **`binCount` is `fftSize / 2 + 1`, not `fftSize / 2`** — so the last bin is *exactly* Nyquist rather
  than one spacing short. This chapter asked for that mapping; it is worth naming because dropping
  Nyquist's own bin draws a spectrum that looks right and is not.
- **The dB reference is computed from the window's own sum**, not authored, and JUCE's own window
  normalisation is switched off so it is not applied twice. Changing the window therefore cannot move
  the whole scale by a few dB unnoticed.

---

## Chapter 2 — The view

A third `WaveformViewComponent`, structurally a twin of C's: owns a timer, reads the tap on each tick,
keeps its previous frame on a false return, and draws. What is new is only the axes.

The log frequency axis needs its mapping written once and used by both the trace and the gridlines, or
they will disagree — the same "one place decides, or the loser loses silently" argument the block
already applied to its padding. Gridlines at decade boundaries with the conventional 1/2/5 intermediate
marks; the dB axis at a fixed interval down to the floor.

### Steps

- [x] Create the view, its config and its keys; register in `ConfigFactory`.
- [x] One shared frequency→x mapping used by trace and grid alike.
- [x] Draw grid, axes, and the smoothed trace. **Gridlines at 20/30/50/100/200/300/500/1k/…/20k with
      only the decades labelled** — labelling all thirteen would be more text than curve on a block
      this narrow, and the 1/2/5 marks are conventional enough to read from the decades either side.
- [x] Wire the `View` folder's third leaf. **The payoff from plan C's capability queries was
      collected exactly as predicted**: the view answers `false` to both, so the host offers it
      neither `Scale` nor `Time` without knowing anything about it. The only host changes were a
      child key, a `ViewType` entry and the leaf itself.
- [x] A screenshot baseline over a **posed, silent** tap — the decayed-to-floor state is deterministic
      and pins the axes, grid and label without live audio.
- [x] **A second baseline over the 200 Hz sine, beyond what this chapter asked for.** The silent frame
      cannot distinguish a correct log axis from one inverted, offset, or built on the wrong base —
      all of those still draw a flat line on silence. The sine puts the peak **exactly on the 200 Hz
      gridline, one line right of the "100" label**, which is the assertion. Run to steady state
      rather than captured on one frame, or it would pin the smoothing's transient instead of the
      axis.
- [x] `run_screenshot_tests.py --details`, `run_unit_tests.py`, `run_null_tests.py`. All pass; the six
      existing baselines are unchanged and the null fixtures are still bit-identical at RMS 0.000000.
- [x] Commit.

**One API change this chapter made outside its own files, and why it is a reduction rather than an
addition:** `WaveformDisplayComponent::getMeasuredView()` is gone, replaced by `refreshCurrentView()`
forwarding through a new **defaulted `refreshNow()` on `WaveformViewComponent`**. The old accessor
would have grown one per view for the harness to find them through. It is **not** the tick the base
declines to declare — nothing calls it on a schedule; it is an explicit "do it now" from a test, and a
view with nothing to capture inherits the no-op.

**Two design points settled in the implementation, flagged rather than changed silently:**
- **No axis text beyond the three decade labels.** The block shares a row with three others, and a
  fully labelled dB axis would cost more width than it earns. The dB gridlines are unlabelled, at a
  configured 20 dB interval.
- **The trace is walked bin by bin, not per pixel column.** On a log axis the high bins crowd into few
  columns, which draws as the dense band a real analyser shows there. A per-column maximum is the
  first thing to add if that ever reads as noise rather than as signal.

---

## Chapter 3 — Documentation, and closing the set

- [x] `docs/glossary.md` — **analyser** vs **scope**, since the plugin now has both and W3's argument
      turns on the difference. Written as a pair, with the analyser entry also distinguished from the
      patcher's planned **Analyzer** *effect*, which is the same idea as a placeable device.
- [x] `docs/lessons.md` — whatever the FFT/axis work turns up. **One entry**, and it is about the test
      rather than the transform: counting frames to a dB threshold measures the dB scale unless both
      directions cover the same distance. Same family as plan C's trigger lesson — reason the numbers
      through before writing the assertion, because an assertion that fails on correct code invites
      "fixing" the code.
- [x] Mirrored docs for the analyser, the view and its config, carrying W3, W4 and decision 9 **with
      their rejected alternatives**. W4 especially: restate that the absence of a computed spectrum is
      a held constraint, so this file too resists a later session reintroducing a reference pitch.
      **Stated in both `SpectrumAnalyser.md` and the view's doc**, so there are now three files a
      later session would have to contradict.
- [x] `docs/plugin-vision.md` §22.8 — **the display's three views are complete.** Its "two measured
      views remain blocked on P2" line and its "chrome deliberately built to absorb them" line both
      become history; W2's toggles-vs-selector question resolved as *menu*, which the vision does not
      yet record.
- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — tick **W3**; mark **W1 and W5 fully
      built**; **P2 closed**. With this the design record's waveform-display work is finished and what
      remains of that file is the chain: D1–D4, D7–D12, and O2's bus targeting.
- [x] **Not in this list, but required by the mirroring rule:** `WaveformViewComponent.md`
      (`refreshNow()`, and two open questions that resolved), `WaveformMeasuredViewComponent.md`,
      `WaveformDisplayComponent.md` (third view, `refreshCurrentView()`, eight baselines),
      `WaveformDisplayConfig.md` (eleventh field), `Views/_module.md`, `Core/Analysis/_module.md` and
      `docs/structure.md`.
- [x] `check_doc_links.py`, `check_comments.py --details`. Both 0.
- [x] Commit.

**Two open questions on the view base resolved rather than carried forward**, and both are recorded
there: the capability set **stayed at two questions** — the spectrum needed no third — and the two
measured views turned out **not** to want a shared base of their own. What they share is a tap, a
timer rule and the false-return handling, perhaps thirty lines across two files that otherwise have
nothing in common.

---

## Known issues

*Appended to as work proceeds. First input to whatever plan follows the set.*

- **⚠ NOTHING IN THIS SET HAS BEEN RUN.** Every measured frame ever drawn was posed by a test. The
  agreed next step is a full round of manual testing across the week's work, before the next plan set.
  What only the running plugin can answer, collected from all four plans:
  - the **label's contrast** where a trace passes behind it;
  - whether **30 Hz** feels right for either measured view;
  - the **trigger's 0.5 hysteresis** on a real 512-partial patch, tuned against one synthetic signal;
  - the spectrum's **20 ms / 400 ms** smoothing, its **−100 dB** floor and its grid density;
  - whether the spectrum's high-frequency bin crowding reads as **signal or as noise** — a per-column
    maximum is the fix if it is the latter.
- **Peak hold is not built**, and menu-selectable smoothing options are not built. Both are deliberate
  and both are cheap follow-ups once the developer has played with the defaults — decision 9 records
  that as the explicit intent rather than as a maybe.
- **No dB axis labelling**, so the 20 dB interval is learnable only from the header. That was the trade
  for a narrow block, and it is the first thing to revisit if the view proves hard to read.
- **The unreachable sliver above Nyquist is blank at 44.1 kHz**, which is correct and still looks like
  missing data. Whether it should be shaded is an interface-pass question.
- **`SpectrumMeasuredViewConfig` has fourteen fields.** No field is unused, but if it grows again — a
  peak-hold colour, a hold time, an overlap factor — that is the point to ask whether the behaviour
  half wants separating from the style half.
- **`WaveformDisplayConfig` grows by one child key per view**, which is the one axis on which the host
  is still coupled to the set of views. The capability queries removed the *menu* coupling only.
- **What is left of the OvertoneGenerator design after this set** is the harmonic-effects chain, and it
  is blocked on **D2, the engine algorithm benchmark**, which has never been run and for which no
  harness exists in `src/` — `ScopedTimer` is gone. D1, D3 and D4 depend on its result, D7/D8/D9 depend
  on those, and most of D11 depends on the chain existing. D11's harmonic-count control and O2's bus
  targeting are the two remaining items that do *not* route through the benchmark; the second needs the
  modulation router, which does not exist.
