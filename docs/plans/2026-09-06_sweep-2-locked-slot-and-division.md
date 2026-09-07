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

**Last completed:** Chapters 1–4, and **Chapter 5.1, 5.2 and 5.3** (2026-09-07). The locked slot
escapes the strip's content band on three sides and sits one row above its parent, where JUCE clips
its top outline away; it now carries no padding and reserves no band, so its three columns are
centred in the whole square; and the exit arrow lives entirely in the tuning column's slack, a
configured gap clear of both ends, drawn only where there is room for a real arrow.

**5.2 and 5.3 were committed together, and had to be** — `getExitArrowBounds()` read
`getFlowBandHeight()` for the arrow's bottom edge, so deleting that field breaks the build until 5.3
rewrites the geometry. Same coupling the Known issues already records between Chapters 1 and 3. The
mirrored docs for all three files were done here rather than left to 5.4.

**Next:** Chapter 5.4 — screenshot baselines, `docs/lessons.md`, `docs/structure.md`.

Chapter 5's approval step still supersedes Chapter 4's — every baseline that chapter left waiting
moves again, so nothing should be approved until Chapter 5 is finished.

**Why there is a fifth chapter.** The developer looked at the built result and found two things. The
exit arrow reads as clipping into the locked slot, and the slot's spacing looks wrong against the
tuning column above it. Both were settled the same evening against two annotated mockups
(`global + arrow tweaks option 1/2*.png`, project root — they were read pixel-by-pixel, and their
measured difference is a single row: option 1 draws the globals' own top outline directly under the
divider line, option 2 has no second line at all).

**Chapter 4's approvals are void.** Its six waiting baselines all move again under Chapter 5. Do not
approve anything until Chapter 5's own baseline step.

**Drift/blockers:** none. Every claim Chapter 5 makes about existing code was verified on 2026-09-06:
`PanelComponent::paint()` draws all four outline edges with one `drawRect` and cannot suppress one
(`PanelComponent.cpp`); JUCE clips a child to its parent's bounds via
`g.reduceClipRegion(child.getBounds())` in `Component::paintComponentAndChildren()`
(`lib/JUCE/modules/juce_gui_basics/components/juce_Component.cpp:1767`), which is what makes the
clipped-outline trick work; `getBorderBounds()` and `getContentBounds()` are both **public** on
`LayoutParticipant` and both resolve against current bounds, already scaled by
`GlobalScaleManager`'s step; `HarmonicGlobalsComponent_Padding` has exactly two references
(`ConfigFactory.cpp:711` and `:1256`) plus its key.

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

## Chapter 5 — The locked slot fills its square, and the arrow stays out of it (2026-09-06)

Chapters 1–3 gave the locked slot a width that matches the tuning column and a band for the arrow to
run through. Seen on screen, two things are wrong with that.

**The arrow reads as clipping into the slot.** It ends inside the reserved band, a few pixels above
the labels, and the eye reads a line entering a box rather than a signal leaving one. Both mockups
show it stopping *above* the divider line entirely, in the tuning column's own slack.

**And the slot's spacing fights the column above it.** It carries the chain strip's 2px padding on
every side, so its outline sits 2px inside the box it occupies while the tuning column's units draw
theirs *on* the panel outline. Two boxes that are meant to read as one column are inset differently.

This chapter is the developer's design, settled in conversation on 2026-09-06 against the two
mockups. **The insert slots are deliberately untouched** — they are being redesigned later, so the
locked slot gets its own spacing rules rather than the strip's.

### Files to be touched

