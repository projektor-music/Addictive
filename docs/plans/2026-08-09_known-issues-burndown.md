# Known-Issues Burndown — Implementation Plan (DRAFT, pre-grill)

## Context

This plan is built directly from the audited "Known issues / follow-ups" section of
`docs/plans/2026-07-17_codebase-cleanup.md`, which closed 2026-08-09. That list had accumulated across
seven chapters of work as the place to park anything found-but-out-of-scope, and the audit on the
closing day established which entries are genuinely open: **13 were already resolved by later chapters
and never struck, roughly 27 still need something.** This plan is the other half of that audit — the
27, organised into buildable units.

**It is a different kind of plan from the one it follows.** The cleanup plan had a theme (make the
codebase coherent) and chapters that shared machinery. This one is a burndown: the items have almost
nothing in common except provenance, so the chapters here are grouped by **what kind of risk they
carry and who can resolve them**, not by subsystem. That grouping is a proposal, and it is the first
thing the grill should attack.

**⚠ THIS IS A PRE-GRILL DRAFT.** The developer has said explicitly that it will be grilled before
implementation. Accordingly:
- **Nothing here is settled**, including the chapter order and whether some chapters belong in this
  plan at all.
- **Where the reasoning behind an item is not recorded anywhere, this plan says so** rather than
  inventing a plausible one. Those are collected in "Questions for the grill" at the bottom and marked
  **❓** at their site. Per `CLAUDE.md`, a confidently wrong "why" is worse than an explicit gap.
- **Effort estimates are deliberately absent.** Several items are "measure first, then decide", and
  attaching a size to them before the measurement would be fiction.

### What this plan deliberately does NOT contain

- **§6.5 — forking JUCE's VST3 wrapper for sample-accurate automation.** Ruled 2026-08-09 to get its
  own dedicated plan. It is not here, and pulling it in would defeat that ruling. Its diagnosis stays
  written up in the closed plan.
- **Anything from `TODO.txt`.** That is the developer's private scratch list, never project scope
  (ruled 2026-08-08, defined in `docs/glossary.md`).
- **New feature work.** Every item traces to a specific Known-issues entry. If the grill wants to add
  feature work it should be a deliberate decision, not drift.

---

## Status

> # ▶▶ START HERE — created 2026-08-09. PARTIALLY GRILLED 2026-08-19. THIS FILE IS NOW PLANS B AND C.
>
> **This is no longer a single burndown.** The 2026-08-19 grilling session ruled that the 27 items
> share only *provenance*, which is not a design principle, and split them **by subsystem** into three
> plans — each owning one area of the code and one verification instrument:
>
> | | Plan | Contents | Verified by | State |
> |---|---|---|---|---|
> | **A** | `docs/plans/2026-08-19_plan-a-overtone-audio-path.md` | 2.1, 1.3, 1.4 | null + unit tests | **grilled, drafted** |
> | **B1** | `docs/plans/2026-08-19_plan-b1-layout-participant-interface.md` | Chapter 4 | screenshots + unit tests | **grilled, drafted** |
> | **B2** | `docs/plans/2026-08-19_plan-b2-tooling-tests-and-docs.md` | 1.2, 5.x, 6.x, 7.x, 8 | unit tests | **grilled, drafted** |
> | **C** | `docs/plans/2026-08-19_plan-c-menu-scroll.md` | Chapter 3 | its own measurement | **grilled, drafted** |
>
> **Order: A → B1 → B2 → C**, and the whole burndown completes **before the next feature
> implementation** — it is an extension of the closed codebase-cleanup plan, not work to interleave with
> features.
>
> **B became B1 + B2** partway through the grill: once Chapter 4 turned from a re-declaration into an
> interface extraction, it outweighed everything else in B combined. B1 is the one architectural change
> in the burndown; B2 is the mechanical remainder.
>
> **All four plans are drafted and fully grilled. This file's job is done** — every item now lives in a
> plan, and nothing should be implemented from here.
>
> **Items 1.3, 1.4 and 2.1 have left this file** for Plan A. Their chapters below are kept only as
> pointers; Plan A is the authority on all three.
>
> **Completed here: Chapter 1.1** — the `HarmonicEditor` use-after-free, committed as `e3831b9` on
> 2026-08-19, taken ahead of the grill under the carve-out that has since been spent. Its regression-test
> checkbox was resolved by the grill's fix-determinacy ruling (see `docs/conventions.md`): the fix was
> verified by inspection against a proven sibling, and no bespoke race test was built.
>
> **Fully grilled as of 2026-08-19 — all eleven questions are answered**, plus Chapter 3.4's. The
> answers are recorded in "Questions for the grill" at the bottom, which is now the authoritative
> section of this file: **where a chapter's body and an answer disagree, the answer wins**, because
> several chapter bodies were written from premises the grill overturned. Chapter 4 in particular is
> **not** what its body describes.
>
> **What to do next:** implement Plan A. Then split this file into Plan B and Plan C as separate dated
> plans, carrying the recorded answers into them — the chapter bodies here need rewriting against
> those answers, not copying verbatim.
>
> **Do not implement directly from this file.** It is a grilled *record*, not an executable plan; its
> chapter bodies still contain the superseded reasoning.
>
> **Provenance:** every item traces to the audited Known-issues list in
> `docs/plans/2026-07-17_codebase-cleanup.md`. That list is the authority on *why* each item exists;
> this plan is the authority on *what to do about it*. When they disagree, the audit block at the top
> of that section wins — it was verified against the code, the individual entries were not.

