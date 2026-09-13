# Modulation set, plan 1 — Drawable curve generalisation

The remap insert's curve and its editor become shared components, so the drawable LFO is their second
consumer rather than a second implementation.

---

## Status

- **Position in the set:** plan 1 of 6, and this one is **FINISHED**.
- **Last completed:** Chapter 6, the last.
- **Next:** plan 2, the substrate.
- **Drift:** `TextLabelDraggableComponent` was hard-bound to `juce::RangedAudioParameter`, which the plan set assumed it was not, so Chapter 3 was inserted to generalise it and the later chapters renumbered.
- **Also changed:** `CurveEditorConfig` carries the two child keys its strip's controls are built from, and chapters 4 and 5 landed in one commit because the move breaks the editor's only consumer until the subclass exists.
- **Order:** 1 drawable curve → 2 substrate → 3 consumer rewiring → 4 LFO modulator → 5 assignment UI → 6 popup and null coverage.

---

## Files to be touched

| File | What happens |
|---|---|
| `src/Generate/Overtone/Inserts/RemapCurve.h/.cpp` | Moved to `src/Core/Curve/DrawableCurve.h/.cpp`, renamed, capacity generalised. |
| `src/Generate/Overtone/Units/RemapEditorComponent.h/.cpp` | Generic half moved to `src/Graphics/Components/CurveEditorComponent.h/.cpp`; a thin subclass stays. |
| `src/Generate/Overtone/Units/RemapEditorConfig.h` | Moved to `src/Graphics/Configs/Components/CurveEditorConfig.h`, renamed, grid fields added. |
| `src/Core/Parameters/DomainStateConfigs.h` | Shared curve lane and capacity constants added. |
| `src/Generate/Overtone/Inserts/RemapInsert.h/.cpp` | Include path and type name updated. |
| `src/Generate/Overtone/Units/InsertSlotComponent.cpp` | Editor construction site updated. |
| `src/Graphics/Configs/ConfigKeys.h` | `RemapEditorType` becomes `CurveEditorType` with a second entry; grid colour keys added. |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | Config family renamed; the second key registered. |
| `src/Core/Parameters/EditableParameter.h` | Gains `getDefaultValue()`; both adapters implement it. |
| `src/Core/Parameters/DomainStateRegistry.h/.cpp` | Gains `getDefault(handle, element, lane)`. |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h/.cpp` | Binds a borrowed `EditableParameter`. |
| Its five owners | Each owns the `ApvtsEditableParameter` its fields now borrow. |
| `src/Tests/UnitTests/RemapCurveTests.cpp` | Renamed to `DrawableCurveTests.cpp`. |
| `src/Tests/UnitTests/RemapEditorTests.cpp` | Renamed to `CurveEditorTests.cpp`. |
| `docs/human-documentation/src/**` | Four mirrored docs move; links re-resolved. |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md` | Updated. |

---

## Chapter 1 — `DrawableCurve` in `Core/Curve/`

The curve type stops belonging to the insert that happened to need it first.

- [x] Create `src/Core/Curve/` and `git mv` `RemapCurve.h/.cpp` into it as `DrawableCurve.h/.cpp`.
- [x] Rename the class `RemapCurve` → `DrawableCurve` throughout.
- [x] Add the shared constants to `DomainStateConfigs.h`, beside the existing insert-curve block:

```cpp
    /** The most points any drawable curve may hold, and so the storage every DrawableCurve carries. */
    static constexpr int curveMaxPoints = 32;

    /** The three lanes every curve entry uses: position, value, and the bend of the segment leaving the point. */
    static constexpr int curveLaneCount = 3;
    static constexpr int curveXLane     = 0;
    static constexpr int curveYLane     = 1;
    static constexpr int curveShapeLane = 2;

    static_assert(insertCurveMaxPoints <= curveMaxPoints,
                  "an entry cannot declare more points than a DrawableCurve can hold");