| File | What happens to it |
|---|---|
| `src/Generate/Overtone/Units/EffectsStripComponent.h` | New `LockedSlotOverhang`; `slotBoundsIn()` gains it; new `lockedSlotOverhang()`; `clippedOutlineRow` |
| `src/Generate/Overtone/Units/EffectsStripComponent.cpp` | Slot 0 derived from the border box, one row higher |
| `src/Generate/Overtone/Units/HarmonicGlobalsConfig.h` | `flowBandHeight` removed — field, getter, constructor parameter, doc |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.h` / `.cpp` | The reservation goes; class doc records why |
| `src/Generate/Overtone/OvertoneConfig.h` | New `arrowGap` |
| `src/Generate/Overtone/OvertoneComponent.h` / `.cpp` | New arrow geometry; `paintOverChildren()`'s reason changes |
| `src/Graphics/Configs/ConfigFactory.cpp` | Globals padding key dropped; `HarmonicGlobalsComponent_Padding` deleted; `arrowGap` registered |
| `src/Graphics/Configs/ConfigKeys.h` | `HarmonicGlobalsComponent_Padding` enumerator deleted |
| `src/Tests/UnitTests/EffectsStripLayoutTests.cpp` | Overhang cases; every `slotBoundsIn()` call gains an argument |
| `src/Tests/UnitTests/HarmonicGlobalsTests.cpp` | Band cases replaced by no-padding and centring cases |
| `src/Tests/UnitTests/OvertoneExitArrowTests.cpp` | Rewritten around gaps and disappearance |
| `src/Tests/UnitTests/InsertSlotTests.cpp`, `src/Tests/ScreenshotTestRunner.cpp` | `slotBoundsIn()` call sites |
| `tests/screenshots/*` | Re-approved, superseding Chapter 4 |
| `docs/human-documentation/src/Generate/Overtone/...` | Three mirrored docs |

---

### 5.1 — The locked slot escapes the strip's padding, and loses one row to the clip

**The target, stated as coordinates**, using the mockups' own pixel numbers so the result is
checkable rather than described. The generator's content starts at x = 6. The tuning panel occupies
x = 6..206 and its bottom outline is the divider row at y = 363; the chain strip begins at y = 364.
The locked slot must occupy **x = 6..206** and its background must begin at **y = 364**, with the
divider row above it left exactly as the tuning panel drew it.

**Three of its four sides come off the strip's *border* box rather than its content box.** The strip
keeps its 2px padding for the five insert slots; the locked slot ignores it on left, top and bottom.
That single change does all the alignment work at once, and the right edge is the part worth stating
because it is not obvious: with the left edge moved out by the padding and the width unchanged at
200, the right edge lands on `strip.x + 199` — and the strip's x *is* the generator's content x, the
same origin the tuning panel starts from. So the two right outlines coincide with no second number
authored anywhere. The developer's *"one pixel too far to the right"* is this padding; it is 2px.

**The fourth side is a deliberate one-pixel overflow, and it is the whole trick.** The top outline
must not be drawn at all: the divider row already carries a line, and a second line directly beneath
it is what makes option 1 look heavier than option 2. `PanelComponent::paint()` draws all four edges
with one `drawRect()` and has no way to omit one. So instead the slot is positioned **one row above
the strip's border box**, and JUCE clips it away: `Component::paintComponentAndChildren()` wraps each
child in `g.reduceClipRegion(child.getBounds())`, and the strip's own context is already clipped to
the strip. The slot's top outline row therefore falls outside its parent and is never rasterised,
while everything from the next row down draws normally.

*This was the developer's own idea and it is better than both alternatives considered.* **Rejected: a
per-edge outline field on `PanelConfig`** — it works, and it would be reusable, but it changes a
config shared by every panel in the plugin to serve one slot. **Rejected: bridging the row division**,
giving the strip a rectangle that overlaps the top row so the slot can draw its own outline on the
divider row — that costs the generator's single-owner rule (*"the lower row is given whatever the
upper one did not take"*) and makes `slotBoundsIn()` return a different height for slot 0 than for
the rest.

**What the trick costs, stated so nobody removes it as dead code.** The slot's `getY()` is one less
than anything visible, so its height is one greater than its visible height, and *any* future code
measuring the slot from its own bounds is off by one at the top. And the visible top line belongs to
the tuning panel, not to this slot — if that panel ever stops sitting directly above with the same
left and right edges, the locked slot loses its top edge with nothing to report it. The unit case
`the locked slot's top row is outside the strip` is what states the first; the second is a real
dependency and is recorded in Known issues rather than defended against.

**The gutter after the locked slot becomes 2px wider than the others.** Slot 1 is still derived from
the content band exactly as it is today, so moving slot 0's right edge 2px left widens the gap
between them without touching the five insert slots' widths at all. That is the intended behaviour —
the locked slot gets its own spacing rules — and it matches the mockups, where that gutter measures
23px against the insert slots' 22.

#### Interface

`EffectsStripComponent`, public, beside `slotCount`:

```cpp
/**
    How far the LOCKED slot escapes the strip's content band, in pixels, on each side it escapes.

    Only three sides: the right edge is decided by the locked width and must not move, because it
    is what lines the slot up with the tuning column above it.

    A parameter rather than something slotBoundsIn() works out for itself, for the reason that
    function is a pure static at all -- so the division can be swept across every width and every
    overhang rather than sampled at whatever the strip happened to be given.
*/
struct LockedSlotOverhang
{
    int left = 0;
    int top = 0;
    int bottom = 0;

