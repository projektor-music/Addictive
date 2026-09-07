# Sweep plan 3 — The empty slot's square, and the picker it opens

> ⛔ **DO NOT START THIS PLAN YET.**
> This is plan **3 of a sequenced set of nine** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes → 9 testing dial-back.**
> Finish [`2026-09-06_sweep-2-locked-slot-and-division.md`](docs/plans/2026-09-06_sweep-2-locked-slot-and-division.md)
> first — this plan's screenshot baselines are captured after the strip's division changes.

Design decisions settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D2). Do not re-open them.

---

## Status

**Last completed:** nothing — blocked on plan 2.
**Next:** Chapter 1.
**Drift/blockers:** none known. Verified against the tree on 2026-09-06.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Generate/Overtone/Units/InsertSlotConfig.h` | New `dummySquareSize` field |
| `src/Generate/Overtone/Units/InsertSlotComponent.h` | New `getDummyBounds()`; class doc updated |
| `src/Generate/Overtone/Units/InsertSlotComponent.cpp` | `paint()` skips the panel when empty; `paintDummy()` draws a fixed square; `openPicker()` re-anchors and its stale comment is corrected |
| `src/Graphics/Configs/ConfigFactory.cpp` | `InsertSlotConfig` registration gains the square size |
| `src/Tests/UnitTests/InsertSlotTests.cpp` | New cases for the fixed square |
| `src/Tests/UnitTests/MenuListPlacementTests.cpp` | One case pinning that a small anchor still measures its own rows |
| `tests/screenshots/*` | `InsertSlotComponent_Empty`, both strip entries, the composition |
| `docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md` | Reasoning |

---

## Chapter 1 — A fixed square, centred in an invisible box

Today an empty slot fills its whole rectangle with the panel's background and outline and draws a
12 px plus in the middle. The rectangle is whatever the strip's division hands it, so it **changes
aspect ratio** with the window — which is the "they change shape when resized" half of the finding.

The fix is to stop drawing the slot and start drawing a **fixed-size square**, centred in the slot's
rectangle. The rectangle stops being a thing that is drawn and becomes an invisible positioning box,
which is exactly how the finding describes it.

**The size, and why this number.** The framing given was a 3 × 3 division of the slot with the square
in the middle cell. That cell is at its smallest when the slot is at its smallest: the strip's slot
is 76 px tall at the generator's minimum height, giving a middle cell about 25 px tall. A **24 px**
square therefore fits the middle cell at every size the layout permits, and being fixed it never
changes shape. The plus glyph inside it stays at the existing 12 px, half the square.

Both numbers are **feel constants** — authored to be looked at and retuned by eye, not derived. Say
so in the config so nobody tries to compute them later.

**The panel border goes with it.** Drawing a full-slot outline *and* a small square inside it is a box
inside a box; the square is meant to be the object. An empty slot already has no children at all —
`rebuildFace()` hides even the header — so skipping the panel's own paint leaves nothing behind.

**The whole slot stays clickable.** The square is the visual affordance, but a 24 px target inside a
176 px slot would be a worse thing to hit than what exists now. An empty slot has nothing else to
click, so there is no gesture for the surrounding area to collide with. This is stated because it is
the part a reader will assume was an oversight.

### Interface

`InsertSlotConfig` gains one field, after `dummyPlusSize`:

```cpp
/**
    The side of the square an empty slot draws, in pixels.

    FIXED, which is the whole point: the slot's own rectangle is whatever the strip's division hands
    it and therefore changes aspect ratio with the window, so a dummy drawn to fill it changes shape.
    Drawing a fixed square inside that rectangle turns the rectangle into an invisible positioning
    box.

    A feel constant, not a derived one. 24 comes from wanting the square inside the middle cell of a
    3x3 division of the slot at the SMALLEST slot the layout permits -- 76px tall, so a middle cell
    about 25px tall. Retune it by eye; nothing computes from it.
*/
[[nodiscard]] int getDummySquareSize() const { return dummySquareSize; }
```

```cpp
InsertSlotConfig(ConfigKeys::PanelType panelKey,
                 ConfigKeys::MenuDropdownType pickerKey,
                 ConfigKeys::ButtonTextType toggleKey,
                 ConfigKeys::TextLabelDraggableType depthKey,
                 ConfigKeys::StateColorType disabledKey,
                 ConfigKeys::StateColorType dummyKey,
                 int toggleHeight, int depthHeight, int columnGap,
                 int dummyPlusSize, int dummySquareSize,
                 std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);