```

- [x] Point `insertCurveLaneCount`, `insertCurveXLane`, `insertCurveYLane` and `insertCurveShapeLane` at the shared constants rather than holding their own numbers.
- [x] Change `DrawableCurve::maxPoints` to read `DomainStateConfigs::curveMaxPoints`.
- [x] Add the per-entry capacity, since one type now serves entries of different lengths:

```cpp
    /**
        The most points THIS curve may hold, which is its entry's element count rather than the type's
        storage.

        Separate from maxPoints because one type now backs entries of different lengths: the insert
        declares sixteen points and the LFO thirty-two, while both carry the same fixed storage.
        addPoint() refuses at this number, so a curve read out of a short entry can never grow past
        what that entry can store it back into.
    */
    [[nodiscard]] int getCapacity() const noexcept { return capacity; }

    /**
        Sets the per-entry cap, clamped into minPoints..maxPoints.

        Called by readFrom() from the entry's own element count, so a caller that binds an entry never
        states the cap twice. A curve that was never read from an entry keeps maxPoints.

        @param newCapacity the entry's element count.
    */
    void setCapacity(int newCapacity) noexcept;
```

- [x] Add `int capacity = maxPoints;` beside `pointCount`.
- [x] Make `addPoint()` refuse at `capacity` rather than at `maxPoints`.
- [x] Make `readFrom()` call `setCapacity(registry.getElementCount(handle))` before reading points.
- [x] Update `RemapInsert.h/.cpp` to include `Core/Curve/DrawableCurve.h` and name the new type.
- [x] `git mv` `RemapCurveTests.cpp` → `DrawableCurveTests.cpp`, rename its suite, and add two cases: a curve read from a sixteen-element entry refuses a seventeenth point, and `setCapacity` clamps below `minPoints`.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 2 — `CurveEditorConfig` with grid style

The config now configures a reusable widget, so it leaves the section folder and gains the grid's style.

- [x] `git mv` `RemapEditorConfig.h` → `src/Graphics/Configs/Components/CurveEditorConfig.h` and rename the class `CurveEditorConfig`.
- [x] Replace the co-location paragraph in its class comment: it configures a reusable widget, which is why it sits in `Graphics/Configs/Components/` rather than beside a Unit.
- [x] Add four constructor parameters, their getters and their fields, after `curveResolution` and before the two edge keys:

```cpp
      ConfigKeys::StateColorType snapGridKey,   // Key for the snap grid's lines, distinct from gridKey's reference lines
      float snapGridWidth,                      // Snap-grid stroke width in pixels
      float snapGridOpacity,                    // Opacity of the snap grid, 0..1
      int   gridStripHeight,                    // Pixel height reserved above the plotting area for the grid controls, 0 for none
```

- [x] Keep `operator==` defaulted so the round-trip tests cover the new fields without naming them.
- [x] In `ConfigKeys.h`, rename `enum RemapEditorType` → `enum CurveEditorType` and give it two entries:

```cpp
    /** Which drawable-curve editor style to draw. */
    enum CurveEditorType
    {
        RemapCurveEditor,               // The remap insert's curve, opened in a floating window
        LfoCurveEditor                  // The LFO's curve, on the card face and in its pop-out
    };
```

- [x] Rename the six `RemapEditor_*` `StateColorType` entries to `CurveEditor_*`.
- [x] Add `CurveEditor_SnapGrid`, `CurveEditor_GridStripText` and `CurveEditor_GridStripOutline`.
- [x] Rename the `RemapEditor_Padding` edge key to `CurveEditor_Padding` and add `LfoCurveEditor_Padding`.
- [x] In `ConfigFactory.h/.cpp`, rename the family to `getCurveEditorConfig`, `setCurveEditorConfig` and `curveEditorConfigs`.
- [x] Register both keys: `RemapCurveEditor` with `gridStripHeight` 0, `LfoCurveEditor` with 16.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactoryTests` and `--filter StateColorConfigTests`.
- [x] Commit.

---

## Chapter 3 — `TextLabelDraggableComponent` binds an `EditableParameter`

The grid strip's division fields sit over domain state, and the widget was the last typed-input surface still hard-bound to a JUCE parameter.

- [x] Add `getDefaultValue()` to `EditableParameter`, since a field that resets on double-click cannot ask the storage without knowing its tier.
- [x] Implement it on `ApvtsEditableParameter` by forwarding, and on `DomainStateEditableParameter` through a new `DomainStateRegistry::getDefault(handle, element, lane)`.
- [x] Change `TextLabelDraggableComponent`'s constructor to take `EditableParameter&`, drop its owned `ApvtsEditableParameter`, and derive `EditableParameter::Listener` in place of `juce::AudioProcessorParameter::Listener`.
- [x] Replace the thread hop in its change callback with a direct repaint, since the adapter already promises the message thread.
- [x] Give each of the five owners its own `ApvtsEditableParameter`, declared before the field that binds it: `TuningComponent`, `HarmonicGlobalsComponent`, `OutputSectionComponent`, `InsertSlotComponent`, `AhdsrComponent`.
- [x] Add a case to `DomainStateRegistryTests` for `getDefault`, and one to `EditableParameterTests` asserting both adapters report their own storage's default.
- [x] Amend `docs/conventions.md`'s "A typed-input widget binds `EditableParameter`" entry: a widget may borrow its adapter rather than own one.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 4 — `CurveEditorComponent` in `Graphics/Components/`

