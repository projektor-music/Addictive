# Sweep plan 2 — The locked slot, the strip's division, and the exit arrow

> ✅ **THIS IS THE ACTIVE PLAN** as of 2026-09-06.
> It is plan **2 of a sequenced set of eight** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes.**
> [`2026-09-06_sweep-1-harmonic-phase.md`](docs/plans/2026-09-06_sweep-1-harmonic-phase.md) is
> finished; plans 3 through 8 still carry their own ⛔ banners and must not be started.

Design decisions settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D1), plus the arrow-ownership decision recorded in Chapter 3 below. Do not re-open them.

---

## Status

**Last completed:** Chapter 4's documentation, its new minimum-height screenshot entry, and its two
checker runs. **The plan is otherwise finished.**
**Next: nothing that can be done unattended.** Six screenshot baselines are waiting on the
developer's eye — the plan asks for exactly that and it is the one judgement no script makes.

**What is waiting, and what changed in each:**

| Entry | Why it moved |
|---|---|
| `HarmonicGlobalsComponent` | 176 → **200 wide**, header gone, top band reserved |
| `HarmonicGlobalsComponent_WidestValues` | same |
| `EffectsStripComponent` | locked slot fixed at 200, five inserts tile the rest, no up-turn |
| `EffectsStripComponent_Narrow` | same, and the division bites hardest here |
| `OvertoneComponent` | the strip below, plus the exit arrow this component now draws |
| `OvertoneComponent_Minimum` | **new entry**, no baseline yet — the generator at 200px, where the tuning panel has zero slack |

The three `InsertSlotComponent` entries moved and then came back to 0.00 % — see Known issues; that
was a defect introduced and fixed inside this plan, not a change to approve.