---

## Files to be touched

Everything below is scope-if-the-grill-keeps-it. Items the grill drops take their files with them.

**Source — behaviour changes**
- `src/Generate/Overtone/Units/HarmonicEditor.cpp` — SafePointer capture (1.1); outline-derived inset (5.2)
- `src/Generate/Overtone/OvertoneEngine.cpp` / `.h` — audio-thread allocation (2.1); note-off slot
  matching (1.3); negative-frequency amplitude recovery (1.4)
- `src/Graphics/Components/General/PanelComponent.h` / `.cpp` — expose outline width (5.2)
- `src/Graphics/Components/General/HeaderComponent.cpp` — document the `+2` clearance (5.3)
- `src/Graphics/Components/Interactive/MenuListComponent.cpp` / `.h` — scroll performance (3.x),
  scroll-position memory (3.3)
- `src/Graphics/Components/Interactive/MenuItemComponent.cpp` — opacity/buffering, if 3.1 points there
- `src/Graphics/Components/BaseInteractiveSliderComponent.h` — contract re-declaration (4.x)
- `src/Graphics/Components/BaseViewportComponent.h` — contract re-declaration (4.x)
- `src/Graphics/Configs/ConfigFactory.cpp` — panel header display text (6.3), if ruled

**Source — test infrastructure**
- `src/Tests/ScreenshotTestRunner.cpp` / `.h` — `buildDiffOverlay()` guard (1.2); `approve()`
  disambiguation (2.2 or its own home)
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — complete the round-trips
- `src/Tests/UnitTests/MenuListScaleTests.cpp` — the scroll-path measurement (3.1)
- `src/Tests/UnitTests/` — new cases for whatever 4.x re-declares, and for repeated open/close cycles

**Scripts**
- `scripts/new_file.py` — author stamp
- `scripts/check_warnings.py` — two hardcoded `docs/clang tidy check` references
- `scripts/run_unit_tests.py` — **new file**, if the grill rules it in
- `scripts/check_doc_links.py` — **new file**, if the grill rules it in
- `scripts/analyze_pitch_steps.py` — **NOT here.** It belongs to §6.5's own plan; noted only so it is
  not mistakenly rebuilt in this one

**Docs**
- `docs/human-documentation/src/Graphics/Components/General/PanelComponent.md` — broken link
- `docs/human-documentation/**` — mirrored docs for every file whose *design reasoning* changes
- `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md` — per the standing maintenance rules
- `docs/structure.md` — only if a file is added, moved or deleted
- `CLAUDE.md` — the working-cycle update (7.x), if ruled in
- **Folder rename:** `docs/clang tidy check/` → hyphenated

---

## Chapter 1 — Correctness defects in shipped code

