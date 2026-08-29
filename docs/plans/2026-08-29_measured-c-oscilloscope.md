# Measured views, plan C — the measured waveform

**Status: FINISHED 2026-08-29.** All four chapters done and committed. It is plan **C of four**,
written in one session on 2026-08-29 and meant to run in order: **A → B → C → D**. Plans A, B and C
are finished; **D is now the active plan** — remove its ⛔ banner before starting it. All four carry
the same date, so "the most recently touched plan is active" would otherwise pick the wrong file after
a context reset.

**What landed.** `src/Core/Analysis/WaveformTrigger` (the hysteresis crossing search),
`Views/WaveformMeasuredViewComponent` + its config (the oscilloscope), the tap threaded from
`OvertoneEngine` to the block, and the chrome: a `View` folder, a `Time` folder, and a label naming
the current view. **W5 is closed and its open branch — the triggering rule — is closed with it.**

**Verification.** Seven trigger cases plus the full unit suite, six screenshot baselines (four
re-approved for the label, two new for the measured view), and the three null fixtures still
bit-identical at RMS 0.000000. `check_doc_links.py` and `check_comments.py` both at 0.

**The open question plan A left for this plan is answered.** `getScaleMode()`'s `Normalised`
placeholder is gone. The host asks each view `supportsScaleModes()` / `supportsTimeBase()` and builds
the menu from the answers, so a folder that does not apply is **not offered** rather than offered and
quietly meaning nothing. Put to the developer as a fork on 2026-08-29; they chose the virtual
capability queries over a `dynamic_cast` chain and over a host-side `ViewType` switch.

**Three corrections this plan made to things it inherited as true:**
1. **"Only the computed waveform is screenshot-testable" (W5) is false.** Its own wording left the
   hatch — "without a fixed synthetic state" — and a posed tap is that state. Two measured baselines
   exist.
2. **"A sine plus a strong high harmonic still triggers on the fundamental's crossing" (Chapter 1) is
   false.** The composite crosses earlier, consistently. Stability is the contract, not phase.
3. **The label could not go in `paint()`.** JUCE paints a parent before its children, so it would have
   been covered by the trace. `paintOverChildren()` is the hook, and no baseline would have reported
   the mistake usefully.

**Two deviations in Chapter 1, both recorded in its own steps below.** `findStart()` takes the
hysteresis fraction as a parameter — the sketched signature had no way to receive a value the same
chapter says is config-authored — and the search runs forwards rather than backwards, which reaches
the same answer and is far easier to state correctly.

**Drift against the codebase: none, and three things A and B left are now inputs to this plan.**
- `WaveformViewComponent` exists as the socket, and **deliberately declares no tick** — so this view
  owns its own timer, which is what decision 5 wanted anyway.
- `AudioTap` exists on `OvertoneEngine`, reachable as `getOutputTap()`. `readLatestMono()` returns
  **false meaning "keep your previous frame"**, which Chapter 2 must honour rather than swallow.
- **`Constants::analysisMaxWindowMilliseconds` is 50 ms, and it is a ceiling rather than a menu.**
  Chapter 3's time options live on this view's own config and must stay at or under it; raising one
  past it silently shortens the trigger's backwards search rather than failing. That closes the
  "the two numbers must agree" note in Chapter 3 — this is the number to agree with.