What to look at, from the plan's own list: the locked slot's left edge against the tuning column's
(they are 2px apart by construction — see Known issues), the arrow sitting in open space touching no
label, and the five insert slots reading as equal.
**Drift/blockers:** none. Re-validated against the tree before starting: `slotBoundsIn()` still
takes `(content, index, leftGutter, gutterWidth)` and divides six ways cumulatively
(`EffectsStripComponent.cpp:95`), `EffectsStripConfig` still carries `leftGutter`
(`EffectsStripConfig.h:103`), `HarmonicGlobalsPanel` still names `HarmonicGlobalsHeader` and
declares no fixed width (`ConfigFactory.cpp:1052`), `HarmonicGlobalsConfig` still takes
`(panelKey, valueKey, descriptorKey, labelHeight, valueHeight, columnGap, paddingKey)`,
`OvertoneConfig` still takes only the panel key and the top-row fraction, and
`ScreenshotTestRunner.cpp:96` still calls `slotBoundsIn()` with the left gutter. Every claim the
plan makes about existing code is accurate.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Generate/Overtone/Units/EffectsStripConfig.h` | `leftGutter` field removed |
| `src/Generate/Overtone/Units/EffectsStripComponent.h` | `slotBoundsIn()` signature changes; `getFlowBounds()` contract changes; class doc updated |
| `src/Generate/Overtone/Units/EffectsStripComponent.cpp` | New division; the up-turn is removed from `rebuildFlowPaths()` |
| `src/Generate/Overtone/Units/HarmonicGlobalsConfig.h` | New `flowBandHeight` field |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.h` | Class doc: header removed, fixed width, reserved band |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp` | Reserves the band before laying out columns |
| `src/Generate/Overtone/OvertoneComponent.h` / `.cpp` | Owns and paints the static exit arrow |
| `src/Generate/Overtone/OvertoneConfig.h` | Arrow geometry and colour keys |
| `src/Graphics/Configs/ConfigFactory.cpp` | `HarmonicGlobalsPanel` loses its header and gains a fixed width; strip config loses `leftGutter`; new arrow colour key |
| `src/Graphics/Configs/ConfigKeys.h` | New `StateColorType` for the arrow, if not reusing the strip's |
| `src/Tests/UnitTests/EffectsStripLayoutTests.cpp` | The width sweep is rewritten for the new division |
| `src/Tests/UnitTests/HarmonicGlobalsTests.cpp` | Band reservation and no-header assertions |
| `src/Tests/ScreenshotTestRunner.cpp` | Calls `slotBoundsIn()`; entry sizes change |
| `tests/screenshots/*` | Re-approved |
| `docs/human-documentation/src/Generate/Overtone/...` | Three mirrored docs |

---

## Chapter 1 — The strip's division

`slotBoundsIn()` currently divides the content into **six equal** slots after a left gutter and five
inner gutters. D1 replaces that: the locked slot takes a fixed width off the left, and the five
insert slots tile whatever remains.

`leftGutter` is removed rather than set to zero. Its only purpose was to hold the up-turn, and
Chapter 3 moves the arrow out of the strip entirely — a config field reserving space for something
that no longer exists there is worse than no field, because the next reader will preserve it.

**Why the locked width is a parameter rather than read inside.** `slotBoundsIn()` is a pure static
precisely so the division can be swept across every width rather than sampled at whatever width a
component happened to be given (2026-09-05 lesson: swapping the arithmetic back to repeated
subtraction produced a ragged edge at width 141, which no hand-picked width would have hit). Reading
a config inside would end that.

### The arithmetic, stated exactly

With `slotCount = 6`, `insertSlotCount = 5`, and five gutters total — one after the locked slot and
four between the insert slots:

```
usable       = max(0, content.width − lockedWidth − (slotCount − 1) × gutterWidth)
slot 0       = [content.x,                        content.x + lockedWidth)
slot i (1..5) left  = content.x + lockedWidth + i × gutterWidth + (usable × (i − 1)) / insertSlotCount
slot i (1..5) right = content.x + lockedWidth + i × gutterWidth + (usable × i)       / insertSlotCount
```

At `i = 5` the right edge is `content.x + lockedWidth + 5×gutterWidth + usable`, which is exactly
`content.getRight()`. The five insert slots therefore **tile the remainder exactly**, and their
widths differ by at most one pixel — the same honest pair the six-way split settled on, for the same
reason: exact tiling and exact equality cannot both hold at a width that does not divide.

### Interface

```cpp
/**
    Slot `index`'s rectangle within an arbitrary `content` band.

    Slot 0 is the LOCKED slot and takes `lockedWidth` off the left. Slots 1..5 are the insert slots
    and tile whatever is left after the five gutters -- one between the locked slot and the first
    insert slot, four between the insert slots.

    Pure and static, so the division can be checked as arithmetic across every width the strip might
    be resized to rather than sampled at whatever width a component happened to be given.

    The five insert slots TILE the remainder exactly: the last one's right edge is the content's
    right edge at every width. What that costs is exact equality between them -- five slots out of a
    width not divisible by five cannot both tile and match -- so widths differ by at most ONE pixel
    and never accumulate: each edge is derived from the whole remainder rather than by subtracting a
    rounded-down width repeatedly, which is what puts the entire shortfall on the last slot.

    Never returns a negative width. A strip too narrow for the locked slot and its gutters collapses
    its insert slots to zero rather than inverting them, which matters because a layout pass runs
    before the first real setBounds(). The LOCKED slot keeps its full width even then, because it is
    the one slot whose width is not this function's to decide.

    @param content     The band the slots and gutters are laid out within.
    @param index       0 .. slotCount - 1. Out of range returns an empty rectangle.
    @param lockedWidth Pixels the locked slot occupies, from the strip's own left edge.
    @param gutterWidth Pixels between two neighbouring slots.
*/
[[nodiscard]] static juce::Rectangle<int> slotBoundsIn(juce::Rectangle<int> content, int index,
                                                       int lockedWidth, int gutterWidth) noexcept;