These are the only items in the plan that can produce wrong behaviour in a user's DAW. They are first
because everything else is quality, tooling or documentation, and because two of them get *worse* with
work already planned (the AHDSR widens 1.3's window; more automation exercises 1.1). Three were found
by reading rather than by observation, which is worth stating plainly: **none has a reproduction case
attached except by construction**, so each needs a decision about whether to reproduce it first or fix
it on the strength of the code reading.

Design pattern: no new machinery. Each is a local fix to an existing class. **Systems touched:** the
graphics/parameter-listener boundary (1.1), the screenshot runner (1.2), and `OvertoneEngine`'s voice
pool and retuning path (1.3, 1.4). **Contract after this chapter:** no message-thread callback can
outlive its component; no diff overlay can read out of bounds; and the note-off/retune semantics are
either confirmed correct or fixed and documented.

### 1.1 — `HarmonicEditor::parameterChanged` captures raw `this` in `callAsync`

Both branches (`HarmonicEditor.cpp:163` and `:177`) queue a message-thread lambda holding a bare
`this`. `~HarmonicEditor()` removes all 1024 parameter listeners, which prevents *new* callbacks but
cannot cancel one already queued — so the lambda can run against a destroyed editor. Reachable by
closing the plugin window while a harmonic parameter is moving.

**This is the same defect 6.6 fixed in `TextLabelDraggableComponent`, in the same session, and it was
deliberately left** — that step's checkbox asked only that the risk be *checked*, and fixing a second
component would have widened a scoped step. The fix shape is therefore already proven in-tree.

- [x] Capture a `juce::Component::SafePointer<HarmonicEditor>` and null-check inside both lambdas,
  matching `TextLabelDraggableComponent::parameterValueChanged` exactly. *(Done 2026-08-19, `e3831b9`.
  One SafePointer is built at the top of `parameterChanged` and captured by both branches; the volume
  lambda's member accesses — `slopeSlider`, `config`, `harmonic_volumes` — all go through it.)*
- [x] **Verify**: `run_screenshot_tests.py --details` — expect **zero** movement. This is a lifetime
  fix in an async path; no idle render can see it, in either direction. *(All screenshots passed,
  before and after. Prediction held.)*
- [x] **Verify**: unit suite green. *(`Addictive_Tests unittest` — all tests passed.)*
- [ ] ❓ **Is a regression test wanted, and is one even possible here?** Reproducing it means destroying
  a component with a callback in flight, which the suite has no pattern for today. The honest options
  are a test that constructs that race deliberately, or accepting that the fix is verified by
  inspection against a proven sibling. **No opinion recorded — this is a grill question.**

### 1.2 — `ScreenshotTestRunner::buildDiffOverlay()` reads out of bounds on a size mismatch

It sizes the overlay from the *baseline* and indexes both bitmaps with
`juce::Image::BitmapData::getPixelColour()`, which JUCE documents as doing no bounds checking. A
smaller `rendered` is an out-of-bounds read, not a garbled image.

**The reachable path is ordinary, which is what makes this worth fixing rather than noting.**
`percentPixelsDiffering()` tolerates a size mismatch by returning `-1.0` → `diffEntry()` converts to
100% → the entry Fails → `writeDetails && Fail` is exactly the condition that calls this. So changing
an entry's `width`/`height` in `registerEntries()` and running with `--details` walks straight into it,
and that is precisely when a developer *would* pass `--details`.

- [ ] Guard: return an empty image (or the baseline) when the sizes differ — there is no meaningful
  overlay to draw. Keep the existing contract comment, which already states that the caller is the one
  tolerating the mismatch.
- [ ] Add a unit case driving mismatched sizes through the guard.
- [ ] **Verify**: unit suite green; screenshots unaffected (this path only runs on failure).

### 1.3 — ~~⚠ UNCONFIRMED~~ **CONFIRMED — MOVED TO PLAN A**

> **No longer unconfirmed, and no longer this file's item.** The 2026-08-19 grill proved it by
> construction (`allocateNote()` ignores its `noteNumber` argument; `noteOff()` matches every slot with
> no `break`) and ruled **FIFO / oldest-slot-first** semantics. Full write-up in
> `docs/plans/2026-08-19_plan-a-overtone-audio-path.md` Chapter 2. The text below is the original entry, kept
> for provenance only — **do not implement from it.**

`noteOff()` (`:267-274`) clears `isActive` on **every** slot whose `midiNote` matches, while
`allocateNote()` never checks whether that pitch is already sounding. When one MIDI note occupies two
slots — reachable when a second note-on for a pitch arrives before its note-off — a single note-off
silences both.

**Raised by Claude from code reading, and the developer has not confirmed it is a real problem.** He
noted he would need to investigate what "multi-slot kill" means concretely. Today's instant cutoff (no
release phase) keeps the window narrow; **the incoming global AHDSR widens it a lot**, since a
still-ringing released voice can then share a pitch with a freshly struck one. Distinct from the
already-fixed unbounded-voice-growth bug (`e2cb1cb`).

- [ ] ❓ **Confirm it is real before designing a fix.** Fast repeated notes on one pitch, or overlapping
  MIDI, and listen for the first voice cutting the second. **Nothing should be built until this is
  either reproduced or dismissed.**
- [ ] ❓ **If real: which semantics are wanted?** Not recorded anywhere. At least three defensible
  answers — newest-slot-only, oldest-slot-only, or refuse to allocate a second slot for a sounding
  pitch — and they differ audibly under sustain pedal and fast repeats. **Grill question; do not pick
  one.**
- [ ] ❓ **Whether this belongs in this plan at all, or alongside the AHDSR work.** The Known-issues
  entry says "worth resolving **alongside** the AHDSR work rather than after it", which argues it is
  not this plan's item. **Grill question.**

### 1.4 — `retuneHarmonics()`'s amplitude recovery is wrong for negative-frequency harmonics — **MOVED TO PLAN A**

> **Ruled fix-now on 2026-08-19**, and reclassified: the fold-back path is a *sound-design feature
> candidate* destined for the configurable-constants system (P4), so this is a prerequisite for
> shipping that, not latent-bug hygiene. The fix needs no new state — one `std::copysign`. See
> `docs/plans/2026-08-19_plan-a-overtone-audio-path.md` Chapter 3 and `docs/plugin-vision.md` §20. Text below
> kept for provenance only — **do not implement from it.**

The already-running branch recovers the outgoing angle's sine as
`std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld))` (`OvertoneEngine.cpp:140`) — always non-negative,
correct only while the angle is in `(0, π)`. With `frequencyOffsetAliasingEnabled == true`, a harmonic
driven to negative frequency is still counted active (`computeActiveHarmonicCount()` tests only
`< sampleRate / 2.0`, which a negative number passes) and still audible, giving it a negative angular
frequency — so `sinOld` takes the wrong sign and the rebuilt `secondLastSample` is wrong for that
harmonic on every retune.

**Genuinely latent: gated entirely on a flag that defaults to false.** On the default path such a
harmonic is zeroed instead, and crossing back re-enters through the newly-active branch, which does not
use this algebra. Derived by reading the reduction logic, not by running audio.

- [ ] ❓ **Is this worth fixing now, or is documenting the precondition enough?** The site already
  states the precondition and names the flag. The argument for fixing: anyone turning the flag on
  inherits a bug whose symptom mimics the wandering-amplitude bug `8cbc7dd` is documented as having
  *solved*, which is actively misleading. The argument for waiting: it is unreachable by default and
  the flag has no current consumer. **No recorded preference — grill question.**
- [ ] If fixed: track the sine's sign rather than recovering its magnitude, and add a null-test case
  with the flag enabled. **A null test is the right instrument here** — this is a sample-accurate
  audio-path claim, and `run_null_tests.py` exists precisely for bit-exact regression.

---

## Chapter 2 — Real-time safety

One item, separated from Chapter 1 because it is not a correctness bug — it produces correct audio
today — and separated from the perf chapter because it is a *hard* real-time rule rather than a
smoothness problem. Grouping it with the menu lag would blur a distinction the project should keep:
one is "the audio thread must not allocate", the other is "the UI feels bad".

### 2.1 — `OvertoneEngine::noteOn()` allocates on the audio thread, 1024 times — **MOVED TO PLAN A**

> **Both of its open questions were answered on 2026-08-19.** Pointers resolve in the **constructor**
> (every parameter already exists by then — `createParameterLayout()` builds all 1024 in the registry's
> own member-initialiser — and APVTS parameters are never re-created), stored on the **engine**, not on
> `ActiveNote`. Verification is an **allocation count asserted to be zero**, not a timing figure, since
> the test target builds Debug. See `docs/plans/2026-08-19_plan-a-overtone-audio-path.md` Chapter 1. Text below
> kept for provenance only — **do not implement from it.**

It reads each harmonic's volume and phase via `ParameterConfigs::harmonicVolumeID(h)` /
`harmonicPhaseID(h)` (`:260-261`), and those helpers **build** a `juce::String`. `juce::String` has no
small-string optimisation — `StringHolderUtils::createUninitialisedBytes()` is a plain `new char[]` —
so each concatenation heap-allocates. `noteOn()` is called from `processBlock()`: ~2048 allocations
plus 1024 string-keyed lookups per note-on, on the audio thread.

**This is the same defect `ddd39da` fixed, left half-done.** That commit cached the five *tuning*
parameters as atomic pointers precisely to stop per-read string lookups; the 1024 harmonic reads were
never given the same treatment. So the pattern to follow already exists in this class.

- [ ] Resolve the 1024 volume and 1024 phase pointers once — constructor or `prepareToPlay()` — and
  read through them in `noteOn()`.
  - ❓ **Which of the two, and does it interact with parameter re-creation?** `ddd39da` picked one for
    the tuning five; whether the same choice is right at 2048 pointers, and what happens if the
    registry is ever rebuilt, is not recorded. **Grill question.**
- [ ] **Verify**: null tests bit-identical. This must change *no* audio — it is the same values read
  through a different mechanism, so any diff is a bug in the change.
- [ ] **Verify**: unit suite green.
- [ ] ❓ **Do we want an actual measurement, or is "no allocations on the audio thread" sufficient
  justification on its own?** Found by reading; **no dropout has ever been observed.** The rule is a
  rule, but a plan that claims a perf win should be able to show one. **Grill question.**

**Worth doing before the AHDSR work**, since an envelope makes note-ons more frequent, not less.

---

## Chapter 3 — The menu scroll lag

The one item in this plan the developer reported from using the plugin, rather than one found by
reading code. A 400-preset folder scrolls visibly poorly even after the row-major/vertical-scroll
rework, which fixed the reading order and the sliced bottom row but not the smoothness.

**This chapter exists in the shadow of a wrong conclusion, and the order below is built around not
repeating it.** The cleanup plan measured menu cost and concluded "virtualization is the wrong fix"
because building 500 rows takes ~1.62 ms and painting is clipped by the window. **That measured
*opening* a menu, not *scrolling* one.** A snapshot pays the clipped paint once; scrolling pays it every
frame with 400 live `MenuItemComponent` children in the viewport. The earlier finding stands for open
cost and never covered scroll cost — the two were conflated. So virtualization is back on the table,
**and the same discipline that caught the error applies: measure the scroll path specifically before
building anything.**

**Systems touched:** `MenuListComponent` and its viewport/holder, `MenuItemComponent`'s painting, and
`MenuListScaleTests`. **Contract after this chapter:** a menu of several hundred rows scrolls smoothly,
and the measurement that proves it is committed alongside.

### 3.1 — Measure the scroll path (do this first, build nothing)

- [ ] Extend `MenuListScaleTests` with a **repeated-repaint-while-scrolled** case beside the existing
  one-shot paint. The existing test is the right home: it already builds hundreds of nodes and logs a
  full paint.
- [ ] Record the number in the plan whichever way it comes out — **including if it shows no problem**,
  which would mean the lag is somewhere else entirely and this chapter is misaimed.
- [ ] ❓ **What counts as "smooth"?** No target is recorded — frames per second, milliseconds per scroll
  step, or purely the developer's eye. Without one, "fixed" is unfalsifiable. **Grill question, and it
  should be answered before 3.2.**

### 3.2 — Rule out the cheap causes before building machinery

Each of these may be the whole problem, and all are far smaller than virtualization:

- [ ] `setOpaque(true)` where a fill is genuinely opaque — JUCE repaints everything beneath a
  non-opaque child, so a viewport full of non-opaque rows repaints the holder under all of them.
- [ ] `setBufferedToImage` on rows or on the holder.
- [ ] Check whether **every** row repaints per scroll step rather than only the newly exposed band —
  if so, that alone could account for it.
- [ ] Re-measure after each, so the plan records which one mattered rather than a bundle that worked.

### 3.3 — Virtualize, only if 3.1 and 3.2 say so

- [ ] Recycle a screenful of rows, cutting live component count from 400 to roughly the visible dozen.
- [ ] ❓ **Only if measurement justifies it.** This is the exact machinery the earlier ruling rejected;
  rebuilding it on a second unmeasured assumption would repeat the original mistake in the opposite
  direction. **Do not start here.**

### 3.4 — Scroll-position memory (separate, small, and not a performance item)

Filed as a leftover of the height-cap fix: a reopened menu starts at the top, with no "scroll to the
selected row", which a folder of hundreds makes noticeable.

- [x] ~~❓ Which behaviour is wanted?~~ **ANSWERED 2026-08-19: scroll to the selected row on open, and
  when there is no selection, open normally at the top with no offset.** Chosen over remembering the
  last scroll offset because it is **self-correcting and stores nothing** — it stays right when the
  selection changed by some other route while the menu was closed (next/prev, preset load, host
  automation), where a remembered offset would open on a region unrelated to what is actually selected.
  The no-selection fallback is the developer's own clarification and is the case the original question
  left undefined.

---

## Chapter 4 — The slider and viewport families' contract gap

`BaseInteractiveSliderComponent` must derive `juce::Slider` and `BaseViewportComponent` must derive
`juce::Viewport`, so neither can derive `BaseComponent`. Neither re-declares
`getMarginKey()`/`getPaddingKey()`/`getBorderBounds()`, so **no slider and no viewport can carry a
margin or padding** — the box model covers most of the UI, not the UI.

**And both are a version behind on a second contract.** Each still declares its own `isResizable()`
pure virtual (`BaseInteractiveSliderComponent.h:49`, `BaseViewportComponent.h:42`) rather than the
per-axis `getFixedWidth()`/`getFixedHeight()` pair that replaced it everywhere else on 2026-07-10.
**The Known-issues entry named only the slider; the audit found both.** `BaseComponent.h` already
anticipates the fix — "the two families that cannot derive this class able to re-declare the same
contract locally" — but nothing has re-declared anything.

Design pattern: **duplicated contract by re-declaration**, since C++ inheritance cannot be used here.
That is the crux the grill should examine: the codebase's own rule is that a shared concept is
standardized in one pass across everything it touches (Chapter 4.3's rule 1), and this creates a second
copy of a contract by construction.

- [ ] ❓ **Is re-declaration actually the right answer?** `BaseComponent.h` anticipates it, but "the
  header predicted it" is not the same as it having been decided. Plausible alternatives nobody has
  weighed on paper: a shared non-component mixin holding the contract, a free-function helper both
  families call, or accepting the gap permanently and documenting sliders/viewports as marginless.
  **Grill question, and it decides the whole chapter's shape.**
- [ ] Bring both families onto `getFixedWidth()`/`getFixedHeight()`, retiring `isResizable()`.
  - ❓ **One pass or two?** The standing rule says one concept, one pass, never file-by-file — which
    argues both families and both contracts move together. That is also the largest single diff in
    this plan. **Grill question.**
- [ ] Re-declare the margin/padding contract on both, and add unit cases proving a slider and a
  viewport can carry a margin.
- [ ] **Verify**: screenshots. Any baseline movement here is a **real change** — adding a margin
  capability should not alter anything until a config actually authors one, so a diff means a default
  leaked.

**Convention note:** `docs/conventions.md` → "Component and config architecture" governs this, and its
`EdgeConfig` box-model section is explicitly **not to be re-opened** — this chapter extends the model's
*reach*, it does not redesign it.

---

## Chapter 5 — Derived-value duplication and unstated intent

Three small items that share a shape: a number exists in two places, or exists without its reason. None
is a bug today; each is a silent trap when the value changes.

### 5.1 — `PanelComponent` should expose its outline width

- [ ] Give `PanelComponent` an accessor for the outline width it already reads from
  `config.getOutlineWidth()`.

### 5.2 — `HarmonicEditor`'s `.reduced(1)` should derive from it

`HarmonicEditor.cpp:339` insets the viewport by a literal `1` that duplicates `PanelComponent`'s outline
width. **The box model does not fix this and was wrongly framed as if it would** — under the criterion
settled 2026-08-07 this is a **stroke-derived** inset, not authored spacing, so the number must *track*
the outline rather than be authored beside it. That distinction is the reusable part.

- [ ] Derive the inset from 5.1's accessor.
- [ ] **Verify**: screenshots at 0.00% — same value, different source.

### 5.3 — `HeaderComponent::rightReservedWidth()`'s `+2` per element

`resized()` positions the close/minimize buttons flush (`x -= sz`), while `rightReservedWidth()` sums
`sz + 2` each. The extra is clearance so the title text and header bars stop short of the button strip
— intentional, but **stated nowhere**, and the two functions must be read together to see they disagree
on purpose. The header's doc block explains the function's purpose and not this.

- [ ] Comment the `+2` at the site, per the rewrite test: this is *why this implementation*, so it is a
  `//` in the body, not header contract.
- [ ] ❓ **Is 2px still the wanted clearance?** Unknown — it predates the current palette work, and
  `HeaderConfig`'s values are reserved for the developer. **Do not change the number without a ruling.**

---

## Chapter 6 — Tooling, scripts and one naming trap

Small, independent, and each one currently invisible until it bites.

### 6.1 — `scripts/new_file.py` stamps the wrong author

It derives the name from `git config user.name` → `projektor-music`, where all pre-existing files say
`Projektor`. `MenuNode.h` carries the script's version deliberately — hand-editing it would diverge
from the project's own generator and leave the next generated file mismatched again.

- [ ] Fix the script to emit `Projektor`.
- [ ] Then decide whether the one odd file is worth touching. Cosmetic, but it lives in a file-header
  banner `check_comments.py` explicitly does not check, so nothing will ever surface it again.

### 6.2 — `docs/clang tidy check/` is the last spaced folder, and a latent link bug

The folder-naming rule was reversed to hyphens because a raw space breaks a project-root-relative
markdown link. This folder was not renamed with the doc root for one concrete reason: its path is
**hardcoded in `scripts/check_warnings.py`** (line 56 `DOCS_DIR`, and the line-452 status print), so
renaming it is a code change and did not belong in a documentation pass. It is harmless today **only
because the folder is empty and nothing links into it** — the first generated report that needs linking
breaks the same way the doc tree's links did.

- [ ] Rename the folder and update both `check_warnings.py` references in the same commit.

### 6.3 — The oscillator panel header still reads `"OvertoneGenerator"`

`ConfigFactory.cpp:322`. Left untouched by 5.1's folder move **on purpose** — it is user-facing display
text, not a path, so renaming it is a UI decision rather than a mechanical consequence. Now slightly
odd: the folder is `Generate/Overtone/` and the section vocabulary is "Overtone".

- [ ] ❓ **What should it say?** `Overtone`, the lane name, the oscillator type — the closed plan
  explicitly left this for whenever interface work was scoped, and never named a preference.
  **Developer's call; grill question.**

### 6.4 — Two scripts that do not exist

Both are new scripts, and **new scripts are only created when the developer asks** — so both are
questions, not checkboxes.

- [ ] ❓ **`scripts/run_unit_tests.py`.** The unit suite is the one testing system with no wrapper, and
  that is not cosmetic: a red `CordicTests` went unnoticed **for weeks** precisely because `unittest`
  is invoked by hand and effectively never. That is a concrete argument beyond symmetry with the other
  three runners. **Ask.**
- [ ] ❓ **`scripts/check_doc_links.py`.** `_process.md` already specifies exactly what a valid check
  asserts (case-exact resolution, no raw spaces, no `.`/`/` prefixes), but nothing implements it, so it
  gets rewritten ad hoc each time — and `CLAUDE.md` requires a link check after **any** `src/` move.
  - **⚠ It needs a filter or it cries wolf**: a bare "every `](target)` resolves" sweep reports five
    hits, four of them false positives in `_process.md` (three are deliberate ❌-marked examples of
    *wrong* link forms, one is the prose token `](target)`). Signal is 20% without the skip.

---

## Chapter 7 — Test-integrity items

Two tests that pass while proving less than they claim. Grouped separately because a weak test is a
different failure mode from a bug: nothing is wrong until the day something is, and then the test does
not catch it.

### 7.1 — `ScreenshotTestRunner::approve()` matches on `keyName` alone

Two entries sharing a name are indistinguishable to it: approving one silently approves whichever it
finds first and leaves the other NEW. Baseline *files* are safe — they live under per-component-type
folders — so the collision is invisible until an approval does nothing.

**The naming instinct causes it**: an entry's keyName usually mirrors the `ConfigKeys` enumerator it is
built from, and **two component types sharing one config key is normal** — exactly what the co-location
rule encourages. So this will recur.

- [ ] Match on component type + keyName, or reject an ambiguous name outright rather than picking one.
  - ❓ **Which?** Rejecting is louder and catches the mistake at authoring time; matching is quieter and
    just works. **Grill question.**
- [ ] Add a unit case for the collision.

### 7.2 — `ConfigFactoryTests`' round-trips drop trailing optional fields

Each family's test rebuilds a config from `original.getX()` getters, flips `fixedWidth`, stores and
restores. **Every one stops at `getFixedHeight()`**, so any field added after it — today `marginKey` on
three configs and `paddingKey` on `TuningConfig` — is reconstructed as `std::nullopt`. Harmless in
practice, but the test **claims** to prove the factory round-trips a config and no longer does: a real
serialization bug in a margin key would pass.

- [ ] Fix by carrying every getter through, **or** by giving the configs equality operators so the
  round-trip asserts on the whole object instead of one field.
  - ❓ **Equality operators are the better answer and the bigger change** — they make the test immune to
    the next field added, which is the actual failure mode here, but they touch all fifteen config
    classes. **Grill question.**

### 7.3 — Repeated open/close of the same "thing" is untested

From the 2026-07-23 Graphics history grill (Q13). Repeatedly opening and closing the same UI thing —
"thing" ranging from a component *type* down to "the 3rd `OvertoneGenerator` in a row with no other
generators in between" — has no coverage. The developer's stated worry is that some earlier-implemented
functionality "is not up to par". **A concrete precedent exists:** `PanelComponent`'s
`updateChildVisibility` one-way-hide bug (fixed 2026-07-10) was exactly a repeated-state-transition
defect.

- [ ] ❓ **Scope is genuinely unclear and this could be anything from one test to its own plan.** The
  granularity described spans component types down to nth-instance-in-a-row. **Grill question — this is
  the item most likely to be mis-sized if it is not pinned down.**

---

## Chapter 8 — Documentation and decisions owed by the developer

Nothing here is implementable by a session alone. Collected so they are visible rather than lost, and
so the grill can decide which are actually wanted.

- [ ] **Broken link in `PanelComponent.md:27`** — points at
  `docs/human-documentation/src/Tests/UnitTests/PanelComponentTests.md`, **which does not exist and
  never will** (`Tests/_module.md`'s scope note says `UnitTests/` files deliberately get no per-file
  docs). Introduced at `8c6ea86`. Point it at `Tests/_module.md` or at the `.cpp` directly. *The one
  item here a session can just do.*
- [ ] ❓ **`PluginEntry` — was the split necessary, or merely tidy?** The doc and the code are both
  correct now (translation-unit granularity in static-library linking); what is unverified is the
  *motive*. `8296f45`'s message frames it as enabling core reuse, not as fixing a break. **A one-line
  answer from the developer lets the doc state the motive rather than the mechanism.**
- [ ] ❓ **`Graphics/Components/_module.md`'s History chapter needs a sanity-read.** It was the only doc
  in the tree missing the section; it was assembled **entirely from facts already recorded elsewhere**,
  with no new "why" invented — but it is the one section built by relocation rather than sourced from
  the developer.
- [ ] ❓ **`docs/glossary.md`'s ~30 terms are not linkable.** They are `**Term** — definition` (bold, not
  headings), so there is no `#anchor` to target and a doc can only link the file as a whole. **The fix
  is promoting each to `### Term`**, after which `docs/glossary.md#co-located` works — but that
  restructures a file the developer owns and reads constantly, so it was not done unilaterally.
- [ ] ❓ **Preset serialization drifted from the 2025 human-readable-domain-value contract.** The 2025
  design stored human-readable domain values so a parameter-range change would not break presets;
  `PresetSerializer` stores the **raw normalized APVTS** instead — a deliberate pragmatic simplification
  made during null-testing work. **Consequence: presets today would break on a parameter range change**,
  the exact failure the original reasoning existed to prevent. Left open deliberately: whether to switch
  back is "something the demo should answer", and cross-plugin preset compatibility between separable
  plugins (§17) may push toward a portable representation anyway. **Core / plugin-vision §12 territory —
  almost certainly not this plan's item, but it should not sit only in a closed plan's backlog.**
- [ ] ❓ **The `plugin-vision.md` reasoning-grill remainder cannot be read off the doc any more.** It was
  tracked by ✅/◑/⬜ markers in the Index; **the Index has been reformatted and the markers are gone.**
  From headings alone, §4, §10, §18 and §19 are now LOCKED and §2 is written — all four listed as
  outstanding — leaving §20, §22 and §23 as the plausible remainder. **Confirm rather than infer.**
- [ ] ❓ **Secondary doc-maintenance pass** over `conventions.md`/`glossary.md`/`lessons.md` for what the
  grill established (the generalized state-preservation padlock from §5, "format follows the consumer"
  from §12, the three-tier modular preset hierarchy from §11, "adopt the industry-standard common
  language" and "user testing is the ultimate arbiter" from §1).
- [ ] ❓ **Reflect the evolved working cycle in `CLAUDE.md`.** The capture already exists in the closed
  plan's Known issues: plans implemented by the agent after discussion + grilling; grilling top-level
  design downward; a future roadmap with dates and estimates; and the eight-step cycle from "find a plan
  based on the roadmap" through "update documentation". **The content is written — what is missing is
  the decision to fold it into `CLAUDE.md`.**
- [ ] **Forward note, no action:** voicing may later move to `Core/` as a separated system rather than
  each oscillator handling voices itself. Recorded so today's per-engine ownership is not presented as
  settled. Touches §7.

---

## Questions for the grill

Ordered by how much they change the plan, not by chapter. The first three can restructure it; the rest
size or shape individual chapters.

**Six of the eleven were answered in the 2026-08-19 grill and are struck below. The five that remain
are Plan B and Plan C questions, and they are what the next grilling session covers.**

1. ~~**Is a burndown the right frame at all?**~~ **ANSWERED:** no. Provenance is not a design
   principle. Split by subsystem into Plans A/B/C, all completed **before** the next feature
   implementation, as an extension of the closed cleanup plan. Nothing is dropped and nothing is
   folded into feature work.
2. ~~**Does Chapter 1.3 (note-off) belong here or with the AHDSR work?**~~ **ANSWERED — moot.** Since
   the whole burndown finishes before the next feature, 1.3 lands *before* the AHDSR rather than
   alongside it. It is Plan A, Chapter 2.
3. ~~**Chapter 4's shape**~~ **ANSWERED: none of the listed options — extract a shared interface.**
   The chapter's premise did not survive the code. Its `isResizable()` pure virtual is **dead API**
   (implemented by three concrete classes, called by nothing), and the box model's only consumer,
   `layoutRow()`, takes `BaseComponent*` — so re-declaring `getMarginKey()` on the orphan families
   would have added margin support that the margin-consuming mechanism still could not reach. Ruled:
   pull `getFixedWidth`/`getFixedHeight`/`getMarginKey`/`getPaddingKey` into an **abstract
   non-Component interface** implemented by `BaseComponent` and both orphan families, and retarget
   `layoutRow()` to it. **Design detail that falls out:** the interface needs
   `virtual juce::Component& asComponent() = 0;` (`return *this;` in each base), because `layoutRow()`
   calls `setBounds()` — a `juce::Component` method a non-Component interface cannot reach. Virtual
   inheritance is not an option; that is the exact thing `juce::Slider`/`juce::Viewport` prevent, and
   the reason this gap exists. This also answers the chapter's "one pass or two?" sub-question: **one**,
   since the interface carries both contracts. The dead `isResizable()` virtuals and their three
   overrides are deleted.
4. ~~**What is the smoothness target for the menu scroll?**~~ **ANSWERED: cost per scroll step is
   O(visible rows), not O(total rows).** Asserted as a **count** of row paints per scroll step, bounded
   by what is on screen plus a small constant — build-independent, unlike a millisecond budget, which
   the Debug-only test target makes unfalsifiable. Milliseconds may be **logged** for orientation, never
   used as the pass condition, exactly as `MenuListScaleTests` already does. **Final acceptance is the
   developer's eye on a 400-preset folder** — 3.x closes when the count holds *and* it feels right.
5. ~~**Reproduce-first or fix-on-reading?**~~ **ANSWERED:** neither, as a blanket. The axis is
   **fix-determinacy**, not how the defect was found — now a general rule in `docs/conventions.md`.
6. ~~**Note-off semantics if 1.3 is real**~~ **ANSWERED:** it is real, and the semantics are
   **FIFO / oldest-slot-first**. Rejected alternatives and their reasons are recorded in Plan A.
7. ~~**Is 1.4 worth fixing while its flag defaults to false?**~~ **ANSWERED:** yes — the fix needs no
   new state, and the flag is headed for the configurable-constants system as a sound-design control,
   which makes the fix a prerequisite rather than optional.
8. ~~**`run_unit_tests.py` and `check_doc_links.py` — wanted?**~~ **ANSWERED: both, build them.**
   `run_unit_tests.py` is small because `build_debug_tests.py` already builds; the concrete
   justification is the red `CordicTests` that went unnoticed for weeks. `check_doc_links.py` must
   ship with the skip mechanism this chapter already identified, or its signal is 20% — the deliberate
   ❌-marked wrong-link examples and the prose token in `_process.md` are false positives by design.
9. ~~**`approve()`: reject ambiguous names, or disambiguate them?**~~ **ANSWERED: both, plus prevent
   the collision at source.** Bare names keep working when unique; the qualified
   `ComponentType::keyName` form — which the runner *already prints* — is always accepted; a bare name
   matching more than one entry errors and lists the candidates. On top of that, **entry registration
   validates that no two entries share a `keyName`**, so a collision is caught and renamed immediately
   rather than lived with. That check is a **real validation pass that fails the run with both entries
   named, not a `jassert`** (which compiles out of Release and reads as a developer trap).
   **Consequence accepted:** screenshot `keyName`s become their own namespace, explicitly allowed to
   diverge from the `ConfigKeys` enumerator they were built from — on a collision you rename the
   screenshot entry, not the config key. **Scope extension found during the grill:** `--key` filtering
   (`ScreenshotTestRunner.cpp:541`) does the identical bare-name match and has the same defect; the
   burndown entry named only `approve()` (`:552`). Fix both, and make the `reproduce:` hint emit the
   qualified form.
10. ~~**`ConfigFactoryTests`: carry every getter through, or equality operators?**~~ **ANSWERED:
    defaulted `operator==` on every config.** The project is C++20 (`CMAKE_CXX_STANDARD 20`), so this
    is `bool operator==(const X&) const = default;` — one line per config, not a hand-written
    comparison, which collapses the "bigger change" objection. It is immune to the next field added,
    which is the actual failure mode: the test broke because `marginKey` was added after the last
    getter it knew about. A member type lacking `==` becomes a compile error rather than a silent gap.
11. ~~**How big is 7.3?**~~ **ANSWERED: one idempotence test plus a leak check.** Assert that N
    show/hide or open/close cycles leave a component exactly as one cycle does, *and* that repeated
    cycles do not grow child counts, listener counts, or allocations. **This reuses Plan A's
    allocation-counting harness, so 7.3 depends on Plan A having landed** — fine under the A → B → C
    order, but it must be sequenced late within Plan B. **Bounded by a fact:** the "nth instance in a
    row" granularity from the original worry is **not testable today** — there is one generator lane
    and the "+" slot is still demo scope — so that half is recorded as future work rather than sized
    into this plan.

---

## Known issues / follow-ups (for whatever plan comes next)

*(Empty — this plan has not started. Anything found while implementing goes here.)*