- **`WaveformDisplayComponent::getScaleMode()` currently returns `Normalised` whenever the current
  view is not the computed one**, which is a placeholder plan A left explicitly for this plan to
  replace. Chapter 3 has to decide what the `Scale` folder shows while the measured view is up.

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md` decision **W5** — *"a
real oscilloscope exists alongside the computed cycle"*, half-built on 2026-08-28 when the computed
half shipped — plus the 2026-08-29 grilling session. W5's stated open branch was the triggering rule;
decisions 6, 7 and 8 below close it. The full twelve-decision record lives in plan B.

**Why this is the first plan in the set that puts audio on screen.** A and B are structure and
plumbing; this is where the tap is proved by eye. It is also where the block stops being purely
read-only in the sense its header claims — it still writes no state, but it now depends on the audio
thread, which is a different kind of dependency and the header has to say so.

---

## The four decisions this plan rests on

6. **The trigger is signal-derived, with hysteresis.** Search the history backwards for a rising zero
   crossing that has first fallen below a negative hysteresis band, and draw from there. **The
   hysteresis is not optional**: an additive patch with 512 partials has many zero crossings per cycle,
   so a naive rising-edge search latches onto a high harmonic and jitters exactly as badly as no
   trigger at all. The band is **relative to the window's own peak**, never an authored absolute — a
   fixed threshold is correct at exactly one level.

   *Rejected:* a synth-derived trigger, where the engine publishes the newest voice's period and the
   trace aligns to it. It is genuinely the better scope *for this block* — exact, jitter-free, and
   nearly free, since `computeTunedFrequency()` already produces the number and one more atomic would
   carry it. It loses on two counts. First, **the triggering logic would not travel with the
   primitive**: decision 1 made the tap general because more analyzers are coming, and a post-effects
   scope has no fundamental to ask for, so it would grow a signal-derived trigger anyway and the plugin
   would hold two implementations disagreeing about what "stable" means — in the one place W3 says
   comparison is the point. Second, **the tap sits after the output module and the per-voice
   envelopes**, so what it holds is not phase-locked to any single voice once two notes sound: exact
   for one voice and quietly wrong for two, which reads as a bug rather than as W5's accepted
   "unreadable above one or two voices". *It remains available later as an additive "sync to note"
   option, which is why it was not built now rather than never.*

7. **The time base is user-selected from the menu — a few millisecond options — not derived from the
   signal.** *The developer's reason, which invalidated the recommendation rather than outweighing
   it:* "the signal coming out of this portion of the oscillator is not guaranteed to be harmonic,
   doing cycle detection might break whereas a user selectable timing window is always going to work."
   **D5's ratio array exists precisely to allow a non-harmonic series**, and D9's remap insert is what
   will start writing arbitrary ratios into it — so a stretched or inharmonic patch has no period for
   cycle detection to find.

   *Rejected:* a fixed authored time window (real-scope behaviour, comparable against other scopes in
   the chain by W3's own argument — but one bass cycle at 50 Hz and a solid block at 1 kHz), and an
   adaptive window of N detected periods (it would make the computed and measured waveforms directly
   comparable, which is the block's whole reason for carrying both, and decision 6's crossing search
   already yields the period for free — but it is the option the inharmonic argument kills, and it
   would have worked today and silently degraded exactly when the remap insert landed, the same class
   of trap as the ratio array not being honoured in the computed view).

   **Triggering survives this unchanged.** Decision 6 needs a crossing, never a period, so it works on
   inharmonic content — the trace is simply less stable there, which is honest rather than broken.

8. **View switching lives in the menu, and the block draws its current view's name.** A `View` folder
   beside `Scale` and `Time`: no new chrome, zero horizontal space, and consistent with the host W2
   built to absorb exactly this. *Rejected:* a visible three-way selector in the block's header — it
   would make the block's most frequent interaction one click instead of two, and would double as the
   label the menu does not provide; it loses on horizontal space in a block sharing a row with three
   others. **The label is a consequence of that rejection, not a decoration:** computed and measured
   waveforms look similar *by design*, so without a selector nothing on screen answers "am I looking at
   what I drew, or at what I am hearing?" That ambiguity is a bug that nothing would ever report.

10. **The view averages the tap's channels to mono and says so in its header** — see plan B. Its
    producer is mono today, so this is currently a distinction without a difference; it is the contract
    that matters, because it decides what happens the first time a stereo tap appears.

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Core/Analysis/WaveformTrigger.h` / `.cpp` | The trigger search, as a free-standing testable function. No component, no JUCE UI — the same shape `WaveformReconstruction` already set for the computed half. |
| `src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h` / `.cpp` | The view: owns its timer, reads the tap, triggers, draws. |
| `src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h` | Its style/behaviour config. |
| `src/Tests/UnitTests/WaveformTriggerTests.cpp` | The trigger against synthetic buffers. |
| `docs/human-documentation/src/Core/Analysis/WaveformTrigger.md` | Mirrored doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`, `.../WaveformMeasuredViewConfig.md` | Mirrored docs. |

**Modified:**

| File | What |
|---|---|
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | Gains the `View` folder, the `Time` folder, the view label, the switch, and the `AudioTap&`. |
| `src/Generate/Overtone/Units/WaveformDisplayConfig.h` | The time-base option list, the label's font/placement. |
| `src/Generate/Overtone/OvertoneComponent.h` / `.cpp`, `src/PluginEditor.cpp` | Thread the engine's tap reference down to the block. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp` | The new view's keys and config registration. |
| `src/Tests/ScreenshotTestRunner.h` / `.cpp` | The computed-view baselines gain a label and must be re-approved; a measured-view entry over a **posed, silent** tap. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trip case. |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md` | As the work makes them stale. |

---

## Chapter 1 — The trigger, headless

Extracted before it is used, for the same reason `WaveformReconstruction` was: the design record says
**only the computed view is screenshot-testable**, so this view's correctness has to come from unit
tests or from nowhere. A free function over a buffer is testable; the same logic inside a timer-driven
component is not.

### The interface

```cpp
namespace WaveformTrigger
{
    /** Index into `samples` where a trace of `windowLength` should start, or the newest possible
        start if no qualifying crossing exists. Never returns an index that would read past the end. */
    int findStart(const float* samples, int numSamples, int windowLength) noexcept;
}
```

The search, stated so it can be implemented without re-deriving it:

1. Compute the window's peak magnitude; the hysteresis band is a fraction of it, authored in config.
2. Walk backwards from the newest sample that could start a full window.
3. A crossing qualifies when the signal is at or above zero *and* has been below `-band` more recently
   than the last qualifying crossing — the band is what makes a high harmonic's wiggle fail to
   re-trigger.
4. **If nothing qualifies, return the newest valid start rather than failing.** A silent or DC buffer
   has no crossings; drawing an untriggered trace is right, and a view that refuses to draw is not.

### Steps

- [x] Create `WaveformTrigger.h` / `.cpp`. **Signature deviation:** `findStart()` takes a
      `hysteresisFraction` parameter. The sketched signature had none, but step 1 of this chapter
      says the band is "a fraction of it, authored in config" — so the value has to arrive from the
      caller, and hardcoding it in `Core/` would put a view's tuning decision in the wrong place.
      **Implementation deviation:** the scan runs **forwards**, remembering the last qualifying
      crossing, rather than backwards from the newest valid start. Same answer; "has fallen below the
      band since the previous trigger" is a fact about the past, so the state machine wants to run in
      the direction the audio did.
- [x] Tests: a clean sine triggers at the same phase regardless of where the window starts; a sine
      plus a strong high harmonic ~~still triggers on the fundamental's crossing~~ **still triggers at
      a stable phase** (**this is the test the whole hysteresis design exists for** — assert it fails
      without the band); silence returns the fallback; a DC offset returns the fallback; a window
      longer than the buffer is rejected.

      **The struck-through claim is wrong, and it was measured rather than assumed.** With a strong
      high harmonic the composite crosses zero *earlier* than the fundamental does — consistently, at
      fundamental phase 0.942 rather than 0.0 — so an assertion pinned to the fundamental's crossing
      would fail on correct behaviour. **Stability across buffer offsets is the contract; landing on
      a particular phase is not.** Verified in a throwaway simulation before the C++ was written:
      four offsets give 0.94208, 0.94208, 0.94208 and 0.94333.

      **The negative control is what stops the suite passing for the wrong reason** — every stability
      assertion is also satisfied by a trigger that never moves because it never fires. Band removed,
      the same signal lands at 0.061, 0.542, 0.542 and 0.539: half a cycle out, so the trace flips
      between drawing a peak and drawing a trough.

      Three cases added beyond the list: negative DC (a different path through the state machine —
      it arms immediately and never rises to trigger), a window exactly the buffer's size (one legal
      answer, so a trigger ignoring the bound is caught), and a spread of window lengths asserting
      every result leaves a full window in range — the contract a caller relies on to skip its own
      bounds check.
- [x] `python scripts/run_unit_tests.py --filter WaveformTrigger` passes. The full suite passes too,
      and `check_comments.py` is at 0.
- [x] Commit.

**A distinction Chapter 2 must not undo:** a buffer with no qualifying crossing returns the newest
drawable window, and there is deliberately **no way for the view to tell that from a real trigger**.
A view that drew differently for "untriggered" would be showing the user an internal state they
cannot act on. `-1` means only that the request itself was unservable.

---

## Chapter 2 — The view

A `WaveformViewComponent` subclass owning a `juce::Timer` — decision 5's placement, and the reason it
beat a shared editor tick is that **the timer's lifetime tracks the view's own state**: a block sitting
in the computed view runs nothing, with no subscription to manage and no "is anyone looking at this"
bookkeeping.

On each tick it calls `readLatestMono()`, and **on false it keeps its previous frame and repaints
nothing** — that is the whole visible consequence of decision 4, and it must not be silently swallowed
into a redraw of stale data as though it succeeded.

The vertical axis reuses the computed view's two `ScaleMode` semantics where they transfer and must say
where they do not: normalised divides by the frame's own peak; absolute needs a reference, and **the
computed view's reference — the default sawtooth's peak — is the wrong one here**, because this signal
has already passed through the envelope and the output module. Use a fixed ±1 full-scale reference
instead, which is what a real scope shows and what makes clipping visible. Write the difference into
both headers; two scale modes that share a name and mean different things is exactly the drift the
mirrored docs exist to prevent.

### Steps

- [x] Create the view, its config and its keys; register in `ConfigFactory`.
- [x] Timer at the block's refresh rate, started in `visibilityChanged`/on selection and stopped
      otherwise. 30 Hz rather than 60 — this is a picture of audio, not a control being dragged, and
      half the redraws is half the tap reads and half the trigger searches for a difference the eye
      does not resolve on a trace this size.
- [x] Read → trigger → draw, with the false-return path keeping the previous frame.
- [x] Thread the `AudioTap&` from `OvertoneEngine` through `PluginEditor` and `OvertoneComponent`.
      Via a **narrow `AddictiveAudioProcessor::getGeneratorOutputTap()`** rather than by exposing the
      engine — decision 5's typed path, kept as narrow as it claims to be.
- [x] Commit.

**Three things landed that this chapter did not name, each recorded where it is used:**
- **`ScaleMode` moved onto `WaveformViewComponent`**, so the two views name one definition instead of
  two identical enums. It is shared vocabulary, **not** a contract: no virtual setter is declared,
  because that would be the same mistake the missing tick avoids — a promise a dB-axis spectrum could
  not honour. Source-compatible, since the enum is still reachable through either view.
- **`refreshNow()`** exists for the headless harness, which never runs a timer. Chapter 3's
  measured-view baseline has no other way to put a deterministic frame on screen.
- **`setWindowMilliseconds()` clamps to `Constants::analysisMaxWindowMilliseconds`** rather than
  trusting its caller, so Chapter 3's `Time` options cannot silently eat the trigger's search
  headroom. That is the coupling this plan's Status names, enforced in code rather than by memory.

**Scope note: nothing selects the measured view yet, so it is built but never shown.** That is this
chapter's boundary rather than an oversight — the `View` folder is Chapter 3 — and it is why the four
computed-view baselines are still pixel-identical at this point. The view's own correctness therefore
rests entirely on `WaveformTriggerTests` plus the baseline Chapter 3 adds.

**Four existing call sites took the new constructor argument:** `OvertoneComponent`, `PluginEditor`,
and the `OvertoneComponent` constructions inside `TuningPanelComponentTests` and
`OutputSectionComponentTests`. `ScreenshotTestRunner` gets **one deliberately unprepared tap** — a
headless render has no audio thread to fill it, and an unprepared tap reads as silence, which is what
the computed-view entries want behind them.

---

## Chapter 3 — The chrome: two menu folders and a label

The menu gains `View` (three leaves — the third is inert until plan D, and should be **absent rather
than disabled** until then, since a menu entry that does nothing is worse than one that is missing) and
`Time` (the millisecond options). The label draws the current view's name.

**The time options need choosing once and writing down.** A spread covering a single bass cycle up to
several tens of milliseconds is the target; the largest one is what sized the tap's capacity in plan B
Chapter 4, so the two numbers must agree and the plan that changes one has to change the other.

### Steps

- [x] Add the `View` and `Time` folders to the existing menu. Both are built from **capability
      queries on the current view**, not from its type, so adding the spectrum does not touch the
      host. The spectrum leaf is **absent** rather than present-and-disabled, as this chapter asked.
- [x] Draw the view label; add its colour key and font. **In `paintOverChildren()`, not `paint()`** —
      JUCE runs a parent's `paint()` before its children, so a label drawn there is covered by the
      trace filling the content box. This hook is the parent's equivalent of the position the options
      button holds by being the last child added. Caught by reasoning about the order, not by the
      baseline, which would have shown a missing label as "0.18% differing" either way.
- [x] **Re-approve the four computed-view screenshot baselines** — they move by exactly one label, and
      this is the plan where that is expected. Inspect the diff rather than approving blind.
      **All four moved 0.18%, identically. Inspected**: one label top-left mirroring the caret, with
      the sawtooth and its Gibbs overshoot untouched.
- [x] Add a measured-view baseline over a **posed, silent** tap: it draws a flat line, which is
      deterministic and pins the view's chrome, axes and label without needing live audio.
      **Silence is posed into the tap rather than left unprepared**, which matters: an unprepared tap
      makes `captureFrame()` return early, so the picture would be identical whether or not the read
      path worked at all. Posing silence runs the whole read → trigger → copy → draw path and leaves
      only the data trivial.
- [x] **A second measured baseline, over a 200 Hz sine, beyond what this chapter asked for.** The
      silent frame cannot distinguish a working trigger from a broken one, a correct window length
      from a wrong one, or right scaling from doubled — every one of those still draws a flat line on
      silence. The sine makes all three visible at once as **four whole cycles** in the 20 ms window,
      where a partial cycle at either edge means the trigger moved. It is the visual counterpart to
      `WaveformTriggerTests`, which pins the same property numerically but cannot see the drawing.
- [x] `python scripts/run_screenshot_tests.py --details`, `run_unit_tests.py`, `run_null_tests.py`.
      All pass; the three null fixtures are still bit-identical at RMS 0.000000.
- [x] Commit.

**The time options are 5 / 10 / 20 / 50 ms, and they live on the block's config rather than the
view's.** The view can draw a window of any length; *which* lengths a user picks between is a menu
decision, and the menu belongs to the block. 50 ms is the ceiling
`Constants::analysisTapCapacitySamples` was sized for — so the "two numbers must agree" note above is
now discharged, and this list is where the rule is kept. The view clamps as a backstop.

**One thing to look at in the real plugin rather than in a baseline:** on the sine frame the trace
passes behind the label, and while the label stays legible it is lower-contrast there than over an
empty corner. A baseline cannot judge that; it needs eyes on the running plugin.

---

## Chapter 4 — Documentation

- [x] `docs/glossary.md` — **trigger** and **time base** as project vocabulary.
- [x] `docs/lessons.md` — **two entries**. The hysteresis result as planned, sharpened by what the
      measurement actually showed: the failure is **not** "looks like jitter" but a **half-cycle
      flip**, the trace alternating between a peak and a trough. Plus the second trap in the same
      file — the obvious test assertion is wrong, so simulate before writing assertions. The second
      entry is the `paintOverChildren()` one, which a baseline cannot report usefully.
- [x] Mirrored docs for the trigger, the view and its config, carrying decisions 6, 7 and 8 **with
      their rejected alternatives** — decision 7 especially, since the inharmonic argument is the kind
      of reasoning a later session would otherwise re-litigate straight back into cycle detection.
- [x] `WaveformDisplayComponent.md` — the block is no longer purely read-only in the sense its header
      claims. It still writes nothing, but it now depends on the audio thread. **Stated precisely**:
      "reads state and never writes it" is still true; "needs nothing from the audio thread" is now
      true only of the computed view.
- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — tick **W5**; note that its open branch
      (the triggering rule) is closed and how. **Also struck its screenshot-testability claim**, with
      the reasoning and the generalisation: *"depends on live audio" is not the same as "cannot be
      baselined", and the difference is whether the data source can be posed.*
- [x] `docs/plugin-vision.md` §22.8 — the measured waveform is built.
- [x] **Not in this list, but required by the mirroring rule:** `WaveformViewComponent.md` (capability
      queries, and three sentences that went stale with them), `WaveformComputedViewComponent.md`
      (Absolute now means something different in the sibling view), `WaveformDisplayConfig.md` (five
      new fields), `Views/_module.md`, `Core/Analysis/_module.md`, `docs/structure.md`, and
      `docs/conventions.md` → "Host and view", which gains the capability-query rule and the
      `paintOverChildren()` rule.
- [x] `check_doc_links.py`, `check_comments.py --details`. Both 0.
- [x] Commit.

---

## Known issues

*Appended to as work proceeds. First input to plan D.*

- **Sync-to-note triggering** is designed-and-declined, not undesigned. If the scope proves unstable in
  practice on harmonic content, decision 6's rejected option is the fix and it is cheap.
- **W5's accepted cost is now real**: the trace is a polyphonic sum and is unreadable above one or two
  voices. Nothing mitigates it and nothing was meant to.
- **Nothing has been looked at under real audio.** Every measured frame drawn so far was posed. Three
  things need eyes on the running plugin rather than a baseline: the **label's contrast** where the
  trace passes behind it, the **30 Hz refresh rate** feeling right, and the **trigger's stability on a
  real 512-partial patch** — the hysteresis fraction of 0.5 was tuned against one synthetic signal.
- **Plan D inherits the capability queries and should need no host edit for its menu** — the spectrum
  answers `false` to both and gets neither folder. It **does** still need a child key on
  `WaveformDisplayConfig` and an entry in the host's `ViewType`, so "no host edit" is true of the menu
  and not of construction.
- **A third capability query would be a smell.** Scale and time base are genuinely independent; if the
  spectrum wants a third boolean, that is the point to ask for a general mechanism instead.
- **`Constants::analysisMaxWindowMilliseconds` is now enforced in three places** — the constant, the
  block's option list, and the view's clamp — and owned by none of them. Nothing fails if the list is
  wrong; it just draws a shorter trace than it says.
