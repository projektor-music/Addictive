# Plan B1 — The Layout-Participant Interface

## Context

This is **Plan B1 of four** derived from the known-issues burndown
(`docs/plans/2026-08-09_known-issues-burndown.md`) in the grilling session of 2026-08-19. The burndown's
27 items were split by subsystem into Plan A (audio path), **B1 (this plan)**, B2 (tooling, tests,
docs) and C (menu scroll). B1 was carved out of B during the same session, once the grill turned this
chapter from a small re-declaration into an architectural change — it is the only architectural work in
the burndown, and it is the only part of it verified by screenshots.

**Order: A → B1 → B2 → C**, all completing before the next feature implementation.

**This plan is self-contained.** The burndown is cited for provenance only and is being archived to
`docs_old/`, where the standing rule applies: never read from or act on it without asking first. Every
reason it recorded for this chapter is carried below, including the parts the grill overturned.

### What the burndown got wrong, and what replaced it

The burndown described this as "re-declare the box-model contract on both base families." The grill
checked that against the code and the premise did not hold:

- **`isResizable()` on the two orphan families is dead API.** It is a pure virtual implemented by
  exactly three concrete classes and **called by nothing**. The only `isResizable()` callers in the
  codebase are unit tests exercising `BaseComponent`'s version. Its own doc justifies it as "letting
  callers treat the..." — those callers do not exist.
- **The box model's only consumer is `layoutRow()`, which takes `BaseComponent*`.** Sliders and
  viewports therefore cannot be row members at all. Re-declaring `getMarginKey()` on them would have
  added margin support that the margin-consuming mechanism still could not reach — dead API a second
  time, by the same reasoning that produced the first.

So the chapter became a **capability** question rather than a contract-duplication one, and the answer
was to extract a shared base. That also answers the burndown's "one pass or two?" sub-question: **one**,
because a single base carries both contracts.

### Why an abstract base and not a pure interface

`BaseComponent` does not merely declare four getters; it builds **six concrete helpers** on them —
`getBorderBounds()`, `getContentBounds()`, `getTotalMarginWidth()`, `getTotalMarginHeight()`,
`resolveTextHeight()` and the derived `isResizable()`. All read `getLocalBounds()`/`getTransform()` and
consult `GlobalScaleManager`. A pure interface carrying only the getters would have left that box maths
to be reimplemented per family: **three copies of the CSS band order and three places for the
double-scaling rule to drift** — the duplication the extraction exists to remove, reappearing one level
down.

`LayoutParticipant` therefore **implements** the six helpers itself, in terms of its own pure virtuals.

**Rejected alternatives:**
- **Free functions over a pure interface** (`LayoutBox::contentBounds(*this)`) — one implementation
  too, and a cleaner contract/behaviour split, but every existing call site changes syntax, spreading
  the diff across every component instead of confining it to three base classes.
- **CRTP mixin** — avoids the virtual `asComponent()` hop and keeps member-call syntax, but turns the
  three base classes into templates, and `layoutRow()` still needs a non-template common type to hold
  children in a `std::vector`. Two mechanisms where one suffices.
