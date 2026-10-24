# Mod Matrix 4 — assignment blocks and the analyzer

Fourth of five sequenced Mod Matrix plans (mm-1 → mm-2 → mm-3 → mm-4 → mm-5); this one is **finished**.

## Status

- **Last completed:** chapter 2; this plan is finished.
- **Next:** mm-5 is active.
- **Drift:** `new_file.py --type component` is an interactive config interview, so the pairs are made with `--type cpp` and rewritten.

## Settled decisions

- A block mirrors the popup's modulator row as its own vertical layout: type-accent name that focuses the modulator, depth with the %/native switch, polarity and delete (developer, 2026-10-24).
- A block is its own class rather than a reused `ModulationRowComponent`, because §4.4 I8 keeps the three presentations separate implementations.
- A block's depth adapter addresses the assignment index the strip order handed it, and the tab rebuilds whenever an index moves.
- The analyzer draws the parameter's range max at the top, a base line at `baseNormalised()` and a live line at `publishedNormalised()`, the same value the on-control arc reads (developer, 2026-10-24).

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Matrix/ModMatrixBlockComponent.h/.cpp` | new |
| `src/Modulation/Matrix/ModMatrixAnalyzerComponent.h/.cpp` | new |
| `src/Modulation/Matrix/ModMatrixStripComponent.h/.cpp` | holds and lays out its blocks and analyzer |
| `src/Manual/ManualAnchors.h/.cpp`, `res/manual/mod-matrix.md` | the analyzer's anchor and entry |
| `docs/structure.md` | two new lines |
| `docs/human-documentation/src/Modulation/Matrix/...` | new mirrors and a history line (write-only) |

---

## 1. Assignment blocks

The strip's body lists one block per assignment, in bar order.

- [x] `python scripts/new_file.py --name ModMatrixBlockComponent --type component --dest src/Modulation/Matrix`, then replace the template's class with:
  ```cpp
  #include "Core/Parameters/DomainStateEditableParameter.h"
  #include "Graphics/Components/BaseComponent.h"
  #include "Graphics/Components/General/TextLabelStaticComponent.h"
  #include "Graphics/Components/Interactive/ButtonIconComponent.h"
  #include "Graphics/Components/Interactive/ButtonTextComponent.h"
  #include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
  #include "Graphics/Configs/Components/ModulationRowConfig.h"
  #include "Modulation/Matrix/ModMatrixConfig.h"
  #include "Modulation/ModulationTargets.h"
  #include "Modulation/ModulationUiState.h"

  /**
      One assignment inside a Mod Matrix strip: its modulator's name on top, and its depth, polarity and delete beneath.

      Addresses its assignment by (source, target) for every write, and by the index it was built with only for the
      depth adapter, which the tab replaces whenever that index moves.

      Threading: message thread only.

      Ownership & lifetime: owned by its strip; holds the configs and the state by reference, all of which outlive it,
      and unwatches in its destructor.
  */
  class ModMatrixBlockComponent final : public BaseComponent
  {
  public:
      /** Builds the block for the assignment at `assignmentIndex`, from `source` onto `target`; a navigation level titled with the modulator's name. */
      ModMatrixBlockComponent(const ModMatrixConfig& config, ModulationUiState& state,
                              ModulationSourceId source, ModTarget target, int assignmentIndex);

      /** Drops this block's watch, which the watcher holds as a bare owner pointer. */
      ~ModMatrixBlockComponent() override;

      /** Which modulator this block edits. */
      [[nodiscard]] ModulationSourceId getSource() const noexcept { return source; }

      /** Draws the type-accent strip down the left edge. */
      void paint(juce::Graphics& g) override;

      /** Lays the name across the top half and the depth, polarity and delete across the bottom half. */
      void resized() override;

      /** Focuses this block's modulator on the accent strip, and switches the depth's reading anywhere else on the block's own background. */
      void mouseDown(const juce::MouseEvent& event) override;

      /** The popup row's padding key, which insets the controls from the block's edges. */
      [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return rowConfig.getPaddingKey(); }

  private:
      /** Re-reads the polarity into its toggle and repaints. What the watch fires. */
      void reloadFromState();

      /** The strip down the left edge, in this block's coordinates. */
      [[nodiscard]] juce::Rectangle<int> getAccentBounds() const;

      /** What the depth field prints, as a percentage or in the target's own units. */
      [[nodiscard]] juce::String depthText(float depth) const;

      const ModMatrixConfig& config;
      const ModulationRowConfig& rowConfig;
      ModulationUiState& state;

      ModulationSourceId source;
      ModTarget target;

      // Declared before the field that borrows it.
      std::unique_ptr<DomainStateEditableParameter> depthEditable;

      std::unique_ptr<TextLabelStaticComponent> sourceName;
      std::unique_ptr<TextLabelDraggableComponent> depthField;
      std::unique_ptr<ButtonTextComponent> bipolarToggle;
      std::unique_ptr<ButtonIconComponent> removeButton;

      // Per block, so two modulators on one parameter can be read one in percent and one in semitones.
      bool showNativeDepth = false;

      JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixBlockComponent)
  };
  ```
- [x] The constructor follows `ModulationRowComponent`'s, with these differences:
  - `rowConfig` = `ConfigFactory::getInstance().getModulationRowConfig(config.getBlockRowKey())`.
  - `setNavigationRole(Role::Level)`, `setTitle(sourceName text)`, `ManualAnchor::set(*this, ManualAnchors::modulationRow)`, and the three controls keep the row's anchors (`modulationRowDepth`, `modulationRowBipolar`, `modulationRowRemove`), since the controls and their manual entries are the same.
  - The depth adapter takes `assignmentIndex` rather than calling `findAssignment()`.
  - Removal calls `state.getRouter().removeAssignment(state.getRouter().findAssignment(source, target))` when that index is non-negative, so mm-1's pruning and mm-2's cascade apply.
  - The watch is on the assignment entry at divisor 4, as the row's is.
- [x] `resized()`: inside `getContentBounds()`, take `rowConfig.getAccentWidth()` off the left as the row does, split the rest into top and bottom halves; the top half holds `sourceName`; the bottom half gives `removeButton` its right `getRemoveWidth()`, `bipolarToggle` the next `getBipolarWidth()`, and `depthField` the rest, each through a one-element `layoutRow()`.
- [x] `paint()`, `mouseDown()`, `reloadFromState()`, `getAccentBounds()` and `depthText()` are the row's, unchanged.
- [x] `ModMatrixStripComponent`:
  - Header gains `#include "Modulation/Matrix/ModMatrixBlockComponent.h"` and the member `std::vector<std::unique_ptr<ModMatrixBlockComponent>> blocks;` after `blockList`.
  - The constructor builds one block per `strip.assignmentIndices` entry, passing `router.getAssignment(index).source`, `target` and `index`, and adds each to `blockList`.
  - `resized()` ends with `body->layOutContent((int) blocks.size() * config.getBlockHeight());` and stacks block `i` at `(0, i * blockHeight, blockList->getWidth(), blockHeight)`.