The editor's generic half moves and gains the grid; the harmonic axis stays behind in `Generate/`.

- [x] `git mv` `RemapEditorComponent.h/.cpp` → `src/Graphics/Components/CurveEditorComponent.h/.cpp` and rename the class.
- [x] Declare the grid binding above the constructor:

```cpp
    /**
        The three entries a grid needs, supplied together because an editor holding one of them and
        not the others can neither draw nor snap correctly.

        A struct rather than three parameters so the no-grid case is one std::nullopt rather than
        three invalid handles, which would be indistinguishable from a resolve that failed.
    */
    struct GridBinding
    {
        DomainStateRegistry::Handle divisionsX;
        DomainStateRegistry::Handle divisionsY;
        DomainStateRegistry::Handle snapEnabled;
    };
```

- [x] Replace the constructor, so the editor binds a curve entry directly rather than an insert block:

```cpp
    /**
        One curve entry, drawn and edited directly.

        @param key         which CurveEditor style to draw with.
        @param domainState the registry holding the curve. Must outlive this component.
        @param watcher     polls the entries' versions so an edit from elsewhere redraws. Must outlive
                           this component.
        @param curveEntry  the curve entry this edits. An invalid handle draws an empty box.
        @param grid        the entries backing the grid controls, or std::nullopt for an editor with
                           no grid, no snapping and no control strip.
    */
    CurveEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                         DomainStateWatcher& watcher, DomainStateRegistry::Handle curveEntry,
                         std::optional<GridBinding> grid = std::nullopt);
```

- [x] Add the two reference-line hooks, which is what lets the harmonic axis stay in `Generate/`:

```cpp
    /**
        Extra vertical reference lines this editor draws, as curve positions in 0..1.

        Empty here: a plain curve editor has only its snap grid. A subclass whose axis means something
        -- the remap insert's logarithmic harmonic axis -- appends the positions that make it
        readable. Called on every paint, into a member vector that is cleared rather than reallocated.

        @param positions appended to, never cleared by the implementer.
    */
    virtual void appendReferencePositions(std::vector<float>& positions) const;

    /**
        Extra horizontal reference lines this editor draws, as curve values in 0..1.

        Empty here, for the same reason. The remap insert appends its three targets' neutral levels,
        which is what lets a user aiming for neutral see where it is.

        @param values appended to, never cleared by the implementer.
    */
    virtual void appendReferenceValues(std::vector<float>& values) const;
```

- [x] Add the snapping arithmetic as a pure static, so it is testable without a mouse:

```cpp
    /**
        `value` snapped to the nearest of `divisions` equal steps across 0..1.

        A division count below 1 returns `value` unchanged, which is what makes "no grid" and "a grid
        of one" the same thing rather than a special case at every call site.

        @param value     a curve position or value, 0..1.
        @param divisions how many equal steps span the axis.
    */
    [[nodiscard]] static float snapToDivisions(float value, int divisions);
```

- [x] Add the private members: `std::optional<GridBinding> grid;`, `std::vector<float> referencePositions;`, `std::vector<float> referenceValues;`, `std::unique_ptr<TextLabelDraggableComponent> divisionsXField;`, `std::unique_ptr<TextLabelDraggableComponent> divisionsYField;`, `std::unique_ptr<ButtonTextComponent> snapToggle;`.
- [x] Build the three children only when `grid` has a value, each bound through a `DomainStateEditableParameter` over its handle.
- [x] Lay the three out across the config's `gridStripHeight` at the top, and reduce the plotting area by that height.
- [x] Read the effective snap state live, so Alt inverts the toggle mid-drag:

```cpp
    const bool snapping = grid.has_value()
                          && (domainState.get(grid->snapEnabled, 0) > 0.5f)
                             != juce::ModifierKeys::getCurrentModifiersRealtime().isAltDown();
```

