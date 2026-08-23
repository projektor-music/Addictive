# Plan C — The Menu Scroll Lag

## Context

**Plan C of four**, from the known-issues burndown (`docs/plans/2026-08-09_known-issues-burndown.md`),
split and grilled 2026-08-19. Order: **A → B1 → B2 → C**, all before the next feature implementation.

**This plan is self-contained.** The burndown is cited for provenance only and is being archived to
`docs_old/`, where the standing rule applies: never read from or act on it without asking first. Every
reason it recorded for this chapter is carried below — including the wrong conclusion described next,
which is the most important thing it held.

**This is the only item in the whole burndown reported from *using* the plugin** rather than found by
reading code. A 400-preset folder scrolls visibly poorly even after the row-major/vertical-scroll
rework, which fixed the reading order and the sliced bottom row but not the smoothness.

It is last in the order for one reason: **its size is genuinely unknown until it is measured**, and an
unbounded item placed last cannot delay the bounded ones.

### This plan exists in the shadow of a wrong conclusion

The closed cleanup plan measured menu cost and concluded *"virtualization is the wrong fix"* because
building 500 rows takes ~1.62 ms and painting is clipped by the window. **That measured *opening* a
menu, not *scrolling* one.** A snapshot pays the clipped paint once; scrolling pays it every frame with
400 live `MenuItemComponent` children in the viewport. The earlier finding stands for open cost and
never covered scroll cost — the two were conflated.

So virtualization is back on the table, **and the same discipline that caught the error applies in the
other direction**: measure the scroll path specifically before building anything. Rebuilding the
machinery that ruling rejected, on a second unmeasured assumption, would repeat the original mistake
with the sign flipped.

**The chapters below are therefore deliberately conditional.** 3.3 may never be implemented. That is
the plan working, not the plan being incomplete.

### The target — settled, and it is a count

**Ruled 2026-08-19: "smooth" means cost per scroll step is O(visible rows), not O(total rows).** The
assertion is a **count** — rows painted per scroll step, bounded by what is on screen plus a small
constant, independent of how many rows the list holds.

**Why not milliseconds:** `Addictive_Tests` builds Debug (`tests/bin/Debug/`), so any duration it
reports is unoptimised and cannot be compared to a real frame budget — a 16.7 ms target would be met or
missed falsely. Times may be **logged** for orientation, never used as the pass condition, exactly as
`MenuListScaleTests` already does today (it logs `buildMs`/`paintMs` and asserts on counts). This is
the general rule recorded in `docs/conventions.md` → Testing.

**Final acceptance is the developer's eye on a 400-preset folder.** The chapter closes when the count
holds *and* it feels right — matching `plugin-vision.md` §1's own "user testing is the ultimate
arbiter".

---

## Status

> # ✅ FINISHED 2026-08-23 — one chapter measured, two closed unstarted, one built.
>
> **Chapter 1 (measure)** — done, and it refuted the plan's own premise: cost per scroll step was
> already O(rows on screen), not O(total rows). Numbers in "Chapter 1 — the result".
>
> **Chapters 2 and 3 (cheap fixes, virtualization)** — **closed unstarted**, because they were gated
> on Chapter 1 confirming the problem and it did the opposite. Do not implement them as written; one
> of Chapter 2's bullets is now known to point the wrong way.
>
> **Chapter 4 (scroll to the selected row)** — **built**. An opening list centres itself on the
> selected row, including a submenu opening onto a selection inside it, and opens at the top when it
> holds no such row. Eight unit cases in `MenuListScrollTests`, screenshots unchanged.
>
> ---
>
> **The reported scroll lag is deliberately left open, by the developer's call 2026-08-23** — noted
> for now, returned to later. It is not forgotten and it is not fixed: "Where the lag might actually
> be" below is the standing input, and the strongest lead is a *constant-factor* one (124 rows each
> resolving a font and laying out text, every frame), not the scaling problem this plan assumed.
>
> **Nothing further should be started from this file.** Its "Known issues" section is the input to
> whatever plan comes next.

---

## Files to be touched

- `src/Tests/UnitTests/MenuListScaleTests.cpp` — the scroll-path measurement (Ch1)
- `src/Graphics/Components/Interactive/MenuListComponent.cpp` / `.h` — cheap fixes (Ch2),
  virtualization (Ch3, conditional), scroll-position behaviour (Ch4)
- `src/Graphics/Components/Interactive/MenuItemComponent.cpp` — opacity/buffering, if Ch1 points there
- `docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md`
- `docs/lessons.md` — the measurement result, whatever it is

---

## Chapter 1 — Measure the scroll path, build nothing