    bool operator== (const LockedSlotOverhang&) const = default;
};

/**
    The one row of the locked slot that is deliberately positioned outside the strip.

    JUCE clips a child to its parent, so a slot placed one row high loses exactly its top outline --
    which is the point: the row above it already carries the divider line the top row's panels draw,
    and a second line directly beneath that is what makes the pair read as one thick rule instead of
    one edge. PanelComponent draws all four outline edges with a single drawRect() and cannot omit
    one, so this is how the edge is suppressed.
*/
static constexpr int clippedOutlineRow = 1;
```

`slotBoundsIn()` gains one parameter. Its `@param` block gains:

```cpp
    @param overhang    How far slot 0 escapes `content` on its left, top and bottom. Slots 1..5
                       ignore it entirely.
```

and its signature becomes:

```cpp
[[nodiscard]] static juce::Rectangle<int> slotBoundsIn(juce::Rectangle<int> content, int index,
                                                       int lockedWidth, int gutterWidth,
                                                       LockedSlotOverhang overhang) noexcept;
```

with one new instance method beside `getSlotBounds()`:

```cpp
/**
    The overhang getSlotBounds() feeds slotBoundsIn(), derived from this strip's own two box bands.

    Derived rather than authored, and that matters twice over: it is exactly the padding the insert
    slots keep, so the two can never disagree, and LayoutParticipant's bands are already scaled by
    the editor-wide step -- an authored number would be a raw one and would drift at any scale but
    1.0.

    Empty on every side before the strip has been given bounds.
*/
[[nodiscard]] LockedSlotOverhang lockedSlotOverhang() const;
```

Implementation, in full:

```cpp
EffectsStripComponent::LockedSlotOverhang EffectsStripComponent::lockedSlotOverhang() const
{
    const auto border = getBorderBounds();
    const auto content = getContentBounds();

    return { content.getX() - border.getX(),
             content.getY() - border.getY() + clippedOutlineRow,
             border.getBottom() - content.getBottom() };
}
```

and `slotBoundsIn()`'s locked branch:

```cpp
    if (index == lockedSlotIndex)
        return { content.getX() - overhang.left,
                 content.getY() - overhang.top,
                 lockedWidth,
                 content.getHeight() + overhang.top + overhang.bottom };
```

`getSlotBounds()` passes `lockedSlotOverhang()`. Everything below the locked branch is unchanged.

#### Steps

- [x] **Test first**, in `src/Tests/UnitTests/EffectsStripLayoutTests.cpp`. Every existing call to
      `slotBoundsIn()` gains an overhang argument; the sweeps below use a real one.
    - [x] `the locked slot escapes the content band on three sides` — swept: slot 0's left is
          `content.x - overhang.left`, its top `content.y - overhang.top`, its bottom
          `content.bottom + overhang.bottom`, and its width still exactly `lockedWidth`.
    - [x] `the overhang does not move the insert slots` — the same sweep run twice, once with a zero
          overhang and once with a real one, asserting slots 1..5 are identical between them. This is
          the guard that the locked slot's own spacing rules stay its own.
    - [x] `the locked slot's right edge does not move with the overhang` — the alignment claim, and
          the one a reader will otherwise assume the left overhang broke.
    - [x] `a strip narrower than its locked slot still produces no negative slots` — the existing
          case, re-run with an overhang, since the overhang adds to the height.
    - [x] Through the component: `the locked slot's outlines land on the strip's border box` —
          `getSlotBounds(0)`'s left and bottom equal `getBorderBounds()`'s.
    - [x] Through the component: `the locked slot's top row is outside the strip` —
          `getSlotBounds(0).getY() == getBorderBounds().getY() - clippedOutlineRow`. **Neuter
          `clippedOutlineRow` to 0 and confirm this fails**; it is the only thing stating that the
          overflow is deliberate.