- [x] Apply snapping in `mouseDrag()`'s point branch and in `mouseDoubleClick()`, on both axes independently.
- [x] Leave the bend drag unsnapped, and leave Ctrl's fine behaviour exactly as it is.
- [x] Draw the snap grid in `paint()` before the reference lines, at `snapGridKey` and `snapGridOpacity`, skipped entirely when `grid` is empty.
- [x] Watch all four entries rather than one, so a division change redraws.
- [x] Rename `getCurve()`'s return type and the `curve` member to `DrawableCurve`.
- [x] Commit.

---

## Chapter 5 — `RemapEditorComponent` becomes a subclass

The insert keeps its harmonic axis without the shared editor learning what a harmonic is.

- [x] Create the pair with `python scripts/new_file.py --name RemapEditorComponent --type component --dest src/Generate/Overtone/Units`.
- [x] Declare it as the thin subclass:

```cpp
/**
    The remap insert's curve editor: a CurveEditorComponent whose axis means harmonics.

    It exists only to supply the two things the shared editor deliberately does not know -- that the X
    axis is logarithmic in harmonic index, and that the Y axis has three neutral levels because one
    curve feeds three targets whose neutral values differ. Both come from RemapInsert rather than being
    restated here, because a picture drawn on a different axis from the one the sound uses is worse
    than no picture.

    It carries no grid: this axis is harmonics, where an even division of the width means nothing.

    Everything else -- point drags, bends, add and remove, the grab radii, the watch -- is the base's.
*/
class RemapEditorComponent  : public CurveEditorComponent
{
public:
    /**
        Resolves `block`'s curve entry and hands it to the base with no grid binding.

        @param key         which CurveEditor style to draw with.
        @param domainState the registry holding the curve. Must outlive this component.
        @param watcher     polls the entry's version so an edit from elsewhere redraws.
        @param block       the 0-based insert block whose curve this edits.
    */
    RemapEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                         DomainStateWatcher& watcher, int block);

protected:
    /** Appends one position per octave of harmonics -- 2, 4, 8 ... 256 -- through RemapInsert's own mapping. */
    void appendReferencePositions(std::vector<float>& positions) const override;

    /** Appends the three targets' neutral levels: volume at 1, phase at 0, ratio at 0.5. */
    void appendReferenceValues(std::vector<float>& values) const override;
};
```

- [x] Move the octave-gridline loop out of the base's `paint()` into `appendReferencePositions()`, keeping its `RemapInsert::harmonicToCurvePosition` call unchanged.
- [x] Move the three neutral-level lines into `appendReferenceValues()`.
- [x] Update `InsertSlotComponent`'s construction site to pass `ConfigKeys::RemapCurveEditor`.
- [x] `git mv` `RemapEditorTests.cpp` → `CurveEditorTests.cpp`, retarget it at the base class, and add cases for `snapToDivisions` at 0, 1 and 16 divisions.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 6 — Documentation

A `src/` move breaks the mirrored docs silently, so it is repaired in the same session.

- [x] `git mv` `docs/human-documentation/src/Generate/Overtone/Inserts/RemapCurve.md` → `docs/human-documentation/src/Core/Curve/DrawableCurve.md`.
- [x] `git mv` `docs/human-documentation/src/Generate/Overtone/Units/RemapEditorComponent.md` → `docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md`.
- [x] `git mv` `docs/human-documentation/src/Generate/Overtone/Units/RemapEditorConfig.md` → `docs/human-documentation/src/Graphics/Configs/Components/CurveEditorConfig.md`.
- [x] Write a new `docs/human-documentation/src/Generate/Overtone/Units/RemapEditorComponent.md` for the subclass, recording that the harmonic axis stayed in `Generate/` because `Modulation/` is shared infrastructure and may not depend on a section.
- [x] Re-resolve the relative links in all four and run `python scripts/check_doc_links.py`.
- [x] Update `docs/structure.md` with `src/Core/Curve/`, the two moved `Graphics/` files and the new subclass.
- [x] Append a `docs/conventions.md` entry: a drawable curve is one shared type over a three-lane domain-state entry, and an editor's axis meaning belongs to the section that owns it rather than to the shared widget.
- [x] Add a `docs/glossary.md` entry for **drawable curve**, superseding the "Remap insert vs. Remap modulator" entry's warning about the overloaded name.
- [x] Add a `docs/lessons.md` entry via `python scripts/manage_lessons.py` recording that the octave gridlines were the only thing coupling the editor to `RemapInsert`.
- [x] Run `python scripts/check_comments.py`.
- [x] Commit.