- [x] Not testable: layout and drawing (testing rule 2); the row's logic it mirrors is covered by `ParameterPopupModulationTests`.
- [x] Docs:
  - `docs/structure.md`: a `ModMatrixBlockComponent` line under `Matrix/`.
  - Mirror `docs/human-documentation/src/Modulation/Matrix/ModMatrixBlockComponent.md` with `## Design reasoning` bullets "Mirrors the parameter popup's modulator row, the developer's choice over a minimal block or one with an enable toggle.", "Its own class rather than the row reused, because the tab, the arc and the popup are separate implementations over one model (§4.4 I8).", and a `## Source files` list.
- [x] Run `python scripts/run_unit_tests.py`, `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): assignment blocks in the Mod Matrix strip`.

## 2. The analyzer

A thin column beside the blocks shows where the parameter sits and where its modulation has it right now.

- [x] `python scripts/new_file.py --name ModMatrixAnalyzerComponent --type component --dest src/Modulation/Matrix`, then replace the template's class with:
  ```cpp
  #include "Graphics/Components/BaseComponent.h"
  #include "Modulation/Matrix/ModMatrixConfig.h"
  #include "Modulation/ModulationTargets.h"
  #include "Modulation/ModulationUiState.h"

  /**
      A strip's live meter: the target's range with its maximum at the top, a line where the user left it and a line
      where its modulation has it now.

      Reads the router's published value, the same number the on-control arc reads, so the two never disagree; on a
      chord that is the last-triggered voice's value.

      Threading: message thread only.

      Ownership & lifetime: owned by its strip; holds the config and the state by reference, both of which outlive it,
      and drops its tick in its destructor.
  */
  class ModMatrixAnalyzerComponent final : public BaseComponent
  {
  public:
      /** Starts following `target` on every watcher tick. */
      ModMatrixAnalyzerComponent(const ModMatrixConfig& config, ModulationUiState& state, ModTarget target);

      /** Drops this analyzer's tick. */
      ~ModMatrixAnalyzerComponent() override;

      /** Fills the background, then draws the base line and the live line across the full width. */
      void paint(juce::Graphics& g) override;

  private:
      /** Repaints only when the base or the live value moved since the last tick. What the tick fires. */
      void refreshFromRouter();

      /** The y of `normalised` in this component, 1 at the top and 0 at the bottom. */
      [[nodiscard]] float yFor(float normalised) const noexcept;

      const ModMatrixConfig& config;
      ModulationUiState& state;
      ModTarget target;

      // The values the last paint showed; negative until the first tick, so it always paints once.
      float lastBase = -1.0f;
      float lastLive = -1.0f;

      JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixAnalyzerComponent)
  };
  ```