```

The instance method `getSlotBounds(int)` keeps its signature and feeds `slotBoundsIn()` from
`lockedSlot->getFixedWidth().value_or(0)` and `config.getGutterWidth()`. Reading the locked slot's
own fixed width — rather than authoring a second copy on the strip — is what keeps one owner for
that number.

`EffectsStripConfig`'s constructor loses one parameter:

```cpp
EffectsStripConfig(ConfigKeys::HarmonicGlobalsType lockedSlotKey,
                   ConfigKeys::InsertSlotType insertSlotKey,
                   int gutterWidth,
                   float pathThickness, int pathCornerRadius, int arrowLength, int arrowWidth,
                   ConfigKeys::StateColorType pathKey,
                   ConfigKeys::StateColorType pathInactiveKey,
                   std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);
```

`getLeftGutter()` and the `leftGutter` field go with it, as does its entry in the defaulted
`operator==`.

### Steps

- [x] **Test first**, rewriting the sweep in `src/Tests/UnitTests/EffectsStripLayoutTests.cpp`:
    - [x] `the locked slot keeps its fixed width at every strip width` — sweep widths from 0 to 2000
          and assert slot 0's width is exactly `lockedWidth`, including where the strip is too narrow
          to hold it.
    - [x] `the five insert slots tile the remainder exactly` — at every width in the sweep, slot 5's
          right edge equals the content's right edge, and no two adjacent slots overlap or leave a
          gap other than `gutterWidth`.
    - [x] `insert slot widths differ by at most one pixel` — across the sweep. Neuter the cumulative
          arithmetic into repeated subtraction and confirm this case fails; a tiling test that passes
          against both implementations is not testing the thing it exists for.
    - [x] `a strip narrower than its own locked slot collapses rather than inverting` — no negative
          widths anywhere in the sweep.
    - [x] `slot 0 starts flush at the content's left edge` — the removed left gutter, asserted so it
          cannot quietly come back.
- [x] Watch them fail.
- [x] Change `slotBoundsIn()`'s signature and body.
- [x] Remove `leftGutter` from `EffectsStripConfig` and from its factory registration.
- [x] Update `getSlotBounds()` to read the locked slot's fixed width.
- [x] Update `src/Tests/ScreenshotTestRunner.cpp` (≈ L96), which calls `slotBoundsIn()` directly to
      size the `HarmonicGlobalsComponent` entry.
- [x] Run `python scripts/run_unit_tests.py --filter "EffectsStrip layout"`.
- [x] Commit.

---

## Chapter 2 — The locked slot loses its header and gains a width

The header carried a name and nothing else — no close button, no pop-out. Removing it frees an 18 px
band and lets the slot read as part of the tuning column above it rather than as a sixth box in a row
of six.

**The name is not relocated.** The three column labels already say what the slot does, and the freed
band is wanted for the arrow — putting a title back into it would spend exactly the space that
removing the header existed to free. This reverses the class doc's own statement that the header is
deliberate; that reversal is the developer's and is made here.

**The band must be reserved explicitly.** With the header gone, `getContentTop()` drops from 20 to 5
(padding alone) and the three columns would simply re-centre into the taller content band, leaving no
gap at the top. So the config gains a band height that `resized()` removes before laying out the
columns. It is named for what it is for — the flow's exit — not for the header it replaces.

### Interface

`HarmonicGlobalsConfig` gains one field, placed after `columnGap` so existing positional
construction stays readable:

```cpp
/**
    Pixels reserved across the top of the face, above the three columns.

    The corridor the generator draws its exit arrow through. Reserved HERE rather than left as
    incidental slack because the columns are vertically centred in whatever is left -- without an
    explicit reservation they would drift up into it at every height, and the arrow would be drawn
    over the labels at some sizes and not others.

    Deliberately not called "headerHeight". This slot HAD an 18px header until 2026-09-06 and the
    band happens to be a similar size; naming it after the thing it replaced would invite someone to
    put a title back in it.
*/
[[nodiscard]] int getFlowBandHeight() const { return flowBandHeight; }
```

