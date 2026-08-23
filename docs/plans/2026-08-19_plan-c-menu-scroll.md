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

> # ⏭ NEXT UP — unblocked 2026-08-23, but not started.
>
> **Four plans came out of the same grill and all four are dated 2026-08-19, so "most recently
> touched" cannot identify the active one.** The order is **A → B1 → B2 → C**. This plan is **last**,
> and **A, B1 and B2 are now all finished**, so the precondition that held it back is met. It is still
> **not active**: starting it is the developer's call, and no session should begin it unasked.
>
> ---
>
> **Fully grilled 2026-08-19 — no open questions.**
>
> **Next action once this plan is active:** Chapter 1 — the measurement. **Build nothing until it has
> a number.**
>
> **Chapters 2 and 3 are gated on Chapter 1's result** and may not be implemented at all. Record the
> measurement in this file whichever way it comes out, **including if it shows no problem** — that
> would mean the lag is somewhere else entirely and this plan is misaimed, which is a finding worth
> having.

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

- [ ] Extend `MenuListScaleTests` with a **repeated-repaint-while-scrolled** case, beside the existing
  one-shot paint. That file is the right home: it already builds hundreds of nodes and logs a full
  paint, and it already follows the log-times/assert-counts split this plan needs.
- [ ] **Count row paints per scroll step**, at two very different row counts (e.g. 50 and 400). The
  diagnostic is the *relationship*: if the count tracks total rows rather than visible rows, the
  problem is confirmed and Chapter 2 is aimed correctly.
- [ ] Log per-step milliseconds alongside, marked with the Debug caveat, for orientation only.
- [ ] **Record the number in this file whichever way it comes out.**
  - If per-step cost is already O(visible rows), **this plan is misaimed** — the lag is elsewhere
    (layout, the viewport's own scrolling, repaint coalescing, something outside the menu entirely).
    Stop, record that, and re-scope rather than proceeding to Chapter 2.
- [ ] Commit the test and the recorded finding together.

---

## Chapter 2 — Rule out the cheap causes before building machinery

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

- [ ] On open, scroll so the selected row is visible.
- [ ] With no selection, open at offset 0 — no stored state, no special case beyond the null check.
- [ ] Add unit cases: selected row visible on open; no selection opens at top; a selection changed while
  closed still opens at the new selection.
- [ ] **Verify**: screenshots — the idle baselines capture a closed or freshly-opened menu, so confirm
  whether any baseline shows an opened menu with a selection. If one does, it may move deliberately;
  inspect before approving.
- [ ] Commit.

---

## Known issues / follow-ups (for whatever plan comes next)

*(Empty — this plan has not started. Anything found while implementing goes here.)*