- **Re-declaration on each family** (the burndown's own proposal) — creates a third copy of the
  contract with no compiler link between the copies, and leaves `layoutRow()` unable to accept a
  slider, so the added API stays unreachable.

### Why this is not re-opening the box model

`docs/conventions.md` → "Component and config architecture" marks the `EdgeConfig` box model as **not
to be re-opened**. This plan does not change a single rule of it: the band order, the scaling rule, the
clamping and the throw-on-unpopulated-key behaviour all move **verbatim**. What changes is *which
classes can participate*. Extending reach, not redesigning.

---

## Status

> # ✅ THIS PLAN IS COMPLETE — all six chapters done, 2026-08-20.
>
> **B2 is next**, then C. The order out of the 2026-08-19 grill is **A → B1 → B2 → C**; A and B1 are
> both finished. B2 and C still carry ⛔ banners that need clearing before either becomes active. All
> four complete before the next feature implementation.
>
> Per `CLAUDE.md`, this file **stays in `docs/plans/`** until the developer reviews it and moves it
> manually. Its "Known issues" section below is the first input to whatever plan comes next.
>
> **What the plan achieved.** `LayoutParticipant` now carries the box-model contract and its maths
> without deriving `juce::Component`, so all three base classes implement one definition instead of
> duplicating it. The dead pure-virtual `isResizable()` is gone from both orphan families,
> `layoutRow()` accepts any participant, and a real 2px margin is authored on a `juce::Slider` and
> visible in two approved baselines — something structurally impossible before this plan.
>
> **Chapter-by-chapter:** 1 `LayoutParticipant` created · 2 `BaseComponent` inherits it and is
> stripped · 3 both orphan families join and the dead API goes · 4 `layoutRow()` widened, four unit
> cases · 5 margin authored, `paint()` moved to the box model, two baselines approved · 6
> `conventions.md`, `glossary.md`, `lessons.md`.
>
> **Verification at close.** 32/32 screenshots pass, unit suite green, `check_comments.py` at 0 across
> 112 files. Every doc link in the touched tree resolves.
>
> **Two rulings the developer made mid-plan, both recorded in the chapters they belong to:** Chapter 5
> was to author the margin and change the `paint()` even though that meant two baselines moving rather
> than one, and the vertical slider and viewport were deliberately left un-migrated so that diff kept a
> single cause.
>
> **The `OscillatorPanel` 0.06% screenshot diff is pre-existing and unresolved** — it was verified
> before this plan started, by building with its files removed. It passes, being inside tolerance. See
> Known issues.

---

## Files to be touched

**Source — new**
- `src/Graphics/Components/LayoutParticipant.h` / `.cpp` — the abstract base

**Source — modified**
- `src/Graphics/Components/BaseComponent.h` / `.cpp` — inherit `LayoutParticipant`, remove what moved,
  retarget `layoutRow()`
- `src/Graphics/Components/BaseInteractiveSliderComponent.h` — inherit it, delete dead `isResizable()`
- `src/Graphics/Components/BaseViewportComponent.h` — same
- `src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h` — migrate to per-axis getters
- `src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h` — same
- `src/Graphics/Components/Viewport/ViewportHorizontalComponent.h` — same
- `src/Graphics/Configs/Components/BoxSliderVerticalConfig.h` — margin/padding keys (Ch5)
- `src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h` — same
- `src/Graphics/Configs/Components/ViewportHorizontalConfig.h` — same
- `src/Graphics/Configs/ConfigFactory.cpp` — wire the new fields, author one real margin (Ch5)

**Tests**
- `src/Tests/UnitTests/BaseComponentLayoutRowTests.cpp` — a slider/viewport as row members
- `src/Tests/UnitTests/BaseComponentInsetTests.cpp` — box maths still correct through the new base
- `src/Tests/ScreenshotTestRunner.cpp` — possibly a harness entry for the authored margin

**Docs**
- `docs/human-documentation/src/Graphics/Components/LayoutParticipant.md` — **new**
- `docs/human-documentation/src/Graphics/Components/BaseComponent.md`,
  `BaseInteractiveSliderComponent.md`, `BaseViewportComponent.md` — reasoning moved/updated
- `docs/structure.md` — the new file pair
- `docs/conventions.md` — the contract's new home

---

## Chapter 1 — `LayoutParticipant`

The new abstract base. It owns the layout contract and its maths, and knows nothing about which JUCE
class its implementer derives.

**Design pattern:** abstract base with shared implementation (not a pure interface). **Contract after
this chapter:** any class implementing `asComponent()` and optionally overriding the four getters gets
the entire box model for free, whether it derives `juce::Component`, `juce::Slider` or
`juce::Viewport`.

- [x] Create `src/Graphics/Components/LayoutParticipant.h`:

  ```cpp
  /**
      The layout contract shared by every widget the box model applies to.

      Exists because juce::Slider and juce::Viewport declare juce::Component as a plain base rather
      than a virtual one, so a class deriving either of them cannot also derive BaseComponent. This
      class holds the contract and its maths without deriving juce::Component at all, letting all
      three families implement one shared definition instead of duplicating it.

      An implementer must provide asComponent(). Everything else has a default: the four getters
      return std::nullopt, which is "no fixed size, no margin, no padding".
  */
  class LayoutParticipant
  {
  public:
      virtual ~LayoutParticipant() = default;

      /**
          This participant as a juce::Component.

          The box maths below needs getLocalBounds() and getTransform(), which live on
          juce::Component -- and this class deliberately does not derive it. Every implementer
          returns *this; the two overloads exist because all the helpers below are const.
      */
      [[nodiscard]] virtual juce::Component&       asComponent()       = 0;
      [[nodiscard]] virtual const juce::Component& asComponent() const = 0;

      [[nodiscard]] virtual std::optional<int> getFixedWidth()  const;
      [[nodiscard]] virtual std::optional<int> getFixedHeight() const;

      [[nodiscard]] virtual std::optional<ConfigKeys::EdgeType> getMarginKey()  const;
      [[nodiscard]] virtual std::optional<ConfigKeys::EdgeType> getPaddingKey() const;

      [[nodiscard]] bool isResizable() const
      { return !getFixedWidth().has_value() && !getFixedHeight().has_value(); }

      [[nodiscard]] juce::Rectangle<int> getBorderBounds()  const;
      [[nodiscard]] juce::Rectangle<int> getContentBounds() const;
      [[nodiscard]] int   getTotalMarginWidth()  const;
      [[nodiscard]] int   getTotalMarginHeight() const;
      [[nodiscard]] float resolveTextHeight(int maxTextHeight) const;
  };
  ```

- [x] Move the six helper bodies from `BaseComponent.cpp` into `LayoutParticipant.cpp` **verbatim**,
  substituting `asComponent().getLocalBounds()` for `getLocalBounds()` and
  `asComponent().getTransform()` for `getTransform()`. **Change no maths** — not the band order, not
  the clamping, not the double-scaling rule, not the throw on an unpopulated key.
- [x] Move the four getters' default `std::nullopt` bodies across too.
- [x] **Relocate, do not duplicate, the doc comments.** `BaseComponent.h`'s existing `/** */` blocks on
  these members are the contract and must travel with them. In particular
  `getContentBounds()`'s double-scaling paragraph and `getFixedWidth()`'s
  "std::optional end-to-end so 'fixed, but no size given' is unrepresentable" reasoning are load-bearing
  and exist nowhere else.
- [x] Write `docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`, and move the
  *design history* — why `juce::Slider`'s plain `Component` base forces this, what was rejected — out
  of the three base classes' docs into it.
- [x] Update `docs/structure.md`.
- [x] **Verify**: builds; unit suite green; screenshots bit-identical. Nothing has changed behaviour
  yet — this chapter only moves code.
- [x] Commit.

**Implemented 2026-08-20.** Four notes for Chapter 2:

- **Copied, not moved.** This chapter's own verification gate is "builds; unit suite green", and
  `BaseComponent` still declares all six helpers — physically moving the bodies out would have left
  those declarations undefined and broken the link until Chapter 2 landed. So `LayoutParticipant`
  currently holds a second copy, and **Chapter 2's deletion step is what makes it a move.** The
  duplication is deliberate and lives for exactly one commit.
- **The private `resolveEdges()`/`removeEdges()` pair had to come too**, which this chapter's text did
  not mention — it says "the six helper bodies". They are not part of the contract, but they are the
  single place both the trimming helpers and the margin-extent accessors get their numbers from, so
  leaving them behind would have split one calculation across two classes. Both moved, both private.
- **Three `Component` calls needed the `asComponent()` hop, not two.** The chapter names
  `getLocalBounds()` and `getTransform()`; the actual code reads `getLocalBounds()` and
  **`isTransformed()`** (`getTransform()` is never called). No maths changed — band order, clamping,
  double-scaling rule and the throw on an unpopulated key are all verbatim.
- **The doc-history relocation was deliberately *not* done in this chapter.** The step asks to move
  design history out of the three base classes' docs into the new one, but at this point none of those
  three classes has changed, so their docs are still accurate and emptying them now would make them
  wrong for a commit. `LayoutParticipant.md` was written in full, including the extraction reasoning
  and the rejected alternatives; the *removal* from the other three belongs with the code changes in
  Chapters 2, 3 and 6.

---

## Chapter 2 — `BaseComponent` inherits it

With the contract extracted, `BaseComponent` keeps only what is genuinely its own: `juce::Component`
derivation, the destructor, and `layoutRow()`.

- [x] `class BaseComponent : public juce::Component, public LayoutParticipant`.
- [x] Implement the two `asComponent()` overloads (`return *this;`).
- [x] Delete the six helpers and four getter declarations now inherited. **Confirm each removed
  comment already lives in `LayoutParticipant.h`** before deleting — this is the irreversible step of
  the chapter.
- [x] No diamond exists: `LayoutParticipant` does not derive `juce::Component`, so `BaseComponent` has
  exactly one `Component` base. No virtual inheritance anywhere.
- [x] **Verify**: unit suite green — `BaseComponentInsetTests` in particular, which exercises the box
  maths and must pass unchanged through the new base. Screenshots bit-identical.
- [x] Commit.

**Implemented 2026-08-20.** The copy from Chapter 1 is now a move.

- **Every deleted comment was checked into its new home before deleting**, mechanically rather than by
  eye: seventeen distinctive phrases from the removed blocks were matched against
  `LayoutParticipant.h`/`.cpp`, all present. The single sentence that was *reworded* rather than copied
  — `getMarginKey()`'s "...which is what keeps the two families that cannot derive this class able to
  re-declare the same contract locally" — is history rather than contract once Chapter 3 lands, and it
  is recorded in `LayoutParticipant.md`'s History section instead.
- **Also removed: `#include "Graphics/Configs/ConfigFactory.h"` from `BaseComponent.cpp`.** It was
  there only for `resolveEdges()`. Verified unused before removing, and it is a `.cpp`, so nothing
  else could have been relying on it transitively.
- **The mirrored docs were updated now, not deferred to Chapter 6.** `BaseComponent`'s *design
  reasoning* changed in this commit, and `CLAUDE.md` requires a doc to move in the same commit as the
  reasoning it describes. Eight paragraphs — the `std::optional` end-to-end argument, the
  `isTransformed()`-not-re-derived rule with its JUCE identity-transform note, the empty-rectangle
  clamp, and the four `resolveTextHeight()` paragraphs including the explicitly-rejected width fit —
  moved from `BaseComponent.md` into `LayoutParticipant.md` rather than being deleted and rewritten.
  **Chapter 6's second checkbox is therefore already partly done**; what remains there is the slider
  and viewport docs, which Chapter 3 invalidates.
- **The class-level comment on `BaseComponent` still says the two orphan families "re-declare the
  isResizable() contract locally".** That is still true at this commit and stops being true in
  Chapter 3, which is where it should be deleted — not here.

---

## Chapter 3 — Both orphan families join, and the dead API goes

This is where the actual defect is repaired: the two families gain the contract, and the duplicated
`isResizable()` that has been drifting quietly since 2026-07-10 is deleted.

Both base headers currently carry a comment explaining that the expression is *"duplicated from
BaseComponent rather than forwarded, because this class derives juce::Slider and so cannot inherit it.
Keep the two identical."* That instruction is exactly what this chapter deletes.

- [x] `class BaseInteractiveSliderComponent : public juce::Slider, public LayoutParticipant`, and
  `class BaseViewportComponent : public juce::Viewport, public LayoutParticipant`.
- [x] Implement `asComponent()` in both (`return *this;`).
- [x] **Delete `virtual bool isResizable() const = 0;` from both** — it is replaced by
  `LayoutParticipant`'s derived, non-virtual version, which no subclass can answer inconsistently.
- [x] Migrate the three concrete classes. Each currently reads:

  ```cpp
  [[nodiscard]] bool isResizable() const override
  { return !config.getFixedWidth().has_value() && !config.getFixedHeight().has_value(); }
  ```

  and becomes:

  ```cpp
  [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
  [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
  ```

  The configs already carry both optionals, so this is pure forwarding — no config change needed here.
  The classes are `BoxSliderVerticalComponent`, `BoxSliderHorizontalComponent` and
  `ViewportHorizontalComponent`; `isResizable()` being pure virtual guarantees these are **all** of
  them.
- [x] Delete the now-false "keep the two identical" comments; put the reason the duplication *existed*
  into the mirrored docs if it is not already there.
- [x] **Verify**: unit suite green; screenshots bit-identical. No layout has changed — the same
  optionals are read through a different path.
- [x] Commit.

**Implemented 2026-08-20.** One thing this chapter did not foresee, and it is a hard stop rather than
a nuisance:

- **`juce::Viewport` already declares its own `getContentBounds()`.** It is private, and it means
  something unrelated — the viewport's scrollable content area. That does not save the combination:
  C++ resolves ambiguity at **name-lookup** time, before access control, so combining `juce::Viewport`
  with `LayoutParticipant` makes the bare name a **compile error in every subclass**, not a silent
  resolution to Viewport's. Fixed with `using LayoutParticipant::getContentBounds;` in
  `BaseViewportComponent`, which hides both base names and picks the box model's. It fails loudly
  rather than producing a wrong number, but it is invisible until the two bases are actually
  combined — recorded in `docs/lessons.md`, since the same trap applies to any future JUCE branch
  mixed with a project base.
- **The three concrete classes needed `#include <optional>`.** They now name `std::optional` in their
  own headers, where before they only named `bool`. It resolved transitively through
  `LayoutParticipant.h` either way, but relying on that is how an include graph rots.
- **`BaseComponent`'s class comment was the last stale one** and is fixed here rather than in
  Chapter 6: it claimed the orphan families "re-declare the isResizable() contract locally", which
  this chapter makes false. A sweep for "keep the two identical" and "duplicated from BaseComponent"
  now returns nothing.
- **The two families' mirrored docs were updated here too**, for the same reason Chapter 2's were:
  their design reasoning is what changed. **That completes Chapter 6's second checkbox** — all three
  base-class docs are now current.

---

## Chapter 4 — `layoutRow()` accepts any participant

Until this chapter the extraction is inert: the contract is shared but the only thing that consumes it
still takes `BaseComponent*`.

**`layoutRow()` stays a `BaseComponent` member.** Only panels lay out rows, and a parent doing so is
always a `BaseComponent`; moving it onto `LayoutParticipant` would widen the contract for no caller.
Only its parameter type changes.

- [x] Change the signature to `std::vector<LayoutParticipant*>` (and the same for any column variant).
- [x] Inside, replace `child->setBounds(...)` with `child->asComponent().setBounds(...)`, and likewise
  for any `setTransform`/visibility calls it makes.
- [x] Existing call sites pass `BaseComponent*` values, which convert implicitly to
  `LayoutParticipant*` — so `OvertoneComponent.cpp:59` and friends need no change. Confirm this rather
  than assuming it; a braced initialiser list of mixed pointer types may need the element type stated.
- [x] Add unit cases to `BaseComponentLayoutRowTests`: a slider as a row member with a fixed axis, a
  viewport as a row member, and a mixed row of a panel plus a slider — asserting the same fixed/flex
  behaviour the existing cases assert for panels.
- [x] **Verify**: unit suite green; screenshots bit-identical. No production layout call passes a
  slider yet, so nothing on screen can move.
- [x] Commit.

**Implemented 2026-08-20.** The extraction is no longer inert.

- **The implicit-conversion assumption held, and was confirmed rather than assumed.** Both production
  call sites — `OvertoneComponent.cpp:59` and `ScreenshotTestRunner.cpp:73` — pass braced initialiser
  lists and compiled untouched; no element type had to be stated.
- **What the chapter did not anticipate: a `std::vector<BaseComponent*>` does not convert.** Vectors
  of different element types are unrelated types, so a caller that *materialises* the vector rather
  than passing a braced list has to declare it as `std::vector<LayoutParticipant*>`. Twelve
  declarations across `BaseComponentLayoutRowTests` and `TuningPanelComponentTests` needed changing.
  Nothing in production did, because production builds its rows inline. This is now written into
  `layoutRow()`'s own doc comment, since it is the one thing a future caller can trip over.
- **Four unit cases, not three.** The chapter asked for a slider row member, a viewport row member,
  and a mixed row; a fourth was added asserting the **global downscale step reaches a slider exactly
  as it reaches a panel**. Without it, the mixed-family cases only prove the fixed/flex split is
  shared, not that the transform half is — and the transform half is where the compounding
  double-scale bug lived.
- **These cases are compile-time guards as much as runtime ones.** A row mixing all three families
  would not have *compiled* before this chapter, so their existence is the proof; their assertions
  guard the distribution afterwards. Two new harnesses, `TestRowSlider` and `TestRowViewport`, mirror
  the existing `TestRowComponent` and override nothing but the two getters.

---

## Chapter 5 — Prove it visually, with one authored margin

Everything above is provable by unit test but invisible. **Ruled 2026-08-19: the confirmation should be
visual — a real margin, authored on a real widget, seen in a screenshot** — rather than a synthetic
test config. The point is to see the box model working on a widget that structurally could not have had
a margin before.

**This means the three production configs gain the fields.** The alternative considered was
capability-only — ship the mechanism, add config fields when something needs one — argued for by this
plan's own finding that API without a consumer is what produced the dead `isResizable()`. It was
rejected in favour of visual proof on the real UI.

- [x] Add `marginKey` and `paddingKey` to `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig` and
  `ViewportHorizontalConfig`, matching the shape the five configs that already have them use
  (`ButtonIconConfig`, `MenuDropdownConfig`, `TextLabelDraggableConfig`, `TextLabelStaticConfig`,
  `PresetBrowserConfig`).
- [x] Override `getMarginKey()`/`getPaddingKey()` on the three concrete classes, forwarding to the
  config exactly as the fixed-size getters do.
- [x] Wire the new fields through `ConfigFactory`.
- [x] **Author one real margin** on a single slider — and only one, so the screenshot diff has exactly
  one cause.
- [x] **Verify — read this before approving anything.** Exactly **one** baseline may move, and it must
  be the entry containing the widget whose margin was authored. **Any other movement means a default
  leaked**, which is a bug in this plan, not a baseline to approve. Inspect the diff overlay and
  confirm the change is the authored margin and nothing else before running `--approve`.
- [x] **Verify**: unit suite green.
- [x] Commit.

**Implemented 2026-08-20. Two of this chapter's assumptions did not hold, and the developer ruled on
the replacement.**

- **A margin on any of these three widgets was invisible.** All three paint with
  `fillAll()`/`getLocalBounds()`, or in the viewport's case do not paint at all — so "author a real
  margin and see it in a screenshot" needed an unlisted production change first.
- **"Exactly one baseline may move" was unachievable.** Both sliders appear in two screenshot entries:
  their own, and `HarmonicEditor`, which builds two `ControlBoxSliderHorizontal`s and many
  `HarmonicBoxSliderVertical`s.
- **Ruled 2026-08-20: author it anyway, change the `paint()`, and accept two baselines.** The
  horizontal slider was chosen over the vertical precisely because `HarmonicEditor` holds only two of
  them, so its diff stays readable as "one authored margin" instead of dozens of shifted bars. The
  capability-only alternative was rejected a second time, on the plan's own original grounds.

**How the two causes were kept attributable**, since the commit contains both a paint rewrite and an
authored margin:

1. The `paint()` rewrite landed first with every margin still `std::nullopt`, and was measured alone.
   It moved exactly one entry, `ControlBoxSliderHorizontal`, by **0.61%** — the value fill's
   proportion now taken against the box being filled rather than `getWidth()`. That was already wrong
   by twice the outline width before any margin existed; the margin only made it matter.
2. The margin was then authored and measured. `ControlBoxSliderHorizontal` went to **28.50%** and
   `HarmonicEditor` to **2.19%**, and **no other entry moved at all**.
3. Both diffs were inspected before approving. The slider's new render shows the box inset on all four
   sides with the fill still at the half-value position; `HarmonicEditor`'s overlay highlights the Zoom
   and Slope sliders and **nothing else** — no harmonic bar, label or panel edge. No default leaked.

**Left deliberately unfinished, and recorded under Known issues:** the vertical slider's `paint()` and
the viewport's layout still ignore the box model, so their new `marginKey`/`paddingKey` fields are
inert. Wiring them was in this chapter's scope; making them *visible* was not, and doing it would have
added causes to the one screenshot diff this chapter exists to keep clean.

---

## Chapter 6 — Documentation

- [x] `docs/conventions.md` — record that the box-model contract now lives on `LayoutParticipant`, that
  all three families implement it, and that `isResizable()` is derived and non-virtual everywhere.
- [x] Update the mirrored docs for `BaseComponent`, `BaseInteractiveSliderComponent` and
  `BaseViewportComponent` — each currently explains the duplication as a permanent consequence of
  JUCE's inheritance, which stops being true in Chapter 3.
- [x] `docs/lessons.md` — an entry on the dead-API finding: a contract re-declared "for symmetry" with
  no consumer sat unused from 2026-07-10 until an audit found it, and the fix was to give it a consumer
  rather than another copy.
- [x] Commit.

**Implemented 2026-08-20.**

- **`conventions.md` had six false statements, not one.** The chapter asked only to record the new
  home; the section also still said the viewport base shares "no behavior beyond the `isResizable()`
  contract", that `isResizable()` lives on `BaseComponent`, that `layoutRow()` takes
  `BaseComponent*`, that the `std::nullopt` default lives on `BaseComponent`, and — most misleading —
  carried an "out of scope for now, by design" bullet listing this very plan's work as something not
  being done. All corrected, plus a new bullet for the contract itself with four sub-points: why an
  abstract base rather than an interface, that `isResizable()` is derived everywhere, the
  `juce::Viewport` using-declaration requirement, and that wiring a margin key is not the same as
  honouring it.
- **The mirrored-doc checkbox was already complete**, done across Chapters 2 and 3 where the reasoning
  actually changed rather than batched here. Nothing further was needed.
- **`glossary.md` gained two terms**, which this chapter did not ask for: **Layout participant**,
  because "participant" rather than "component" is load-bearing vocabulary now — it is what
  `layoutRow()` accepts, so being one is what qualifies a widget as a row member; and **Dead API**,
  because the burndown's whole framing changed once that concept had a name and a worked example.

---

## Known issues / follow-ups (for whatever plan comes next)

- **`PanelComponent::OscillatorPanel` differs from its screenshot baseline by 0.06%, and did so
  before this plan started.** Confirmed 2026-08-20 by rebuilding with Chapter 1's new files removed:
  the diff is identical either way, so it is a stale baseline or a rendering nondeterminism that
  predates this work. It PASSes, being inside the harness tolerance, but it makes "every other
  screenshot stays bit-identical" untrue for that one entry — which matters most at Chapter 5, where
  the rule for approving a baseline is that exactly one entry may move. Worth diagnosing before then,
  so it cannot be mistaken for the authored margin leaking.

- **`marginKey`/`paddingKey` are inert on the vertical slider and the viewport.** Chapter 5 wired the
  fields on all three configs but authored a margin, and moved a `paint()`, only on
  `BoxSliderHorizontalComponent`. `BoxSliderVerticalComponent::paint()` still uses
  `fillAll()`/`getLocalBounds()`, and `ViewportHorizontalComponent` has neither a `paint()` nor a
  `resized()` of its own — `juce::Viewport` lays its viewed component out against its own local
  bounds, which the box model does not reach. **Authoring a key on either today silently does
  nothing**, which is a worse failure mode than not having the field. Both mirrored config docs say so.
  Resolve before anyone authors one.

- **`applyFixedSizeFromConfig()` stayed on `BaseComponent`** and was not extracted. It calls
  `setSize()`, so it acts on a widget's bounds rather than querying them, and `LayoutParticipant` is
  query-only by design; its three callers are all `BaseComponent` descendants today. If a slider or
  viewport ever wants it, whether a query-only base should gain an action deserves an explicit answer
  rather than drift. Noted 2026-08-20.
