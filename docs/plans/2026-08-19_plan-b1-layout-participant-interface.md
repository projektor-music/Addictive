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

> # ⛔ NOT THE ACTIVE PLAN — do not start this one until Plan A is finished.
>
> **Four plans came out of the same grill and all four are dated 2026-08-19, so "most recently
> touched" cannot identify the active one.** The order is **A → B1 → B2 → C**. B1 has no *technical*
> dependency on A, but the agreed order stands.
>
> ---
>
> **Fully grilled 2026-08-19 — no open questions.**
>
> **Next action once this plan is active:** Chapter 1, step 1 — create
> `src/Graphics/Components/LayoutParticipant.h`.
>
> **The one deliberate visual change in this plan** is Chapter 5's authored margin. Every other
> screenshot must stay bit-identical. See Chapter 5 before approving any baseline.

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

- [ ] Create `src/Graphics/Components/LayoutParticipant.h`:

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

- [ ] Move the six helper bodies from `BaseComponent.cpp` into `LayoutParticipant.cpp` **verbatim**,
  substituting `asComponent().getLocalBounds()` for `getLocalBounds()` and
  `asComponent().getTransform()` for `getTransform()`. **Change no maths** — not the band order, not
  the clamping, not the double-scaling rule, not the throw on an unpopulated key.
- [ ] Move the four getters' default `std::nullopt` bodies across too.
- [ ] **Relocate, do not duplicate, the doc comments.** `BaseComponent.h`'s existing `/** */` blocks on
  these members are the contract and must travel with them. In particular
  `getContentBounds()`'s double-scaling paragraph and `getFixedWidth()`'s
  "std::optional end-to-end so 'fixed, but no size given' is unrepresentable" reasoning are load-bearing
  and exist nowhere else.
- [ ] Write `docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`, and move the
  *design history* — why `juce::Slider`'s plain `Component` base forces this, what was rejected — out
  of the three base classes' docs into it.
- [ ] Update `docs/structure.md`.
- [ ] **Verify**: builds; unit suite green; screenshots bit-identical. Nothing has changed behaviour
  yet — this chapter only moves code.
- [ ] Commit.

---

## Chapter 2 — `BaseComponent` inherits it

With the contract extracted, `BaseComponent` keeps only what is genuinely its own: `juce::Component`
derivation, the destructor, and `layoutRow()`.

- [ ] `class BaseComponent : public juce::Component, public LayoutParticipant`.
- [ ] Implement the two `asComponent()` overloads (`return *this;`).
- [ ] Delete the six helpers and four getter declarations now inherited. **Confirm each removed
  comment already lives in `LayoutParticipant.h`** before deleting — this is the irreversible step of
  the chapter.
- [ ] No diamond exists: `LayoutParticipant` does not derive `juce::Component`, so `BaseComponent` has
  exactly one `Component` base. No virtual inheritance anywhere.
- [ ] **Verify**: unit suite green — `BaseComponentInsetTests` in particular, which exercises the box
  maths and must pass unchanged through the new base. Screenshots bit-identical.
- [ ] Commit.

---

## Chapter 3 — Both orphan families join, and the dead API goes

This is where the actual defect is repaired: the two families gain the contract, and the duplicated
`isResizable()` that has been drifting quietly since 2026-07-10 is deleted.

Both base headers currently carry a comment explaining that the expression is *"duplicated from
BaseComponent rather than forwarded, because this class derives juce::Slider and so cannot inherit it.
Keep the two identical."* That instruction is exactly what this chapter deletes.

- [ ] `class BaseInteractiveSliderComponent : public juce::Slider, public LayoutParticipant`, and
  `class BaseViewportComponent : public juce::Viewport, public LayoutParticipant`.
- [ ] Implement `asComponent()` in both (`return *this;`).
- [ ] **Delete `virtual bool isResizable() const = 0;` from both** — it is replaced by
  `LayoutParticipant`'s derived, non-virtual version, which no subclass can answer inconsistently.
- [ ] Migrate the three concrete classes. Each currently reads:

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
- [ ] Delete the now-false "keep the two identical" comments; put the reason the duplication *existed*
  into the mirrored docs if it is not already there.
- [ ] **Verify**: unit suite green; screenshots bit-identical. No layout has changed — the same
  optionals are read through a different path.
- [ ] Commit.

---

## Chapter 4 — `layoutRow()` accepts any participant

Until this chapter the extraction is inert: the contract is shared but the only thing that consumes it
still takes `BaseComponent*`.

**`layoutRow()` stays a `BaseComponent` member.** Only panels lay out rows, and a parent doing so is
always a `BaseComponent`; moving it onto `LayoutParticipant` would widen the contract for no caller.
Only its parameter type changes.

- [ ] Change the signature to `std::vector<LayoutParticipant*>` (and the same for any column variant).
- [ ] Inside, replace `child->setBounds(...)` with `child->asComponent().setBounds(...)`, and likewise
  for any `setTransform`/visibility calls it makes.
- [ ] Existing call sites pass `BaseComponent*` values, which convert implicitly to
  `LayoutParticipant*` — so `OvertoneComponent.cpp:59` and friends need no change. Confirm this rather
  than assuming it; a braced initialiser list of mixed pointer types may need the element type stated.
- [ ] Add unit cases to `BaseComponentLayoutRowTests`: a slider as a row member with a fixed axis, a
  viewport as a row member, and a mixed row of a panel plus a slider — asserting the same fixed/flex
  behaviour the existing cases assert for panels.
- [ ] **Verify**: unit suite green; screenshots bit-identical. No production layout call passes a
  slider yet, so nothing on screen can move.
- [ ] Commit.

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

- [ ] Add `marginKey` and `paddingKey` to `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig` and
  `ViewportHorizontalConfig`, matching the shape the five configs that already have them use
  (`ButtonIconConfig`, `MenuDropdownConfig`, `TextLabelDraggableConfig`, `TextLabelStaticConfig`,
  `PresetBrowserConfig`).
- [ ] Override `getMarginKey()`/`getPaddingKey()` on the three concrete classes, forwarding to the
  config exactly as the fixed-size getters do.
- [ ] Wire the new fields through `ConfigFactory`.
- [ ] **Author one real margin** on a single slider — and only one, so the screenshot diff has exactly
  one cause.
- [ ] **Verify — read this before approving anything.** Exactly **one** baseline may move, and it must
  be the entry containing the widget whose margin was authored. **Any other movement means a default
  leaked**, which is a bug in this plan, not a baseline to approve. Inspect the diff overlay and
  confirm the change is the authored margin and nothing else before running `--approve`.
- [ ] **Verify**: unit suite green.
- [ ] Commit.

---

## Chapter 6 — Documentation

- [ ] `docs/conventions.md` — record that the box-model contract now lives on `LayoutParticipant`, that
  all three families implement it, and that `isResizable()` is derived and non-virtual everywhere.
- [ ] Update the mirrored docs for `BaseComponent`, `BaseInteractiveSliderComponent` and
  `BaseViewportComponent` — each currently explains the duplication as a permanent consequence of
  JUCE's inheritance, which stops being true in Chapter 3.
- [ ] `docs/lessons.md` — an entry on the dead-API finding: a contract re-declared "for symmetry" with
  no consumer sat unused from 2026-07-10 until an audit found it, and the fix was to give it a consumer
  rather than another copy.
- [ ] Commit.

---

## Known issues / follow-ups (for whatever plan comes next)

*(Empty — this plan has not started. Anything found while implementing goes here.)*
