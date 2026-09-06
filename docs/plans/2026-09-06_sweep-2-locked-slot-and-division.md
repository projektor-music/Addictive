# Sweep plan 2 — The locked slot, the strip's division, and the exit arrow

> ⛔ **DO NOT START THIS PLAN YET.**
> This is plan **2 of a sequenced set of eight** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes.**
> Finish [`2026-09-06_sweep-1-harmonic-phase.md`](docs/plans/2026-09-06_sweep-1-harmonic-phase.md) first.

Design decisions settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D1), plus the arrow-ownership decision recorded in Chapter 3 below. Do not re-open them.

---

## Status

**Last completed:** nothing — blocked on plan 1.
**Next:** Chapter 1.
**Drift/blockers:** none known. Verified against the tree on 2026-09-06.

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

- [ ] **Test first**, rewriting the sweep in `src/Tests/UnitTests/EffectsStripLayoutTests.cpp`:
    - [ ] `the locked slot keeps its fixed width at every strip width` — sweep widths from 0 to 2000
          and assert slot 0's width is exactly `lockedWidth`, including where the strip is too narrow
          to hold it.
    - [ ] `the five insert slots tile the remainder exactly` — at every width in the sweep, slot 5's
          right edge equals the content's right edge, and no two adjacent slots overlap or leave a
          gap other than `gutterWidth`.
    - [ ] `insert slot widths differ by at most one pixel` — across the sweep. Neuter the cumulative
          arithmetic into repeated subtraction and confirm this case fails; a tiling test that passes
          against both implementations is not testing the thing it exists for.
    - [ ] `a strip narrower than its own locked slot collapses rather than inverting` — no negative
          widths anywhere in the sweep.
    - [ ] `slot 0 starts flush at the content's left edge` — the removed left gutter, asserted so it
          cannot quietly come back.
- [ ] Watch them fail.
- [ ] Change `slotBoundsIn()`'s signature and body.
- [ ] Remove `leftGutter` from `EffectsStripConfig` and from its factory registration.
- [ ] Update `getSlotBounds()` to read the locked slot's fixed width.
- [ ] Update `src/Tests/ScreenshotTestRunner.cpp` (≈ L96), which calls `slotBoundsIn()` directly to
      size the `HarmonicGlobalsComponent` entry.
- [ ] Run `python scripts/run_unit_tests.py --filter "EffectsStrip layout"`.
- [ ] Commit.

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

- [ ] **Test first**, in `src/Tests/UnitTests/HarmonicGlobalsTests.cpp`:
    - [ ] `no header is built` — the component has no `HeaderComponent` child. Count by type; there
          is nothing else of that type under this component.
    - [ ] `all six children are visible` — the base class hides any child sitting above
          `getContentTop()`, silently. This is the assertion that catches a face laid out from
          `getLocalBounds()`, and it already exists in this suite; confirm it still passes with the
          header gone, since `getContentTop()` changes value.
    - [ ] `the top band is clear of every child` — no child's `getY()` is less than
          `getContentTop() + flowBandHeight`. This is the assertion the arrow depends on, and it is
          the one that fails if the reservation is taken after centring instead of before.
    - [ ] `the slot reports a fixed width of 200 and no fixed height` — `getFixedWidth()` and
          `getFixedHeight()`, which is what the strip reads.
    - [ ] Existing cases identifying fields by their parameter's name (not by child index) still
          pass — that idiom is a 2026-09-05 lesson and must not regress.
- [ ] Watch the new ones fail.
- [ ] Add `flowBandHeight` to `HarmonicGlobalsConfig` (field, getter, constructor parameter, and it
      is covered by the defaulted `operator==` automatically).
- [ ] Update the factory registrations; delete the header config, its colour entries and its key.
- [ ] Reserve the band in `resized()`.
- [ ] Update `HarmonicGlobalsComponent`'s class doc: it currently states *"Locked means exactly that:
      it carries a header with its name and NO close or pop-out button"*. Replace with what is now
      true and why it changed — headerless, fixed at 200 to align with the tuning column, and the
      top band reserved for the generator's exit arrow. Keep the "three controls, not four" paragraph
      untouched; that decision is unaffected.
- [ ] Run the unit suite.
- [ ] Commit.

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

- [ ] **Test first.** A new suite `src/Tests/UnitTests/OvertoneExitArrowTests.cpp`:
    - [ ] `the arrow is horizontally centred on the locked slot` — build the generator at the
          composition size, and assert `getExitArrowBounds()`'s centre X matches the locked slot's
          centre X converted into the generator's coordinates.
    - [ ] `the arrow spans the locked slot's reserved band` — its bottom is inside that band at
          every generator height in a sweep, including the minimum where the tuning panel has no
          slack at all. This is the case that fails if the arrow is drawn only in the tuning panel's
          slack.
    - [ ] `the arrow never overlaps a control` — its bounds intersect no child of the locked slot,
          swept across heights. Depends on Chapter 2's reservation and is what pins the two together.
    - [ ] `the arrow is empty before layout` — before `setBounds()`, per the stated contract.
- [ ] Watch them fail.
- [ ] Remove the up-turn from `EffectsStripComponent::rebuildFlowPaths()` — everything after the
      gutter loop. The gutter runs and their arrowheads are unchanged.
- [ ] Update `getFlowBounds()`'s doc: its top is no longer "the strip's top edge, because the flow
      leaves upward". It is now the gutter runs' own extent. Say where the exit arrow went, so a
      reader looking for the up-turn finds it in one step.
- [ ] Update `EffectsStripComponent`'s class doc, which currently describes the flow as *"turning up
      at the left end into the tuning panel and harmonic editor"*.
- [ ] Add the config fields, the factory registration and the new arrow colour key.
- [ ] Implement `getExitArrowBounds()` and `paintOverChildren()`.
- [ ] Run the unit suite.
- [ ] Commit.

---

## Chapter 4 — Baselines and documentation

- [ ] Run `python scripts/run_screenshot_tests.py --details`. Expect movement in
      `HarmonicGlobalsComponent`, `HarmonicGlobalsComponent_WidestValues`, `EffectsStripComponent`,
      `EffectsStripComponent_Narrow` and the generator composition entry. The
      `HarmonicGlobalsComponent` entries' **sizes** change too, since the runner derives them from
      `slotBoundsIn()`.
- [ ] Approve each by eye. Specifically check: the locked slot's left edge lines up with the tuning
      column's; the arrow sits in open space and touches no label; the five insert slots are visibly
      equal.
- [ ] Add a screenshot entry rendering the generator at its **minimum** height, where the tuning
      panel has zero slack. That is the size the arrow is most likely to be wrong at and nothing
      currently renders it. (Plan 5 adds the editor-level minimum entry; this one is the generator
      alone, which is what this plan can verify.)
- [ ] Update the mirrored docs for `HarmonicGlobalsComponent`, `EffectsStripComponent` and
      `OvertoneComponent` under `docs/human-documentation/src/Generate/Overtone/`. Each must record
      the reasoning, not just the change: why the header went, why the width is shared with the
      tuning column, and why the arrow moved out of the strip.
- [ ] Add a `docs/lessons.md` entry: a static decoration spanning two sibling components belongs to
      their parent and needs `paintOverChildren()`, because a sibling that fills its own background
      hides anything the parent drew beneath it.
- [ ] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both must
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