- [x] Watch them fail.
- [x] Add `LockedSlotOverhang`, `clippedOutlineRow` and `lockedSlotOverhang()`; extend
      `slotBoundsIn()`.
- [x] Update the two other call sites: `src/Tests/ScreenshotTestRunner.cpp`'s `slotWidthAt()` and
      `src/Tests/UnitTests/InsertSlotTests.cpp`'s `realSlotWidth()`. Both ask about width only, so
      both may pass a default-constructed overhang — say so in a comment, or a later reader will
      assume they were missed.
- [x] Run `python scripts/run_unit_tests.py --filter "EffectsStripComponent layout"`.
- [x] Commit.

---

### 5.2 — No padding, and the band goes with the arrow

The locked slot's own 5px padding is removed as well: it *"fills up the square it is deposited in"*.
With three of the strip's four insets already gone, leaving the slot's own inset would put the gap
back one level down.

**And the 18px flow band is removed.** It was reserved for exactly one reason — the arrow needed a
corridor that existed at every window height — and 5.3 takes the arrow out of the slot entirely. A
reservation whose recorded reason is no longer true is worse than no reservation, because the next
reader trusts it. Removing it also re-centres the three columns: with the band and no padding they
would sit 9px below centre in a 76px slot, which is the asymmetry the developer chose against.

*This reverses Chapter 2, and deliberately.* Chapter 2's reasoning was right about the mechanism —
the columns are centred in whatever is left, so anything the arrow needs has to be reserved before
they are placed — and wrong only in assuming the arrow would go there.

#### Interface

`HarmonicGlobalsConfig` loses `flowBandHeight`: the field, `getFlowBandHeight()`, the constructor
parameter and its `@param` line. The constructor returns to:

```cpp
HarmonicGlobalsConfig(ConfigKeys::PanelType panelKey,
                      ConfigKeys::TextLabelDraggableType valueKey,
                      ConfigKeys::TextLabelStaticType descriptorKey,
                      int labelHeight, int valueHeight, int columnGap,
                      std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);
```

The factory registration drops both the band and the padding key, taking the default `std::nullopt`:

```cpp
harmonicGlobalsConfigs.emplace(HarmonicGlobalsComponent,
    HarmonicGlobalsConfig(HarmonicGlobalsPanel, HarmonicGlobalsTextLabelDraggable,
                          HarmonicGlobalsTextLabelStatic, 14, 18, 4));
```

`HarmonicGlobalsComponent_Padding` then has no references left: delete its `EdgeConfig`
(`ConfigFactory.cpp:711`) and its enumerator (`ConfigKeys.h:145`), per the convention that a config
entry goes when its last reference does.

`HarmonicGlobalsComponent::resized()` loses the `content.removeFromTop(...)` line. **Keep the
`getContentTop()` clamp**, and keep its comment saying it is now defensive: with no header and no
padding it is a no-op, and it is what would catch a header coming back.

#### Steps

- [x] **Test first**, in `src/Tests/UnitTests/HarmonicGlobalsTests.cpp`:
    - [x] `the face has no padding` — `getContentBounds()` equals `getBorderBounds()`. Both are
          public on `LayoutParticipant`, so this needs no accessor.
    - [x] `the three columns are centred in the full height` — the gap above the topmost child equals
          the gap below the lowest, within one pixel, swept across heights. This is the case that
          fails if any reservation survives, and it is the exact inverse of the case it replaces.
    - [x] Delete `the top band is clear of every child`, and delete the `bandHeight()` helper.
    - [x] `no header is built`, `every child is visible` and the fixed-width case are unchanged and
          must still pass.