```cpp
HarmonicGlobalsConfig(ConfigKeys::PanelType panelKey,
                      ConfigKeys::TextLabelDraggableType valueKey,
                      ConfigKeys::TextLabelStaticType descriptorKey,
                      int labelHeight, int valueHeight, int columnGap, int flowBandHeight,
                      std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);
```

Factory changes, both in `ConfigFactory.cpp`:

```cpp
// Headerless as of 2026-09-06, and 200 wide to match the tuning column directly above it. The
// width is the panel's rather than the component's because PanelComponent already forwards
// getFixedWidth() from here, and the strip reads it back through that same accessor -- one owner.
panelConfigs.emplace(HarmonicGlobalsPanel,
    PanelConfig(std::nullopt,
                HarmonicGlobalsPanel_Background, HarmonicGlobalsPanel_OutlineMain,
                HarmonicGlobalsPanel_OutlineAccent, HarmonicGlobalsPanel_Selected,
                HarmonicGlobalsPanel_BackgroundHover, 1.0f,
                200, std::nullopt, Panel_Padding));

harmonicGlobalsConfigs.emplace(HarmonicGlobalsComponent,
    HarmonicGlobalsConfig(HarmonicGlobalsPanel, HarmonicGlobalsTextLabelDraggable,
                          HarmonicGlobalsTextLabelStatic,
                          14, 18, 4, 18, HarmonicGlobalsComponent_Padding));
```

The `HarmonicGlobalsHeader` header config entry is deleted, along with its three `StateColorType`
entries (`HarmonicGlobalsHeader_Text`, `_OutlineMain`, `_OutlineAccent`) and the `HarmonicGlobalsHeader`
enumerator in `ConfigKeys.h`. Leaving a registered-but-unreferenced header entry behind is the kind
of thing `ConfigFactoryTests` will not catch and a future reader will assume is load-bearing.

`HarmonicGlobalsComponent::resized()` reserves the band first:

```cpp
auto content = getContentBounds();
content.setTop(juce::jmax(content.getY(), getContentTop()));

// Reserved before the columns are placed, not after: they are centred in whatever height is left,
// so taking the band afterwards would centre them across it and put labels under the arrow.
content.removeFromTop(config.getFlowBandHeight());
```

### Steps

- [x] **Test first**, in `src/Tests/UnitTests/HarmonicGlobalsTests.cpp`:
    - [x] `no header is built` — the component has no `HeaderComponent` child. Count by type; there
          is nothing else of that type under this component.
    - [x] `all six children are visible` — the base class hides any child sitting above
          `getContentTop()`, silently. This is the assertion that catches a face laid out from
          `getLocalBounds()`, and it already exists in this suite; confirm it still passes with the
          header gone, since `getContentTop()` changes value.
    - [x] `the top band is clear of every child` — no child's `getY()` is less than
          `getContentTop() + flowBandHeight`. This is the assertion the arrow depends on, and it is
          the one that fails if the reservation is taken after centring instead of before.
    - [x] `the slot reports a fixed width of 200 and no fixed height` — `getFixedWidth()` and
          `getFixedHeight()`, which is what the strip reads.
    - [x] Existing cases identifying fields by their parameter's name (not by child index) still
          pass — that idiom is a 2026-09-05 lesson and must not regress.
- [x] Watch the new ones fail.
- [x] Add `flowBandHeight` to `HarmonicGlobalsConfig` (field, getter, constructor parameter, and it
      is covered by the defaulted `operator==` automatically).
- [x] Update the factory registrations; delete the header config, its colour entries and its key.
- [x] Reserve the band in `resized()`.
- [x] Update `HarmonicGlobalsComponent`'s class doc: it currently states *"Locked means exactly that:
      it carries a header with its name and NO close or pop-out button"*. Replace with what is now
      true and why it changed — headerless, fixed at 200 to align with the tuning column, and the
      top band reserved for the generator's exit arrow. Keep the "three controls, not four" paragraph
      untouched; that decision is unaffected.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 3 — The exit arrow moves to `OvertoneComponent`