- [x] The constructor: `ManualAnchor::set(*this, ManualAnchors::modMatrixStripAnalyzer)`, `setInterceptsMouseClicks(false, false)`, and `state.getWatcher().watchTick(this, 1, [this] { refreshFromRouter(); })`; the role stays Transparent, since it holds nothing to select.
- [x] `refreshFromRouter()` reads `router.baseNormalised(target)` and `router.publishedNormalised(target)`, stores them, and repaints when either differs from the stored pair.
- [x] `yFor()` is `(float) getHeight() * (1.0f - juce::jlimit(0.0f, 1.0f, normalised))`.
- [x] `paint()`: fill the bounds in `analyzerBackgroundKey`'s base colour; draw a horizontal line at `yFor(lastBase)` in `analyzerBaseKey`'s and one at `yFor(lastLive)` in `analyzerLiveKey`'s, each `analyzerLineWidth` thick across the full width, the live line last so it sits on top.
- [x] `ModMatrixStripComponent`: include the header; member `std::unique_ptr<ModMatrixAnalyzerComponent> analyzer;` after `blocks`; built in the constructor with `target` and added visible; `resized()` sets its bounds to `getAnalyzerBounds()`.
- [x] `ManualAnchors.h` gains `inline const juce::String modMatrixStripAnalyzer { "modMatrixStrip.analyzer" };` after `modMatrixStripAmount`, and `all()` lists it after `modMatrixStripAmount`.
- [x] `res/manual/mod-matrix.md` gains, after the Amount entry, `## Analyzer {#modMatrixStrip.analyzer}` — Beginner "Shows where this control is set and, in white, where its modulators have it right now." Advanced placeholder. Expert "With several notes held it follows the most recent one, exactly like the white mark on the control itself."
- [x] Not testable: drawing (testing rule 2).
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Docs:
  - `docs/structure.md`: a `ModMatrixAnalyzerComponent` line under `Matrix/`.
  - Mirror `docs/human-documentation/src/Modulation/Matrix/ModMatrixAnalyzerComponent.md` with `## Design reasoning` bullets "Reads the same published value as the on-control arc, the developer's choice over per-voice ticks or a min–max band.", "Maximum at the top, so modulation reads as up and down (§4.4).", and a `## Source files` list.
  - History line in the `ModMatrixStripComponent.md` mirror: "2026-10-24: the strip holds its assignment blocks and the analyzer."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Run `python scripts/run_screenshot_tests.py` once; none of the four keys shows the Assign tab, so all are expected to pass.
- [x] Commit `feat(modulation): the Mod Matrix analyzer`; set this plan's Status to finished and mm-5's to active.