- [x] Watch the new ones fail.
- [x] Remove `flowBandHeight` from `HarmonicGlobalsConfig`; drop the padding key and the band from the
      factory registration; delete `HarmonicGlobalsComponent_Padding` and its key.
- [x] Remove the reservation from `resized()`.
- [x] Rewrite `HarmonicGlobalsComponent`'s class doc: the reserved-band paragraph Chapter 2 added is
      now wrong. Replace it with why the face carries no inset of its own — it fills the square the
      strip gives it, its outline sits on that square's edge the way the tuning column's units sit on
      their panel's, and its top edge is the divider line rather than an outline of its own.
- [x] Run the unit suite.
- [x] Commit.

---

### 5.3 — The arrow stops above the divider, and is allowed to disappear

The arrow now lives entirely in the tuning column's slack. It stops a gap short of the divider line
and starts a gap below the tuning unit, and it is drawn only while there is room for a real arrow.

**It is allowed to vanish, and that is the developer's decision rather than a limitation.** *"I'm OK
with the arrow being the first element to go if the height is such that that is required."* At the
minimum window height the tuning column has no slack, so there is nowhere for it — and the
alternative, letting it cross into the slot, is the thing this chapter exists to stop.

**`paintOverChildren()` is still required, and for a different reason than before.** Chapter 3 used
it because the locked slot fills its own background. The arrow no longer overlaps that slot at all —
but it now sits entirely inside the *tuning panel*, which also fills its own background. The reason
changes; the mechanism does not. That comment must be corrected rather than left, because it names
the wrong component.

**Why a minimum height rather than letting it shrink.** Below a head plus an equal stem the mark
stops reading as an arrow and becomes a stray chevron pointing at nothing. Derived from
`arrowLength` rather than authored as a second number, so the two cannot drift.

#### Interface

`OvertoneConfig` gains one field, placed after `arrowWidth`:

```cpp
/**
    Clear pixels between the arrow and whatever it points from and towards.

    The same gap at both ends deliberately: the arrow is one mark spanning one empty band, and an
    asymmetric pair of gaps reads as the arrow belonging to whichever end it sits nearer.
*/
[[nodiscard]] int getArrowGap() const { return arrowGap; }
```

```cpp
OvertoneConfig(ConfigKeys::PanelType panelKey, int topRowNumerator, int topRowDenominator,
               float arrowThickness, int arrowLength, int arrowWidth, int arrowGap,
               ConfigKeys::StateColorType arrowKey);
```

Registered as **6**, a feel value meant to be retuned:

```cpp
overtoneConfigs.emplace(OvertoneComponent,
    OvertoneConfig(OscillatorPanel, 3, 5, 1.5f, 5, 4, 6, Overtone_ExitArrow));
```

`getExitArrowBounds()`, in full — the geometry is the chapter:

```cpp
juce::Rectangle<int> OvertoneComponent::getExitArrowBounds() const
{
    if (effectsStrip == nullptr || tuningPanel == nullptr || getWidth() <= 0)
        return {};

    const auto lockedInStrip = effectsStrip->getSlotBounds(EffectsStripComponent::lockedSlotIndex);

    if (lockedInStrip.isEmpty())
        return {};

    const auto locked = getLocalArea(effectsStrip.get(), lockedInStrip);
    const int gap = config.getArrowGap();

    // The divider is the row the top row's panels draw their bottom outline on, which is the row
    // directly above the strip. The arrow stops short of it and never crosses it: a line entering a
    // box reads as something going INTO the chain, which is the opposite of what this says.
    const int dividerY = effectsStrip->getY() - 1;
    const int bottom = dividerY - gap;
    const int top = tuningPanel->getY() + tuningPanel->getContentBottom() + gap;

    // Below a head plus an equal stem this stops being an arrow and becomes a chevron pointing at
    // nothing, so it is not drawn at all. Losing it is accepted: it is the first thing to go as the
    // window shortens, which is what letting it live only in the tuning column's slack costs.
    if (bottom - top < config.getArrowLength() * 2)
        return {};

    const int spread = juce::jmax(1, config.getArrowWidth());

    // Still centred on the locked slot, although it no longer touches it: what the arrow points
    // away from is that slot, and the tuning column it points into is the same width.
    return { locked.getCentreX() - spread, top, spread * 2, bottom - top };
}
```