The signal leaves the locked slot upward, into the tuning column. Until now the strip drew that
up-turn itself, in the left gutter.

**The arrow is static.** It never dims, never changes with occupancy, and nothing in the chain can
alter it — so it does not belong in the strip's `activeFlow`/`inactiveFlow` state, which exists
entirely to express occupancy through colour. That was the developer's own observation and it is what
decides ownership.

**`OvertoneComponent` owns it**, because it is the only component that knows where both the tuning
column and the strip are. Two consequences:

- It is drawn in **`paintOverChildren()`**, not `paint()`. The arrow spans two empty bands — the
  tuning panel's slack (its two units are top-anchored at 60 px each inside a flexible height, so the
  slack sits at the bottom) and the locked slot's newly reserved band. The locked slot fills its own
  background, so anything drawn in `paint()` would be hidden behind it.
- **Spanning both bands is load-bearing, not decorative.** At the minimum window height the top row
  is exactly 120 px and the tuning panel's slack is **zero**. The locked slot's reserved band is the
  only space that exists at every size, so an arrow that lived only in the tuning panel's slack would
  vanish exactly when the window is smallest.

### Geometry

In `OvertoneComponent`'s own coordinates:

```
x       = centre of effectsStrip->getSlotBounds(0), converted into this component's space
bottom  = strip top + locked slot padding + flowBandHeight / 2
top     = tuningPanel bottom − (tuningPanel slack), floored at the strip's top minus flowBandHeight
```

The arrow is a single vertical stroke from `bottom` to `top` with an upward arrowhead at `top`,
using the same stroke thickness and arrow dimensions the strip's flow uses so the two read as one
system.

### Interface

`OvertoneComponent` gains:

```cpp
/**
    Draws the generator's exit arrow, over both children it spans.

    paintOverChildren() rather than paint(): the arrow runs through the locked slot's reserved top
    band, and that slot fills its own background -- anything drawn beneath it would be covered.

    The arrow is STATIC. It does not dim, and nothing in the chain changes it, which is why it lives
    here rather than in the strip's flow paths -- those exist to express occupancy through colour and
    this expresses nothing.
*/
void paintOverChildren(juce::Graphics& g) override;

private:
/**
    The arrow's rectangle in this component's coordinates: the corridor between the tuning column's
    bottom and the locked slot's controls.

    Exposed as its own function rather than inlined into paintOverChildren() so the geometry can be
    asserted without rendering -- the same reason the strip's own layout arithmetic is a pure static.
    Empty before the component has been given bounds.
*/
[[nodiscard]] juce::Rectangle<int> getExitArrowBounds() const;
```

`OvertoneConfig` gains the arrow's own geometry and colour, rather than reaching into the strip's
config: the strip's numbers describe a flow between slots, and a second owner reading them would make
either one un-retunable.

```cpp
OvertoneConfig(ConfigKeys::PanelType panelKey, int topRowNumerator, int topRowDenominator,
               float arrowThickness, int arrowLength, int arrowWidth,
               ConfigKeys::StateColorType arrowKey);
```

### Steps

- [x] **Test first.** A new suite `src/Tests/UnitTests/OvertoneExitArrowTests.cpp`:
    - [x] `the arrow is horizontally centred on the locked slot` — build the generator at the
          composition size, and assert `getExitArrowBounds()`'s centre X matches the locked slot's
          centre X converted into the generator's coordinates.
    - [x] `the arrow spans the locked slot's reserved band` — its bottom is inside that band at
          every generator height in a sweep, including the minimum where the tuning panel has no
          slack at all. This is the case that fails if the arrow is drawn only in the tuning panel's
          slack.
    - [x] `the arrow never overlaps a control` — its bounds intersect no child of the locked slot,
          swept across heights. Depends on Chapter 2's reservation and is what pins the two together.
    - [x] `the arrow is empty before layout` — before `setBounds()`, per the stated contract.