```

`InsertSlotComponent` gains one accessor, so the geometry is assertable without rendering:

```cpp
/**
    The square an empty slot draws, centred in the slot's own rectangle.

    Its size is fixed and its position is the slot's centre, so this is the one place the "invisible
    positioning box" idea is expressed. Also the picker's anchor, which is what makes the menu open
    beside a small button rather than flush with the slot's top edge at the slot's width.

    Meaningful whether or not the slot is empty -- an occupied slot simply does not draw it. Empty
    before the component has been given bounds.
*/
[[nodiscard]] juce::Rectangle<int> getDummyBounds() const;
```

Implementation:

```cpp
juce::Rectangle<int> InsertSlotComponent::getDummyBounds() const
{
    const int side = config.getDummySquareSize();

    // withSizeKeepingCentre rather than arithmetic on the centre point: it rounds the same way on
    // both axes, where centre-minus-half rounds toward zero and puts the square a pixel high in a
    // slot of odd height.
    return getLocalBounds().withSizeKeepingCentre(side, side);
}
```

`paint()` becomes:

```cpp
void InsertSlotComponent::paint(juce::Graphics& g)
{
    // The panel is NOT painted when empty. An empty slot's object is the square; drawing the slot's
    // own background and outline around it would be a box inside a box, and the slot's rectangle is
    // meant to be an invisible positioning box rather than a thing.
    if (isEmpty())
    {
        paintDummy(g);
        return;
    }

    PanelComponent::paint(g);

    const auto content = contentBand();

    for (int index = 0; index < columnCount; ++index)
        if (! supportsTarget(index))
            paintDisabledTarget(g, columnAt(content, index), index);
}
```

`paintDummy()` draws the square's outline and the plus centred inside it, both in the dummy colour.

### Steps

- [ ] **Test first**, in `src/Tests/UnitTests/InsertSlotTests.cpp`:
    - [ ] `the dummy square keeps its size at every slot size` — sweep the slot's bounds across a
          wide range of widths and heights and assert `getDummyBounds()` is always
          `dummySquareSize` × `dummySquareSize`. This is the "changes shape when resized" finding,
          pinned.
    - [ ] `the dummy square is centred` — its centre equals the slot's centre, at both odd and even
          widths and heights. The odd cases are the ones that catch centre-minus-half rounding.
    - [ ] `the square fits inside a minimum-height slot` — at 76 px tall, the square plus a margin is
          inside the slot's bounds. Guards the number against a later slot-height change.
    - [ ] `an empty slot has no children` — already true, asserted here because the paint change
          depends on it and nothing else states it.
    - [ ] `an occupied slot does not draw the dummy` — `isEmpty()` false, and the occupied path is
          unchanged.
- [ ] Watch them fail.
- [ ] Add `dummySquareSize` to `InsertSlotConfig` and its factory registration (24).
- [ ] Implement `getDummyBounds()`, rewrite `paint()` and `paintDummy()`.
- [ ] Update `InsertSlotComponent`'s class doc: the "Empty is PAINTED, not built" paragraph stays and
      gains the square. Add why the slot's own panel is skipped when empty, and why the whole slot
      nevertheless stays clickable.
- [ ] Run `python scripts/run_unit_tests.py --filter "InsertSlot"`.
- [ ] Commit.

---

## Chapter 2 — Anchor the picker on the square

The picker reads as *"a header opening up"* for a precise reason: it is anchored on the whole slot, so
`MenuListComponent` takes the slot's width as its column-width floor and opens flush with the slot's
top edge at the slot's width. That is the geometry of a header expanding — the same rectangle growing
downward.

Anchoring on the 24 px square drops the floor to 24, so the list measures its own labels and opens
beside a small button. That is the standard idiom and the widget explicitly supports it.

**The comment at the anchor is currently wrong and must be corrected, not just moved.** It reads:
*"Anchored on the WHOLE SLOT rather than on a small button, which is the point: MenuListComponent
measures its rows against its anchor's width, and a narrow anchor is what once collapsed every row of
a menu to '...'."* That bug was fixed. `MenuListComponent::showFor()`'s own contract now states the
anchor rectangle's width is *"a **floor** on the column width, never the width itself"* and that
*"Anchoring a menu on a small icon button is supported."* A stale justification is worse than none,
because it reads as a reason not to make this change.

### Steps

- [ ] **Test first**, in `src/Tests/UnitTests/MenuListPlacementTests.cpp` (or
      `MenuListWidthTests.cpp`, whichever already owns width behaviour — check before adding):
    - [ ] `a small anchor does not narrow the list` — show a list of long labels against a 24 px
          anchor and assert its width is driven by the measured labels, not by the anchor. This is
          the property the whole chapter rests on, and pinning it here means a future regression in
          `MenuListComponent` fails in the widget's own suite rather than showing up as an
          unreadable effect picker.
- [ ] In `src/Tests/UnitTests/InsertSlotTests.cpp`:
    - [ ] `the picker is anchored on the dummy square` — assert the picker's bounds relate to
          `getDummyBounds()` rather than to the slot. Assert against the square's geometry stated as
          literals, not by calling the same accessor the implementation uses.
- [ ] Watch them fail.
- [ ] Change `openPicker()`'s last line to `picker->showFor(*this, getDummyBounds());`.
- [ ] Replace the anchor comment. It must say: anchored on the square because the slot's own width
      made the list open as a header does, and the anchor width is only a floor so a small anchor
      does not narrow the rows. Name the floor behaviour, since that is the fact that makes it safe.
- [ ] Run the unit suite.
- [ ] Commit.

---

## Chapter 3 — Baselines and documentation

- [ ] Run `python scripts/run_screenshot_tests.py --details`. Expect movement in
      `InsertSlotComponent_Empty`, `EffectsStripComponent`, `EffectsStripComponent_Narrow` and the
      generator composition entry. `InsertSlotComponent_Occupied` and `_GreyedTargets` must **not**
      move — if they do, the paint change leaked into the occupied path.
- [ ] Approve by eye. Check specifically that the empty squares are visibly identical to each other
      at every position in the bar, and that the flow's gutter runs still meet the squares sensibly
      now that the slot's own outline is gone.
- [ ] Update `docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md`: the fixed
      square, the invisible positioning box, why the panel is not painted when empty, why the whole
      slot stays clickable, and the picker re-anchor with the corrected reasoning.
- [ ] Add a `docs/lessons.md` entry: a justification comment can outlive the bug it cites. This one
      argued for a whole-slot menu anchor on the strength of a rendering bug that had already been
      fixed, and it would have prevented the change if taken at face value. When a comment justifies
      a decision by naming a defect, the defect's current status is part of what has to be checked.
- [ ] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both 0.
- [ ] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments.** `getDummyBounds()`'s contract is a `/** */`; why
  `withSizeKeepingCentre` is a `//`; the rejected floating-chooser and centred-list options belong in
  `docs/human-documentation/`.
- **Feel constants are authored and labelled as such**, so a later reader retunes rather than derives.
- **Assert geometry against literals**, not against the accessor under test.
- **A widget's own property belongs in the widget's own suite** — the small-anchor case goes to
  `MenuList*Tests`, not to the slot's.

---

## Known issues

*(Append anything found while implementing.)*