`paintOverChildren()`'s body is unchanged. Only its doc comment moves, from *"the arrow runs through
the locked slot's reserved top band, and that slot fills its own background"* to the tuning panel.

#### Steps

- [x] **Test first**, rewriting `src/Tests/UnitTests/OvertoneExitArrowTests.cpp`:
    - [x] `the arrow never enters the chain strip` — `arrow.getBottom() <= effectsStrip->getY()`,
          swept across heights. Replaces `the arrow reaches the locked slot's reserved band`, which
          asserted the opposite.
    - [x] `the arrow clears the divider by the configured gap` — its bottom is exactly `gap` rows
          above the divider row.
    - [x] `the arrow clears the tuning unit by the same gap` — its top is exactly `gap` rows below
          the tuning panel's `getContentBottom()`.
    - [x] `the arrow disappears rather than shrinking to a chevron` — empty at the minimum height,
          and **not** empty at the composition height. Both halves are needed: an implementation
          that never draws an arrow passes the first alone.
    - [x] `the arrow is horizontally centred on the locked slot` and `the arrow is empty before
          layout` — unchanged.
    - [x] Delete `the arrow never overlaps a control`. It is now subsumed: an arrow that never
          enters the strip cannot reach a control inside it, and keeping a case that passes for a
          reason other than the one it names is worse than not having it.
    - [x] **Neuter both gap terms** (drop the `+ gap` and `- gap`) and confirm the two gap cases fail.
- [x] Watch them fail.
- [x] Add `arrowGap` to `OvertoneConfig` and to the factory registration.
- [x] Rewrite `getExitArrowBounds()` as above.
- [x] Correct `paintOverChildren()`'s doc comment — it names the wrong component now.
- [x] Update `OvertoneComponent`'s class doc, which states the arrow *"runs through the locked slot's
      reserved top band"*.
- [x] Run the unit suite.
- [x] Commit.

---

### 5.4 — Baselines and documentation

- [ ] Run `python scripts/run_screenshot_tests.py --details`. Expect movement in everything Chapter 4
      left waiting — `HarmonicGlobalsComponent`, `HarmonicGlobalsComponent_WidestValues`,
      `EffectsStripComponent`, `EffectsStripComponent_Narrow`, `OvertoneComponent` — plus
      `OvertoneComponent_Minimum`, which should now show **no arrow at all**.
- [ ] Approve by eye against the mockups. What to check, in order: a **single** line on the divider
      row rather than two; the locked slot's left, right and bottom outlines landing on the same
      lines the tuning column's do; the three columns visibly centred; and the arrow clear of both
      ends with no part of it below the divider.
- [ ] If `OvertoneComponent_Minimum` still shows an arrow, the minimum-height rule is not firing —
      stop and diagnose rather than approving.