- [x] Watch them fail.
- [x] ~~Remove the up-turn from `EffectsStripComponent::rebuildFlowPaths()`~~ — **done in Chapter 1**,
      because it could not be left behind: the up-turn was drawn at `content.x + leftGutter * 0.5`,
      and Chapter 1 deletes `leftGutter`. The gutter runs and their arrowheads are unchanged.
- [x] ~~Update `getFlowBounds()`'s doc~~ — **done in Chapter 1**, with the removal it describes.
- [x] ~~Update `EffectsStripComponent`'s class doc~~ — **done in Chapter 1**, same reason.
- [x] Add the config fields, the factory registration and the new arrow colour key.
- [x] Implement `getExitArrowBounds()` and `paintOverChildren()`.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 4 — Baselines and documentation

- [x] Run `python scripts/run_screenshot_tests.py --details`. Expect movement in
      `HarmonicGlobalsComponent`, `HarmonicGlobalsComponent_WidestValues`, `EffectsStripComponent`,
      `EffectsStripComponent_Narrow` and the generator composition entry. The
      `HarmonicGlobalsComponent` entries' **sizes** change too, since the runner derives them from
      `slotBoundsIn()`.
- [ ] Approve each by eye. Specifically check: the locked slot's left edge lines up with the tuning
      column's; the arrow sits in open space and touches no label; the five insert slots are visibly
      equal.
- [x] Add a screenshot entry rendering the generator at its **minimum** height, where the tuning
      panel has zero slack. That is the size the arrow is most likely to be wrong at and nothing
      currently renders it. (Plan 5 adds the editor-level minimum entry; this one is the generator
      alone, which is what this plan can verify.)
- [x] Update the mirrored docs for `HarmonicGlobalsComponent`, `EffectsStripComponent` and
      `OvertoneComponent` under `docs/human-documentation/src/Generate/Overtone/`. Each must record
      the reasoning, not just the change: why the header went, why the width is shared with the
      tuning column, and why the arrow moved out of the strip.
- [x] Add a `docs/lessons.md` entry: a static decoration spanning two sibling components belongs to
      their parent and needs `paintOverChildren()`, because a sibling that fills its own background
      hides anything the parent drew beneath it.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both must
      report 0.
- [ ] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments**, three surfaces. `slotBoundsIn()`'s tiling contract is a
  `/** */`; why the band is reserved before centring is a `//`; why the arrow moved owner is
  `docs/human-documentation/`.
- **Pure statics for layout arithmetic**, swept rather than sampled (2026-09-05 lesson).
- **Neuter each guard to prove it guards** — specifically the cumulative-vs-repeated division and the
  band-reserved-before-centring order.
- **Count children by label or by bound parameter, never by index or by bare type** — a slot's
  buttons and its header's buttons share a type (2026-09-05 lesson).
- **Delete a config entry when its last reference goes.** The header config, its colours and its key
  all go together.

---

## Known issues

*(Append anything found while implementing.)*

- **Chapters 1 and 3 are coupled, and the plan splits them in the wrong place.** The up-turn is drawn
  at `content.getX() + config.getLeftGutter() * 0.5f`, so deleting `leftGutter` in Chapter 1 deletes
  the only number that positions it. Three of Chapter 3's steps — removing the up-turn, and the two
  doc corrections that describe its removal — were therefore done in Chapter 1. Chapter 3 is now
  purely *adding* the arrow to `OvertoneComponent`.

- **There is no exit arrow at all between Chapter 1's commit and Chapter 3's.** Accepted rather than
  worked around: the alternative is one very large commit, and the plan already decided the strip
  should not own that arrow.

- **The locked slot is zero pixels wide between Chapter 1's commit and Chapter 2's.** `getSlotBounds()`
  reads `lockedSlot->getFixedWidth().value_or(0)` as the plan specifies, and `HarmonicGlobalsPanel`
  does not declare a fixed width until Chapter 2. Every unit test passes throughout — the sweep reads
  the same config the strip does, so it sweeps against 0 and still asserts the right property — but
  the strip's screenshots are wrong until Chapter 2 and are not re-approved until Chapter 4.

