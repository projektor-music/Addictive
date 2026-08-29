# Measured views, plan C — the measured waveform

⛔ **Do not start this plan yet.** It is plan **C of four**, written in one session on 2026-08-29 and
meant to run in order: **A → B → C → D**. Plan A
(`docs/plans/2026-08-29_measured-a-view-host.md`) and plan B
(`docs/plans/2026-08-29_measured-b-audio-ui-tap.md`) must finish first — A creates the socket this view
plugs into, and B creates the data it draws. All four carry the same date, so "the most recently
touched plan is active" would otherwise pick the wrong file after a context reset.

**Status: not started. Blocked on A and B.**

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

- [ ] Create `WaveformTrigger.h` / `.cpp`.
- [ ] Tests: a clean sine triggers at the same phase regardless of where the window starts; a sine
      plus a strong high harmonic still triggers on the fundamental's crossing (**this is the test the
      whole hysteresis design exists for** — assert it fails without the band); silence returns the
      fallback; a DC offset returns the fallback; a window longer than the buffer is rejected.
- [ ] `python scripts/run_unit_tests.py --filter WaveformTrigger` passes.
- [ ] Commit.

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

- [ ] Create the view, its config and its keys; register in `ConfigFactory`.
- [ ] Timer at the block's refresh rate, started in `visibilityChanged`/on selection and stopped
      otherwise.
- [ ] Read → trigger → draw, with the false-return path keeping the previous frame.
- [ ] Thread the `AudioTap&` from `OvertoneEngine` through `PluginEditor` and `OvertoneComponent`.
- [ ] Commit.

---

## Chapter 3 — The chrome: two menu folders and a label

The menu gains `View` (three leaves — the third is inert until plan D, and should be **absent rather
than disabled** until then, since a menu entry that does nothing is worse than one that is missing) and
`Time` (the millisecond options). The label draws the current view's name.

**The time options need choosing once and writing down.** A spread covering a single bass cycle up to
several tens of milliseconds is the target; the largest one is what sized the tap's capacity in plan B
Chapter 4, so the two numbers must agree and the plan that changes one has to change the other.

### Steps

- [ ] Add the `View` and `Time` folders to the existing menu.
- [ ] Draw the view label; add its colour key and font.
- [ ] **Re-approve the four computed-view screenshot baselines** — they move by exactly one label, and
      this is the plan where that is expected. Inspect the diff rather than approving blind.
- [ ] Add a measured-view baseline over a **posed, silent** tap: it draws a flat line, which is
      deterministic and pins the view's chrome, axes and label without needing live audio.
- [ ] `python scripts/run_screenshot_tests.py --details`, `run_unit_tests.py`, `run_null_tests.py`.
- [ ] Commit.

---

## Chapter 4 — Documentation

- [ ] `docs/glossary.md` — **trigger** and **time base** as project vocabulary.
- [ ] `docs/lessons.md` — the hysteresis result is a strong candidate: a rising-zero-crossing trigger
      is the textbook answer and is useless on additive content without a band, and the failure looks
      like jitter rather than like a bug.
- [ ] Mirrored docs for the trigger, the view and its config, carrying decisions 6, 7 and 8 **with
      their rejected alternatives** — decision 7 especially, since the inharmonic argument is the kind
      of reasoning a later session would otherwise re-litigate straight back into cycle detection.
- [ ] `WaveformDisplayComponent.md` — the block is no longer purely read-only in the sense its header
      claims. It still writes nothing, but it now depends on the audio thread.
- [ ] `docs/plans/2026-08-25_overtone-generator-design.md` — tick **W5**; note that its open branch
      (the triggering rule) is closed and how.
- [ ] `docs/plugin-vision.md` §22.8 — the measured waveform is built.
- [ ] `check_doc_links.py`, `check_comments.py --details`.
- [ ] Commit.

---

## Known issues

*Appended to as work proceeds. First input to plan D.*

- **Sync-to-note triggering** is designed-and-declined, not undesigned. If the scope proves unstable in
  practice on harmonic content, decision 6's rejected option is the fix and it is cheap.
- **W5's accepted cost is now real**: the trace is a polyphonic sum and is unreadable above one or two
  voices. Nothing mitigates it and nothing was meant to.
