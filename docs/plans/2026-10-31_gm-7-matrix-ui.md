# gm-7: Matrix UI

⛔ Do not start until gm-6 is finished; order: gm-1 to gm-12.

Replaces the Mix tab's placeholder with the one 8×16 grid.

Design: `docs/plugin-vision.md` §4.2 "Matrix" and §6.2.

## Status

- **Finished** 2026-10-31.
- Last completed: chapter 3.
- Next: nothing in this plan.
- Drift: one `MixMatrixConfig` serves the grid, its cells and the tab, so the plan's cell and tab keys were not added and cells take no domain state until they gain a mode; `Text_dim` does not exist, so a zero value dims by alpha; the zero detent is a `DetentParameter` over the field's parameter; the `MixTab` baseline is approved in gm-8, because the strips land on the same render.

## Files to be touched

| File | Change |
|---|---|
| `src/Mix/UI/MixTabComponent.h/.cpp` | New: the tab's content. |
| `src/Mix/UI/MixMatrixComponent.h/.cpp` | New: the grid. |
| `src/Mix/UI/MatrixCellComponent.h/.cpp` | New: one cell. |
| `src/Mix/UI/MixMatrixConfig.h` | New. |
| `src/PluginEditor.h/.cpp` | Viewport on the Mix tab, slot-click glow. |
| `src/Graphics/Configs/*`, `src/Core/Managers/ColorManager*` | Keys, two tint roles. |
| `src/Tests/ScreenshotTestRunner.cpp`, `tests/screenshots/MixTab` | Fifth key, approved by the developer on 2026-10-31. |
| `docs/conventions.md` | Rule 3 records the fifth key. |
| `res/manual/` | Mixer Matrix, modes, Send. |

## Layout spec

The tab's authored height is 321, and `ViewportVerticalComponent` scrolls below it, as the OSC tab does.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Row label | 36 × 18 | 4 left | 4 | 11 mono | "M1" |
| Column header | 78 × 16 | 0 | 4 | 10 mono | "M1"... "Ch 1"... |
| Cell | 78 × 18 | 1 between rows | outline 1 | 10 mono | |
| Mode box | 24 × 18, left of a modulation cell | 0 | 4 | 10 mono | "PM" |
| Amount | 54 × 18, rest of a modulation cell | 0 | 4 | 10 mono | "-100" |
| Level | 54 × 18, left of an output cell | 0 | 4 | 10 mono | "-100" |
| Count box | 24 × 18, right of an output cell | 0 | 4 | 10 mono | "x8" |

- Sum across: 4 + 36 + 16 × 78 = 1288, leaving 12 for the right edge and panel padding; the columns' width flexes to the remainder.
- Sum down: 16 + 1 + 8 × 18 + 7 × 1 = 168 of 321, leaving 153 for gm-8's strips with its gap.
- A text box's height is 18 with a 10 px font, so vertical padding is 4 on each side.
- The widest text "-100" at 10 px mono is 24 wide inside 54; "PM" is 12 inside 24; "x8" is 12 inside 24.
- Budget at the minimum width: columns reach 38 wide, so the content takes the editor's scale step as a fixed-width child rather than squeezing.
- A cell at zero dims its text to `Text_dim`, per M7, and the two halves differ by a tint at low alpha.
- Row and column labels are `Text_main`.

## Chapter 1: Cells

```cpp
// src/Mix/UI/MatrixCellComponent.h
/** One grid cell: a modulation cell's mode and amount, or an output cell's level and unison count. Message thread. */
class MatrixCellComponent final : public BaseComponent
{
public:
    enum class Kind { Modulation, Output };

    /** `source` is the row, and `destination` a slot or channel by `kind`; every reference must outlive this. */
    MatrixCellComponent(ConfigKeys::MatrixCellType key, Kind kind, int source, int destination,
                        ParameterRegistry& registry, DomainStateRegistry& domainState,
                        DomainStateWatcher& watcher, ModulationUiState* modulation);

    /** Removes the watches. */
    ~MatrixCellComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Opens the mode menu, or gm-10's unison popup, for the keyboard's inward move. */
    void openSecondary();

private:
    std::unique_ptr<TextLabelDraggableComponent> amount;
    std::unique_ptr<ButtonTextComponent> secondary;
};
```

- [x] Bind `amount` through `ApvtsEditableParameter` to `MixConfigs::modAmountID` or `sendLevelID`, wiring `Modulatable` to the mixer target, with a zero detent.
- [x] Build the mode menu on the `mix_cell_mode` entry, ordered PM, FM, AM, RM.
- [x] Show modulation cells read-only with a dimmed "--" until gm-9 enables AM and RM and gm-11 enables PM and FM.
- [x] Show the output cell's count box as "x1", read-only until gm-10.

## Chapter 2: Grid and tab

```cpp
// src/Mix/UI/MixMatrixComponent.h
/** Rows M1 to M8 over sixteen columns, read as one grid. Message thread. */
class MixMatrixComponent final : public BaseComponent
{
public:
    /** Every reference must outlive this. */
    MixMatrixComponent(ConfigKeys::MixMatrixType key, ParameterRegistry& registry, DomainStateRegistry& domainState,
                       DomainStateWatcher& watcher, ModulationUiState* modulation);

    /** Glows row `slot` for a second, for wayfinding from a slot click. */
    void glowRow(int slot);

    /** Row by row, left to right, so arrows walk the grid. */
    [[nodiscard]] std::vector<Navigable*> getNavigationChildren() override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

private:
    std::array<std::array<std::unique_ptr<MatrixCellComponent>, Constants::matrixSlotCount + Constants::outputBusCount>,
               Constants::matrixSlotCount> cells;
};

// src/Mix/UI/MixTabComponent.h
/** The Mix tab: the matrix over the channel strips, at one authored height. */
class MixTabComponent final : public BaseComponent
{
public:
    MixTabComponent(ConfigKeys::MixTabType key, ParameterRegistry& registry, DomainStateRegistry& domainState,
                    DomainStateWatcher& watcher, ModulationUiState* modulation);

    [[nodiscard]] MixMatrixComponent& getMatrix() noexcept { return *matrix; }
    void resized() override;

private:
    std::unique_ptr<MixMatrixComponent> matrix;
};
```

- [x] Put `MixTabComponent` in a `ViewportVerticalComponent` on `mixPanel`, deleting the placeholder text.
- [x] Wire `RoutingStripComponent::onSlotClicked` to select the tab and call `glowRow()`.
- [x] Use the inward and outward keyboard pattern of §6.2 M7.
- [x] Add the "Mix" folder's cells to the Mod Matrix target menu.

## Chapter 3: Close

Screens are verified by eye: not testable.

- [x] Add manual entries with `ManualAnchors`, keeping PM and FM's prose in L1 per MAN8, and run `ManualCoverageTests`.
- [x] Add the `MixTab` screenshot key and record it in `docs/conventions.md` testing rule 3.
- [x] Run `LayoutLintTests` and every unit test, run the screenshot suite once with the new key approved, and check the images against the design standard.
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py` and `check_doc_links.py`, and commit `feat(mix): the matrix on the Mix tab`.