- **The three `InsertSlotComponent` screenshot entries were briefly rendered at the wrong width, by
  this plan.** `ScreenshotTestRunner` had one `lockedSlotWidth()` helper and used it for both slot
  families, which was correct while all six slots were equal and stopped being correct the moment the
  locked slot took a fixed width. The runner now has `slotWidthAt(index)` with a named helper per
  family. The two widths **happen to agree at the reference strip width** — both 176 before, insert
  still 176 after — which is exactly why sharing one helper would otherwise have gone unnoticed.

- **The locked slot does not line up exactly with the tuning column: it is 2px right of it.** The
  strip is given the generator's full content width and then insets its own 2px padding before
  dividing, while the tuning panel starts at the content edge itself. The widths match, which is what
  the 200 was for, but the left edges differ by the strip's padding. Left alone rather than
  "corrected" — whether that reads as aligned is the developer's call, and the fix would be a change
  to the strip's padding or to how the generator hands it the row.

- **`getExitArrowBounds()` is public, not private as the plan specifies.** A private method cannot be
  called by the suite the plan asks for in the same breath. It is an observable geometry accessor
  beside `getSlotBounds()` and `getFlowBounds()`, which are both public for the same reason.

- **The plan's arrow geometry names a "tuning panel slack" that no accessor provided.** Added one:
  `TuningPanelComponent::getContentBottom()`, the Y below which that panel lays out nothing. The
  alternative — having `OvertoneComponent` scan the panel's children for the lowest bottom — would
  have made the parent a second owner of a layout the panel already decided, and would have kept
  answering plausibly after the stacking order changed.

- **The arrow's top is NOT floored a band above the strip, which the plan specifies.** With zero
  slack that floor puts the arrowhead over the tuning unit's own bottom row — it buys a guaranteed
  minimum length at the cost of a guaranteed collision. The top is clamped to the strip's own top
  instead, so at the minimum height the arrow lives entirely inside the reserved band, which is what
  the band was reserved for. Both of the plan's arrow cases still hold, and the reach-into-the-band
  case was verified as a real guard by stopping the arrow at the strip's top edge: every height fails.

- **`ConfigFactoryTests` constructs an `OvertoneConfig` positionally** and is not in the plan's
  "Files to be touched" table. It needed the four new arguments.

- **The plan is wrong about `getContentTop()`.** It says removing the header drops it "from 20 to 5
  (padding alone)". It drops to **0**: `PanelComponent::getContentTop()` returns 0 for a headerless
  panel regardless of its padding, because the value means "clear of the header" rather than "inset
  from my top edge". Nothing about the design changes — `resized()`'s `jmax(content.getY(), ...)`
  keeps the padded top either way — but the clamp went from load-bearing to defensive, and its
  comment said the opposite. Corrected in place.

- **The plan's own "top band is clear" assertion is not sufficient, and neutering proved it.** With
  the reservation removed, at the real slot height of 76 the columns still centre with a 22px top gap
  — comfortably past an 18px band — so "no child's Y is less than the band" passes against the
  mistake it exists to catch. The case therefore also asserts that the top gap EXCEEDS the bottom gap
  by the band, which is what "reserved before centring" actually means. That half fails at every
  height when neutered.

- **`EffectsStripConfig::pathCornerRadius` now draws nothing.** The up-turn was the flow's only
  corner. Left in place rather than deleted, since a branching slot will want it, but it is currently
  an authored number with no effect — worth knowing before it is trusted as evidence of anything.

- **`InsertSlotTests::realSlotWidth()` also called `slotBoundsIn()`**, which the plan's "Files to be
  touched" table does not list. It asked for slot index 1, so it was already asking about an insert
  slot and only needed the new argument.
