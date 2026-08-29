# Measured views, plan A — the view host

**Status: ACTIVE. Nothing started.** This is plan **A of four**, written in one session on 2026-08-29
and meant to run in order: **A → B → C → D**. The other three carry a ⛔ banner saying so. When A is
finished, B becomes active.

- **A (this file)** — split the display block into a host and one view class. No new behaviour.
- **B** — `docs/plans/2026-08-29_measured-b-audio-ui-tap.md`, the lock-free audio→UI tap.
- **C** — `docs/plans/2026-08-29_measured-c-oscilloscope.md`, the measured waveform view.
- **D** — `docs/plans/2026-08-29_measured-d-spectrum.md`, the measured spectrum view.

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md` — prerequisite **P2**
and decisions **W1**, **W2**, **W3** and **W5** — plus a grilling session on 2026-08-29 that settled
the twelve things P2 left open. That file holds the *why* for the views existing; this set holds the
*what*. The twelve decisions are recorded in full in plan B, which is where most of them bite; this
file repeats only the two it rests on.

**Why this plan exists at all, and why it is first.** The block is about to acquire a trigger search,
a time base, a 4096-point FFT, a window function, per-bin asymmetric smoothing, a log frequency axis
and a dB axis — on top of the inverse-FFT reconstruction and two scale modes it already carries. That
is three unrelated jobs in one class. `OvertoneComponent`'s own header already made this argument one
level up: it says it stays short *because* the row's blocks were extracted, and "before the blocks
were extracted it" names the problem being solved. This block is now doing to itself exactly what the
generator row did to itself.

It goes first because **it is the only plan in the set a screenshot baseline can fully verify.** A
pure structural change must come back pixel-identical, so any movement is unambiguous. Folded into C,
a shifted baseline could be the refactor or the new view, and separating them would mean bisecting.

---

## The two decisions this plan rests on

1. **Each component does one thing; a host switches between them.** Settled 2026-08-29 in the
   developer's own words. *Rejected:* one component with a `View` enum and a branching `paint()`
   (simplest to reach, and the menu already talks to that class — but it puts the trigger search and
   the smoothing inside a class that needs a parented, painted, timer-driven instance to exercise,
   and the design record says only the computed view is screenshot-testable, so the measured views'
   correctness has to come from unit tests or from nowhere). *Also rejected:* extracting only the
   logic and keeping one component (it would buy the testability without the key-count cost, and it
   matches what this block already did with `WaveformReconstruction` — the developer chose the
   fuller split anyway).

2. **This plan adds no pixels.** The view label and the `View` menu folder both belong to plan C, not
   here, and the reason is not scope discipline but verification: a label changes the rendering, and
   this plan's entire safety property is that its four existing baselines come back unchanged. A plan
   that moves pixels cannot prove it only moved structure.

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h` / `.cpp` | The computed cycle, extracted: reconstruction, both scale modes, the two domain-state watches, and the trace drawing. No chrome, no menu, no panel. |
| `src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h` | Its own style config, beside it as every other component/config pair is. |
| `docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md` | The new folder's module doc, per the mirroring rule. |

**Modified:**

| File | What |
|---|---|
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | Becomes the host: panel, padding, options button, menu, and one owned child view. Loses the reconstruction, the scale modes and the watches. |
| `src/Generate/Overtone/Units/WaveformDisplayConfig.h` | Keeps the chrome keys; the trace key moves to the view's config. |
| `src/Graphics/Configs/ConfigKeys.h` | A `WaveformComputedViewType`; `WaveformDisplay_Trace` moves into the view's own key block. |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | Registration and accessors for the new config, following the existing get/set pairs. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | The new config's round-trip case. |
| `docs/structure.md` | The new `Views/` folder and its three files. |
| `docs/conventions.md` | The host/view rule from decision 1. |
| `docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`, `.../WaveformDisplayConfig.md`, `.../_module.md` | The block's reasoning splits in two. |

**Explicitly NOT touched:** `src/Tests/ScreenshotTestRunner.cpp`. Its four waveform entries construct
`WaveformDisplayComponent` and call `setScaleMode()`; both must keep working unchanged, and that they
do is this plan's verification. If an entry needs editing, the refactor changed behaviour and is wrong.

---

## Chapter 1 — Extract the computed view

The move is mechanical but the seam is not. What leaves is everything that knows about *harmonics*;
what stays is everything that knows about *being a block in a row*. Drawing that line correctly now is
what makes plans C and D drop-in rather than another refactor: the two measured views will know about
audio samples and nothing about harmonics, and they have to fit the same socket.