- [x] Update the three mirrored docs under `docs/human-documentation/src/Generate/Overtone/` (done
      in 5.2/5.3's own commit, per the same-session documentation rule). All
      three carry statements this chapter reverses, and each reversal is what the doc is for:
      `HarmonicGlobalsComponent.md`'s reserved-band section, `EffectsStripComponent.md`'s division
      section (the locked slot no longer sits inside the content band), and `OvertoneComponent.md`'s
      *"spanning two empty bands is load-bearing"* paragraph, which is now false — the arrow spans
      one band and is allowed to disappear.
- [ ] Add a `docs/lessons.md` entry for the clipped-outline trick: a child positioned one row outside
      its parent loses exactly that row to `reduceClipRegion`, which is a way to suppress one edge of
      an outline that a shared config draws with a single `drawRect`. Record what it costs — the
      component's own bounds no longer describe what is visible, and the visible edge belongs to a
      neighbour.
- [ ] Update `docs/structure.md` for the three changed test suites.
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

- **There is NO exit arrow at the composition height, and that is measured rather than estimated.**
  The plan's 5.4 expects the `OvertoneComponent` baseline to still show one and only
  `OvertoneComponent_Minimum` to lose it. Both lose it. The tuning column's two units are fixed and
  top-anchored and settle at y = 143 once the top row is tall enough to hold them, while the divider
  row sits at y = 139 at the 221px composition height — so the slack is *negative* there, before any
  gap is taken. The generator has to be roughly **280px** tall before an arrow is drawn at all
  (measured at 200/221/240/260/280: empty, empty, empty, empty, 20px tall).

  This follows directly from the settled decision — the arrow lives only in that slack and is the
  first element to go — so it is recorded rather than re-opened. But it means the arrow is absent at
  the reference window size, not only at the minimum, and 5.4's approval step should expect that.
  `OvertoneExitArrowTests` asserts geometry at height 520 for the same reason.

- **5.2 and 5.3 cannot be separate commits.** `OvertoneComponent::getExitArrowBounds()` read
  `HarmonicGlobalsConfig::getFlowBandHeight()` for the arrow's bottom edge, and 5.2 deletes that
  field while 5.3 is what stops reading it. 5.2's "Files to be touched" table lists neither
  `OvertoneComponent` nor `OvertoneExitArrowTests`. Committed together rather than inventing a
  throwaway intermediate geometry — the same coupling, and the same resolution, as Chapters 1 and 3.

- **`ConfigFactoryTests` needed the new `arrowGap` argument** and is not in 5.3's "Files to be
  touched" table, for the second time in this plan — it constructs an `OvertoneConfig` positionally.

- **`HarmonicGlobalsTests` has no `bandHeight()` helper to delete**, which 5.2 asks for. The band was
  read inline in the case being replaced.

- **`the locked slot's top row is outside the strip` cannot be written the way the plan states it.**
  The plan asks for `getSlotBounds(0).getY() == getBorderBounds().getY() - clippedOutlineRow`, and
  that assertion is worthless: `getSlotBounds()` derives the slot's top from the same constant, so
  both sides move together and neutering the constant to 0 leaves the case passing — confirmed by
  actually neutering it. The case asserts `getSlotBounds(0).getY() < 0` instead, which is the claim
  that makes the trick work at all, since JUCE clips a child against its parent's LOCAL bounds rather
  than against a border box. That also quietly pins the strip to having no margin: give it one and
  the escaped row lands back inside the parent and stops being clipped.

- **The gap after the locked slot is no longer one gutter, and one existing case asserted it was.**
  `slot bounds follow a resize` swept every gap through the component and expected `gutterWidth`
  everywhere. It now expects `gutterWidth + lockedSlotOverhang().left` after slot 0. This is the
  behaviour Chapter 5.1 describes — the mockups' 23px against the insert slots' 22 — but the case
  is not in the chapter's "Files to be touched" list and it fails the moment the escape is applied.

- **The locked slot's visible top edge is drawn by the tuning panel, not by the slot.** Chapter 5
  suppresses the slot's own top outline by letting it fall outside the parent and be clipped, and the
  divider row above it is the four top-row panels' bottom outlines. If the tuning panel ever stops
  sitting directly above the locked slot with the same left and right edges — a narrower tuning
  column, a reordered top row, a gap between the two rows — the locked slot loses its top edge and
  nothing reports it. Recorded rather than defended against: the alternative was a per-edge outline
  field on the shared `PanelConfig`, which was rejected as too wide a change for one slot.

- **`getSlotBounds(0)` is one pixel taller than what is visible.** Any future code measuring the
  locked slot from its own bounds is off by one at the top. One unit case states it; nothing else
  will.

- **Chapter 2's reserved band and Chapter 5's removal of it are one commit's work apart in the same
  plan.** Worth knowing before reading the history: the band was not a mistake, it was reserved for
  an arrow whose route changed. If a future design puts the arrow back into the slot, the band is
  what has to come back, and Chapter 2 has the reasoning intact.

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