**Systems touched:** `MenuListComponent`'s viewport/holder and `MenuItemComponent`'s painting.
**Contract after this chapter:** a committed measurement showing how per-scroll-step cost scales with
row count — and therefore whether Chapters 2 and 3 are aimed at anything real.

- [x] Extend `MenuListScaleTests` with a **repeated-repaint-while-scrolled** case, beside the existing
  one-shot paint. That file is the right home: it already builds hundreds of nodes and logs a full
  paint, and it already follows the log-times/assert-counts split this plan needs.
- [x] **Count row paints per scroll step**, at two very different row counts (e.g. 50 and 400). The
  diagnostic is the *relationship*: if the count tracks total rows rather than visible rows, the
  problem is confirmed and Chapter 2 is aimed correctly.
- [x] Log per-step milliseconds alongside, marked with the Debug caveat, for orientation only.
- [x] **Record the number in this file whichever way it comes out.**
  - If per-step cost is already O(visible rows), **this plan is misaimed** — the lag is elsewhere
    (layout, the viewport's own scrolling, repaint coalescing, something outside the menu entirely).
    Stop, record that, and re-scope rather than proceeding to Chapter 2.
  - **This is what happened.** See below.
- [x] Commit the test and the recorded finding together.

### How it was measured

Two decisions were made here that the plan did not specify, both recorded because they shape what the
numbers mean.

**The paint counter is a `juce::CachedComponentImage` installed on each row, not a counter inside
`MenuItemComponent::paint()`.** JUCE calls a component's installed `CachedComponentImage::paint()`
*instead of* its `paintEntireComponent()`, so a probe that counts and then makes that exact call is
transparent — same pixels, same work. **Why this over the obvious counter:** it puts no test-only
state in production code, and it counts item rows and folder rows through one mechanism instead of
needing the same field added to both. **Rejected:** a static counter in `MenuItemComponent::paint()`
(test scaffolding in a production hot path), and scavenging the viewport out of the list's children
with a `dynamic_cast` (bakes an internal-structure assumption into a test, and breaks silently).

**`MenuListComponent` gained `setScrollOffset()` / `getScrollOffset()`** so the test can drive a
scroll rather than wait for a mouse. Two one-line forwards to the viewport. **Why a narrow accessor
rather than exposing `viewport`:** the wider accessor publishes an implementation detail the class doc
deliberately keeps private, and this pair is what Chapter 4's scroll-to-selection and future keyboard
navigation actually need. It follows the precedent `rowAt()` already set in the same class. **Chosen
by the developer 2026-08-23** over exposing the viewport, and over touching no production code at all
(moving the row holder directly, which would have bypassed the viewport's own scroll work — and if
the lag lived *there*, the measurement would have missed it).

### Chapter 1 — the result

Eight scroll steps of half a row each — the awkward size, since every step clips a partial row at both
edges and none can come out cheap by landing on a boundary. Worst step of the eight is reported.

| Window | Rows in list | Columns | Rows on screen | **Row paints per step** | Per-step (Debug) |
|---|---|---|---|---|---|
| Narrow (220x300) | 50 | 1 | 13 | **13** | 55 ms |
| Narrow (220x300) | 400 | 1 | 13 | **13** | 50 ms |
| Editor (1300x700) | 400 | 4 | 124 | **124** | 182 ms |
| Editor (1300x700) | 1200 | 4 | 124 | **124** | 181 ms |

**Eight times the rows, and three times again, at identical cost per step. The count tracks what is on
screen and is flat in total row count — the target as written is already met, and was met before this
plan was opened.**

**So Chapter 3 is not aimed at a paint cost.** Virtualization would cut *live component count* — 1200
`MenuItemComponent`s down to a screenful — which is a real memory and construction saving, and is
exactly what the earlier ruling already weighed and rejected on the open-cost measurement. It would
not remove a single paint per scroll step, because those paints are already only of visible rows.

**Do not read the milliseconds as a frame cost.** They carry the Debug caveat *and* a second one the
plan did not anticipate: `createComponentSnapshot()` allocates a fresh image and renders through
JUCE's software renderer every step, which is not the path a real scroll takes. They are logged
because the plan asked for orientation, and they are unusable for anything else. Note in passing that
they are not even linear in row count (13 rows → 55 ms, 124 rows → 182 ms), which is the fixed
per-frame cost of that harness showing through, not a property of the menu.

### Where the lag might actually be

The count target is met and the developer's reported symptom is still real. **These are not in
conflict — the target turned out to bound the wrong quantity**, which is itself the finding. What the
measurement leaves standing, none of it verified:

- **"O(visible rows)" is 124 rows at the real editor size.** Four columns of thirty-one. Every one of
  those rows, every frame, resolves a font (`FontManager::getInstance().get(...).withHeight(...)`) and
  lays out and draws text. Bounded by the screen, yes — but a large bound, and the per-row work is not
  cheap. This is the first thing to look at, and it is a *constant-factor* question, which is a
  different shape of problem from the one this plan was written for.
- **`Component::paintComponentAndChildren` iterates every child on every paint**, testing each against
  the clip bounds — so there is a genuine O(total rows) term per frame, just a very cheap one. Whether
  1200 rectangle-intersection tests per frame matter is unmeasured.
- **`setOpaque(true)` on rows — Chapter 2's leading candidate — would likely make things worse, not
  better.** Read from JUCE source (`juce_Component.cpp`, the child loop in
  `paintComponentAndChildren`), **not measured**: for each child it paints, JUCE scans *all later
  siblings* and calls `excludeClipRegion()` for every one flagged opaque. Rows are non-opaque today,
  so that scan is a cheap flag test. Make them opaque and it becomes a real `RectangleList` operation
  per sibling pair — O(n²) in rows, per frame. Flagged rather than acted on, and flagged precisely
  because it is the opposite of what Chapter 2 assumed.
- **The viewport's own scroll work, repaint coalescing, and the real renderer** are all untouched by
  this measurement, which drives scrolling directly and renders through a software snapshot.
- **The lag may not be in the menu at all.** Chapter 1 named this outcome; nothing here rules it out.

---

## Chapter 2 — Rule out the cheap causes before building machinery

> **⛔ CLOSED UNSTARTED, 2026-08-23. Chapter 1 did not confirm the problem — it refuted it.** Kept in
> full because the reasoning below is still the right shape for whatever the re-scope aims at, and
> because one of its bullets is now known to point the wrong way (see "Where the lag might actually
> be"). **Do not implement it as written.**

**Gated on Chapter 1 confirming the problem.** Each of these may be the whole thing, and all are far
smaller than virtualization.

**Re-measure after each one individually**, so this plan records *which* change mattered rather than a
bundle that happened to work. Bundling is how the original wrong conclusion became hard to unpick.

- [ ] **`setOpaque(true)`** wherever a fill is genuinely opaque. JUCE repaints everything beneath a
  non-opaque child, so a viewport full of non-opaque rows repaints the holder under all of them — this
  alone can account for the whole symptom.
- [ ] **`setBufferedToImage`** on rows, or on the holder. Measure both; they are different trades.
- [ ] **Check whether every row repaints per scroll step** rather than only the newly exposed band. If
  so, that is the finding, and it may be fixable without virtualizing anything.
- [ ] Re-measure after each. Record each result.
- [ ] **Verify**: screenshots bit-identical — none of these should change a single pixel; they change
  *when* pixels are drawn, not which. A diff here means one of them altered rendering, which is a bug.
- [ ] Commit each change separately, with its measurement in the message.

---

## Chapter 3 — Virtualize, only if 1 and 2 say so

> **⛔ CLOSED UNSTARTED, 2026-08-23.** The measurements do not justify it: per-step paint cost is
> already O(visible rows), so virtualization would remove live component count and not one paint.
> **Do not start it.**

**Gated on Chapters 1 and 2.** This is the exact machinery the earlier ruling rejected. **Do not start
here**, and do not start at all unless the measurements justify it.

- [ ] Recycle a screenful of rows, cutting live component count from ~400 to roughly the visible dozen.
- [ ] **Verify against the target**: rows painted per scroll step bounded by visible rows plus a small
  constant, *independent of total row count* — the same assertion Chapter 1 established, now expected to
  pass at both row counts.
- [ ] **Verify**: screenshots bit-identical. Virtualization must not change what a menu looks like at
  rest.
- [ ] **Verify**: the existing `MenuListScaleTests` cases still pass — column wrapping, grid fill,
  narrow-window override, floating cap. Virtualization touches the same geometry these pin.
- [ ] **Acceptance**: scroll a real 400-preset folder and confirm it feels right. The count is the
  gate; your eye is the acceptance.
- [ ] Commit.

---

## Chapter 4 — Scroll-position behaviour

> **✅ STILL VALID after Chapter 1's result.** It was never a performance item, so nothing measured on
> 2026-08-23 bears on it. It is the only chapter of this plan left to implement.

Filed as a leftover of the height-cap fix, and **not a performance item** — it is here because it is the
other thing wrong with a large menu.

A reopened menu starts at the top, with no "scroll to the selected row", which a folder of hundreds
makes noticeable.

**Ruled 2026-08-19: scroll to the selected row on open; when there is no selection, open normally at
the top with no offset.**

**Why, and what was rejected:** the alternative was remembering the last scroll offset. Scroll-to-
selection was chosen because it is **self-correcting and stores nothing** — it stays right when the
selection changed by some other route while the menu was closed (next/prev, preset load, host
automation), where a remembered offset would open on a region unrelated to what is actually selected.
The no-selection fallback is the developer's own clarification of the case the original question left
undefined.

- [x] On open, scroll so the selected row is visible.
- [x] With no selection, open at offset 0 — no stored state, no special case beyond the null check.
- [x] Add unit cases: selected row visible on open; no selection opens at top; a selection changed while
  closed still opens at the new selection.
- [x] **Verify**: screenshots — the idle baselines capture a closed or freshly-opened menu, so confirm
  whether any baseline shows an opened menu with a selection. If one does, it may move deliberately;
  inspect before approving.
  - No baseline shows an opened menu, and none moved. Nothing scrolls at rest: the centring runs on
    open, and an idle render never opens anything.
- [x] Commit.

### What the chapter turned out to mean

**The rule as ruled did not reach the case it was filed for, and that only became visible on
implementation.** "Scroll to the selected row on open" reads as a property of the list that opens —
but the preset browser's menu is *nested*: its 400-preset folder is a submenu, and the root list has
six rows and never scrolls. A selected preset is not a row in the root list at all, so implementing
the ruling literally would have had **no visible effect anywhere in the plugin today**.

**Developer's clarification, 2026-08-23:** the goal is *"prevent the user from opening the folder that
has the selected preset in it and the preset itself not showing up in the options laid in front of
it."* So the behaviour belongs to **any list that opens and contains the selection**, submenus
included — not to the root list alone.

That is what shaped the design:

- **The list is told the selection by id, not by row index.** An index is wrong the moment the tree is
  rebuilt in a different order, and it means nothing in a submenu, whose rows are a different vector
  entirely. One id is correct in whichever list holds that leaf, and harmlessly matches nothing in all
  the others — which is the ordinary case, not an error.
- **The id travels down the chain.** `openSubmenu()` copies it into each new submenu, so a folder
  three levels deep still knows which of its rows is selected without consulting an owner.
- **The dropdown keeps owning the selection.** It pushes the id to the list at open time. Giving the
  list a selection of its own would have created two things that can disagree with nothing to detect
  it — the same reason the dropdown's mirrored `opened` flag was deleted in 2026-08-08.
- **Nothing scrolls when the id is set, only when a list opens.** So a keep-open leaf selected with the
  menu still on screen cannot yank the list out from under the cursor.

**Placement: centred (developer's call, 2026-08-23).** Rows either side of the selection stay visible,
which reads as a position in the list rather than as its edge. The viewport clamps at both ends, so a
selection near the start or end lands off-centre rather than leaving a gap above the first row.
**Rejected:** top-aligned (shows nothing before the selection) and minimal-scroll-from-the-top (puts
the selected row hard against the bottom edge, which in a long folder is the common case rather than a
corner one).

---

## Known issues / follow-ups (for whatever plan comes next)

- **The reported scroll lag is unexplained and still open.** Chapter 1 ruled out the cause this plan
  was built around; it did not find the real one. "Where the lag might actually be" above is the input
  to whatever picks this up — the constant-factor question (124 rows each resolving a font and laying
  out text, every frame) is the strongest lead, and it is a different shape of problem from the
  O(total rows) one this plan assumed.
- **`MenuListComponent` now has `setScrollOffset()` / `getScrollOffset()` with exactly one caller, the
  test.** Chapter 4 is expected to become the second. If Chapter 4 is dropped rather than implemented,
  this pair should be re-examined rather than left as public API serving only a test.
- **The `RowPaintCounter` probe and `setBufferedToImage` cannot coexist.** Both work by installing a
  `CachedComponentImage`, so installing one replaces the other. Anything that later measures buffering
  on these rows needs a different instrument, or must measure the two in separate runs.
- **A ruling written against one list can silently miss a nested one.** Chapter 4's rule was ruled on
  2026-08-19 and only turned out to name the wrong list when it was implemented on 2026-08-23. Worth
  carrying into future grills: when a menu behaviour is decided, ask which list in the *chain* it
  applies to, because "the list" is ambiguous the moment folders exist.
- **`PanelComponent::OscillatorPanel`'s screenshot sits at 0.07% differing** — stable across repeated
  runs, inside the pass tolerance, and unrelated to anything in this plan (nothing here changes an idle
  render). Noted because a baseline that is *almost* matching is the state a real regression would hide
  in. Not investigated.
- **`MenuListScaleTests` shadows `rowHeight`** (MSVC C4456, a `const int` inside one `beginTest` block
  hiding the one at the top of `runTest`). Predates this plan; left alone rather than folded into a
  commit that does not describe it.