The child is a plain `BaseComponent`-family component, not a `PanelComponent` — the host already paints
the panel, and a second panel inside it would resolve and paint a second background and outline over
the first. This is the same reasoning the last plan recorded for why the block's own config carries no
background, outline or fixed size: one place decides an appearance, or the loser loses silently.

### The interface

The host must be able to hold any of the three views behind one type, so the child derives from a small
abstract base declared in its own header:

- `WaveformViewComponent` — the shared base. Gives the host a virtual destructor and nothing else it
  does not need. **It deliberately declares no `update()` or `refresh()`**: the computed view is driven
  by domain-state watches, the measured ones by their own timers, and a base-class tick would be a
  contract two of the three do not honour. The host switches views; it does not drive them.
- `WaveformComputedViewComponent : WaveformViewComponent` — keeps `ScaleMode`, `getScaleMode()` and
  `setScaleMode()` exactly as they are today, including `setScaleMode()`'s stated reason for being
  public (a headless test poses a mode without opening a menu, which it cannot do because a menu needs
  a parented anchor).

The constructor takes the same two references the block takes today, `DomainStateRegistry&` and
`DomainStateWatcher&`, and registers the same two watches. Its destructor still calls `unwatchAll`.

### Steps

- [ ] Create `Views/` under `Units/`, with `WaveformComputedViewComponent.h`/`.cpp` and
      `WaveformComputedViewConfig.h`.
- [ ] Move into it, unchanged: the reconstruction call, the absolute-mode reference computed from
      declared defaults, both scale modes, the two watches, and `paint()`'s trace drawing and clipping.
- [ ] Move `WaveformDisplay_Trace` to the view's own config, leaving the chrome keys on the host's.
- [ ] Register the config in `ConfigFactory`; add its round-trip case to `ConfigFactoryTests.cpp`.
- [ ] Verify `python scripts/run_unit_tests.py` passes.

---

## Chapter 2 — The host

The host keeps the panel, the padding, the options button and the menu, and gains one owned child that
fills its content area. It holds the `DomainStateRegistry&` and `DomainStateWatcher&` it already holds
and passes them to the child rather than using them itself — after this chapter the host reads no
domain state at all.

The child is stored as `std::unique_ptr<WaveformViewComponent>` even though only one concrete type
exists, because plan C's switch is then a re-assignment rather than a type change. **The switching
mechanism itself is not built here** — there is nothing to switch to, and building a selector against
one option is the mistake W2 already declined to make about the view selector.

`setScaleMode()` stays reachable on the host as a forwarding call, because `ScreenshotTestRunner`'s two
absolute-mode entries call it and this plan must not edit them.

### Steps

- [ ] Strip the reconstruction, the scale modes and the watches out of `WaveformDisplayComponent`.
- [ ] Add the owned child, constructed in the constructor and laid out in `resized()` to the content
      area the padding already defines.
- [ ] Forward `setScaleMode()` and `getScaleMode()` to the child.
- [ ] Keep the options menu wired to the same action it drives today, now via the forwarder.
- [ ] Run `python scripts/run_screenshot_tests.py --details`. **All four waveform baselines must pass
      unapproved.** A single differing pixel means behaviour moved and the chapter is not done.
- [ ] Run `python scripts/run_unit_tests.py` and `python scripts/run_null_tests.py`.
- [ ] Commit, scoped to this plan.

---

## Chapter 3 — Documentation

- [ ] `docs/structure.md` — the new `Views/` folder and its three files.
- [ ] `docs/conventions.md` — record the host/view rule from decision 1: *each component does one
      thing; a host switches between them*. Include why the abstract base declares no tick.
- [ ] Split `WaveformDisplayComponent.md` — the chrome and hosting reasoning stays; the reconstruction,
      scale-mode and absolute-reference reasoning moves to the view's new doc. **Nothing may be deleted
      without landing somewhere**, per the relocation rule.
- [ ] Create `Views/_module.md`, and add the new files to `Overtone/_module.md`'s Reference list —
      **while also closing the three pre-existing gaps that list already had** (`OvertoneConfig.md`,
      `OutputSectionComponent.md`, `OutputSectionConfig.md`), which the last plan flagged and left.
- [ ] `python scripts/check_doc_links.py` and `python scripts/check_comments.py --details`.
- [ ] Commit.

---

## Known issues

*Appended to as work proceeds. First input to plan B.*

- **The block's fourteen colour keys are about to become three sets of them.** Splitting the class
  splits its key block, and plans C and D each add their own. The last plan already found the key
  count ran to fourteen against an estimate of two; nothing here prevents that recurring, and rule 7
  (share a colour key only between owners co-located by design) means the three views will not share
  theirs despite resolving to the same palette roles.
