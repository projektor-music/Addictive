# Mod Matrix 3 — the Assign tab and its strips

Third of five sequenced Mod Matrix plans (mm-1 → mm-2 → mm-3 → mm-4 → mm-5); this one is **finished**.

## Status

- **Last completed:** chapter 3; this plan is finished.
- **Next:** mm-4 is active.
- **Drift:** none; validated against `30a80d1` plus mm-1 and mm-2 as written.

## Settled decisions

- Strips sit in one fixed-width, full-height row that scrolls sideways, under a type-coloured label per modulator group (developer, 2026-10-24).
- A strip's header holds its name, the bypass and close-all; its footer holds the amount alone.
- Close-all confirms through `ConfirmPopupComponent`, and a bypassed strip draws dimmed.
- A strip's name is a label only, with no jump to its control (developer, 2026-10-24).
- The footer amount is wired for modulation onto the strip's amount target, except on an amount strip, whose amount is a plain value.
- A strip whose target has no strip element, which only an older preset produces, shows no amount field.
- The tab and each strip are keyboard levels, and the tab has its own manual section.
- An empty tab shows one line of text.
- The whole tab is one config family, `ModMatrix`, and its widgets reuse the popup row's, the effect face's and the confirm popup's keys where the role is the same.
- This set adds no screenshot key, since a fifth needs the developer's approval; the Assign tab is checked by eye.
- The tab is rebuilt whenever `orderedStrips()` answers differently, and value edits never rebuild it.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Matrix/ModMatrixConfig.h` | new |
| `src/Modulation/Matrix/ModMatrixStripComponent.h/.cpp` | new |
| `src/Modulation/Matrix/ModMatrixComponent.h/.cpp` | new |
| `src/Graphics/Configs/ConfigKeys.h` | `ModMatrixType`, two viewport keys, four label keys, ten colour keys |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | the family's map, getter, setter and values |
| `src/Graphics/Configs/ConfigRegistry.cpp` | `addFamily("ModMatrix", ...)` |
| `src/Manual/ManualAnchors.h/.cpp` | five anchors (chapter 2) |
| `res/manual/mod-matrix.md`, `res/manual/contents.md`, `res/manual/header.md` | new section, contents entry, Assign entry rewritten |
| `src/PluginEditor.h/.cpp` | builds, parents and lays out the tab |
| `docs/structure.md`, `docs/glossary.md` | `Matrix/` folder; "Mod Matrix strip" term |
| `docs/human-documentation/src/Modulation/Matrix/...` | new mirrors (write-only) |

---

## 1. The ModMatrix config family

One config carries every key and dimension the tab and its strips use.

- [x] Create `src/Modulation/Matrix/ModMatrixConfig.h` (header only, written by hand, `#pragma once`, includes `<optional>`, `"Graphics/Configs/ConfigKeys.h"`, `"Core/Reflection/FieldTable.h"`):
  ```cpp
  /**
      Style and layout data for the Mod Matrix tab: its scrolling row, its group labels, its strips and their blocks.

      One config for the whole tab, because the strip, block and analyzer exist only inside it.
      The block's child keys and its accent, depth, bipolar and remove widths come from `blockRowKey`'s ModulationRowConfig,
      since a block is the popup row's controls stacked in two lines.
  */
  class ModMatrixConfig
  {
  public:
      ModMatrixConfig(ConfigKeys::ViewportHorizontalType viewportKey,
                      ConfigKeys::ViewportVerticalType bodyViewportKey,
                      ConfigKeys::TextLabelStaticType groupLabelKey,
                      ConfigKeys::TextLabelStaticType emptyLabelKey,
                      ConfigKeys::StateColorType stripBackgroundKey,
                      ConfigKeys::StateColorType stripOutlineKey,
                      ConfigKeys::StateColorType headerBackgroundKey,
                      ConfigKeys::TextLabelStaticType stripNameKey,
                      ConfigKeys::ButtonTextType bypassKey,
                      ConfigKeys::ButtonIconType closeAllKey,
                      ConfigKeys::TextLabelStaticType amountLabelKey,
                      ConfigKeys::TextLabelDraggableType amountFieldKey,
                      ConfigKeys::ModulationRowType blockRowKey,
                      ConfigKeys::StateColorType analyzerBackgroundKey,
                      ConfigKeys::StateColorType analyzerBaseKey,
                      ConfigKeys::StateColorType analyzerLiveKey,
                      int contentInset, int stripWidth, int stripGap, int groupGap,
                      int groupLabelHeight, int groupAccentHeight,
                      int headerHeight, int footerHeight, int amountFieldWidth,
                      int analyzerWidth, int analyzerGap, float analyzerLineWidth,
                      int blockHeight, float outlineWidth, float bypassedAlpha);

      // One getter per field, named get<Field>() and returning it by value, e.g.
      [[nodiscard]] ConfigKeys::ViewportHorizontalType getViewportKey() const { return viewportKey; }
      [[nodiscard]] int getStripWidth() const { return stripWidth; }
      [[nodiscard]] float getBypassedAlpha() const { return bypassedAlpha; }

      bool operator==(const ModMatrixConfig&) const = default;

      /** Every field of this config by name, for the console, skins and the validator. */
      [[nodiscard]] static const FieldTable<ModMatrixConfig>& describeFields();

  private:
      // The 31 constructor parameters as members of the same names and types, in the same order.
  };
  ```
  - The constructor is defined inline and initialises every member from its parameter of the same name.
  - `describeFields()` lists every member as `Fields::member("<name>", &ModMatrixConfig::<name>)`; every `int` takes `FieldBounds::nonNegative()`, `analyzerLineWidth` and `outlineWidth` take `FieldBounds { 0.0, 10.0 }`, and `bypassedAlpha` takes `FieldBounds { 0.0, 1.0 }`.
  - Each constructor parameter carries an `@param` line saying what it is, in the shape `ModulationRowConfig`'s use.
- [x] `ConfigKeys.h`:
  - After `enum ModulationBarType { ... };`: `enum ModMatrixType { ModMatrix // The Assign tab's Mod Matrix: its strip row, strips, blocks and analyzers };`.
  - `ViewportHorizontalType` gains `ModMatrixViewportHorizontal, // The Mod Matrix tab's sideways-scrolling strip row`.
  - `ViewportVerticalType` gains `ModMatrixBodyViewport, // A Mod Matrix strip's scrolling list of assignment blocks`.
  - `TextLabelStaticType` gains `ModMatrixTextLabelStatic_Group`, `ModMatrixTextLabelStatic_Empty`, `ModMatrixTextLabelStatic_Name`, `ModMatrixTextLabelStatic_Amount`, each with a trailing comment naming what it labels.
  - `StateColorType` gains `ModMatrixStrip_Background`, `ModMatrixStrip_Outline`, `ModMatrixStrip_HeaderBackground`, `ModMatrixTextLabelStatic_Group_Text`, `ModMatrixTextLabelStatic_Empty_Text`, `ModMatrixTextLabelStatic_Name_Text`, `ModMatrixTextLabelStatic_Amount_Text`, `ModMatrixAnalyzer_Background`, `ModMatrixAnalyzer_Base`, `ModMatrixAnalyzer_Live`, each with a trailing comment.
- [x] `ConfigFactory.h`: include `"Modulation/Matrix/ModMatrixConfig.h"` after `ModulationChipConfig.h`; `getModMatrixConfig(ConfigKeys::ModMatrixType)` and `setModMatrixConfig(ConfigKeys::ModMatrixType, const ModMatrixConfig&)` beside the ModulationBar pair, with the same doc lines; `std::map<ConfigKeys::ModMatrixType, ModMatrixConfig> modMatrixConfigs;` after `modulationBarConfigs`.
- [x] `ConfigFactory.cpp`: the getter and setter in the ModulationBar pair's shape; the values:
  - colours: `ModMatrixStrip_Background` → `Background_2`, `ModMatrixStrip_Outline` → `Foreground_2`, `ModMatrixStrip_HeaderBackground` → `Background_3`, `ModMatrixTextLabelStatic_Group_Text` → `Text_main`, `ModMatrixTextLabelStatic_Empty_Text` → `Text_alt`, `ModMatrixTextLabelStatic_Name_Text` → `Text_header`, `ModMatrixTextLabelStatic_Amount_Text` → `Text_main`, `ModMatrixAnalyzer_Background` → `Background_1`, `ModMatrixAnalyzer_Base` → `Foreground_3`, `ModMatrixAnalyzer_Live` → `White`.
  - labels, `FontManager::Main`, not italic: Group 11 `centredLeft`, Empty 13 `centred`, Name 12 `centredLeft`, Amount 11 `centredLeft`.
  - viewports: `ModMatrixViewportHorizontal` → `ViewportHorizontalConfig(150.0f)`, `ModMatrixBodyViewport` → `ViewportVerticalConfig(150.0f)`.
  - the family, with the comment "Feel values: a strip is wide enough for a block's depth field and the analyzer, and the gaps read groups apart.":
    ```cpp
    modMatrixConfigs.emplace(ModMatrix,
        ModMatrixConfig(ModMatrixViewportHorizontal, ModMatrixBodyViewport,
                        ModMatrixTextLabelStatic_Group, ModMatrixTextLabelStatic_Empty,
                        ModMatrixStrip_Background, ModMatrixStrip_Outline, ModMatrixStrip_HeaderBackground,
                        ModMatrixTextLabelStatic_Name, EffectFaceBypassButton, ModulationRowButtonIcon,
                        ModMatrixTextLabelStatic_Amount, ModulationRowTextLabelDraggable, ModulationRow,
                        ModMatrixAnalyzer_Background, ModMatrixAnalyzer_Base, ModMatrixAnalyzer_Live,
                        8, 150, 6, 16, 16, 2, 20, 24, 56, 10, 4, 2.0f, 46, 1.0f, 0.45f));
    ```
- [x] `ConfigRegistry.cpp`: `addFamily("ModMatrix", &ConfigFactory::getModMatrixConfig, &ConfigFactory::setModMatrixConfig);` after the ModulationRow line.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigRegistry` and `--filter ConfigFactory`.
- [x] Docs: mirror `docs/human-documentation/src/Modulation/Matrix/ModMatrixConfig.md` with a `# ModMatrixConfig` title, a `## Design reasoning` bullet "One config for the whole tab; a block's widgets use the parameter popup row's keys.", and a `## Source files` list linking `src/Modulation/Matrix/ModMatrixConfig.h` in the shape other mirrors use; plus `docs/human-documentation/src/Modulation/Matrix/_module.md` with `# Modulation/Matrix` and "The Assign tab's Mod Matrix: one strip per modulated parameter."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): Mod Matrix config family`.

## 2. The strip

One strip shows one modulated target: its header, an empty body that mm-4 fills, and its footer amount.

- [x] `python scripts/new_file.py --name ModMatrixStripComponent --type component --dest src/Modulation/Matrix`, then replace the template's class with:
  ```cpp
  #include "Core/Parameters/DomainStateEditableParameter.h"
  #include "Graphics/Components/BaseComponent.h"
  #include "Graphics/Components/General/TextLabelStaticComponent.h"
  #include "Graphics/Components/Interactive/ButtonIconComponent.h"
  #include "Graphics/Components/Interactive/ButtonTextComponent.h"
  #include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
  #include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
  #include "Graphics/Units/ConfirmPopupComponent.h"
  #include "Modulation/Matrix/ModMatrixConfig.h"
  #include "Modulation/ModulationRouter.h"
  #include "Modulation/ModulationUiState.h"

  /**
      One modulated target's strip: its name, bypass and close-all on top, its assignment blocks in a scrolling body,
      the live analyzer beside them, and the amount scaling all of them in the footer.

      Threading: message thread only.

      Ownership & lifetime: owned by ModMatrixComponent and rebuilt whenever the strip order changes, so it holds
      its strip element and assignment indices only for its own short life. Holds the config and the state by
      reference; both outlive it. Unwatches in its destructor.
  */
  class ModMatrixStripComponent final : public BaseComponent
  {
  public:
      /** Builds the strip for `strip`, a navigation level titled with its target's name. */
      ModMatrixStripComponent(const ModMatrixConfig& config, ModulationUiState& state,
                              const ModulationRouter::OrderedStrip& strip);

      /** Drops this strip's watch, which the watcher holds as a bare owner pointer. */
      ~ModMatrixStripComponent() override;

      /** Which value this strip belongs to. */
      [[nodiscard]] ModTarget getTarget() const noexcept { return target; }

      /** Fills the strip, its header band and its outline. */
      void paint(juce::Graphics& g) override;

      /** Lays the header, the body, the analyzer column and the footer out. */
      void resized() override;

  private:
      /** Re-reads the bypass into its toggle and the strip's opacity. What the watch fires. */
      void reloadFromState();

      /** Raises the close-all confirmation over the window. */
      void beginCloseAll();

      /** The column the analyzer occupies, in this strip's coordinates; mm-4 places the analyzer in it. */
      [[nodiscard]] juce::Rectangle<int> getAnalyzerBounds() const;

      const ModMatrixConfig& config;
      ModulationUiState& state;
      ModTarget target;

      std::unique_ptr<TextLabelStaticComponent> nameLabel;
      std::unique_ptr<ButtonTextComponent> bypassToggle;
      std::unique_ptr<ButtonIconComponent> closeAllButton;

      std::unique_ptr<ViewportVerticalComponent> body;
      std::unique_ptr<juce::Component> blockList;

      std::unique_ptr<TextLabelStaticComponent> amountLabel;

      // Declared before the field that borrows it; null when the target has no strip element.
      std::unique_ptr<DomainStateEditableParameter> amountEditable;
      std::unique_ptr<TextLabelDraggableComponent> amountField;

      // Kept until the next raise or this strip's destruction, because its own button's click is on the stack when it is answered.
      std::unique_ptr<ConfirmPopupComponent> closeAllConfirm;

      JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixStripComponent)
  };
  ```
- [x] The constructor:
  - `setNavigationRole(Role::Level)`, `setTitle(router.targetName(target))`, `ManualAnchor::set(*this, ManualAnchors::modMatrixStrip)`.
  - `nameLabel` = `TextLabelStaticComponent(config.getStripNameKey(), router.targetName(target))`, not taking clicks.
  - `bypassToggle` = `ButtonTextComponent(config.getBypassKey(), juce::String::charToString(iconPower).toStdString())`, with `iconPower = 0xE3DA` in the anonymous namespace, title "Bypass", anchor `modMatrixStripBypass`, `onToggle = [this](bool on) { state.getRouter().setStripBypassed(target, on); }`.
  - `closeAllButton` = `ButtonIconComponent(config.getCloseAllKey(), juce::String::charToString(iconCross))`, with `iconCross = 0x0058`, title "Remove All", anchor `modMatrixStripCloseAll`, `onClick = [this] { beginCloseAll(); }`.
  - `body` = `ViewportVerticalComponent(config.getBodyViewportKey())`, then `body->setViewedComponent(blockList.get(), false)`, `blockList` being a plain `juce::Component`.
  - `amountLabel` = `TextLabelStaticComponent(config.getAmountLabelKey(), "Amount")`.
  - When `strip.stripElement >= 0`: `amountEditable` over `(domainState, state.getWatcher(), domainState.resolve(DomainStateConfigs::modStripID), strip.stripElement, "Amount", ParameterFormats::Unit::Normalised, 0, DomainStateConfigs::modStripAmountLane)`, `setDisplayRange({ 0.0f, 1.0f })`, a formatter printing `juce::String(plain * 100.0f, 0) + " %"`; `amountField` = `TextLabelDraggableComponent(config.getAmountFieldKey(), *amountEditable)`, anchor `modMatrixStripAmount`; and, when `! ModulationTargets::isAmountTarget(target)`, `amountField->wireModulation(state, ModulationTargets::amountTargetFor(target))`.
  - The domain-state registry comes from `state.getRouter().getDomainStateRegistry()`.
  - Every child is added visible; `state.getWatcher().watch(this, domainState.resolve(DomainStateConfigs::modStripID), 4, [this] { reloadFromState(); })`; then `reloadFromState()`.
  - The `.cpp` includes `"Core/Parameters/DomainStateConfigs.h"`, `"Core/Parameters/ParameterFormats.h"`, `"Graphics/Configs/ConfigFactory.h"`, `"Manual/ManualAnchor.h"` and `"Manual/ManualAnchors.h"`.
- [x] The destructor calls `state.getWatcher().unwatchAll(this)`.
- [x] `reloadFromState()`: `bypassToggle->setToggleState(router.getStrip(target).bypassed, juce::dontSendNotification)` and `setAlpha(bypassed ? config.getBypassedAlpha() : 1.0f)`.
- [x] `beginCloseAll()` in `PresetBrowserComponent::beginDeleteConfirm()`'s shape: `ConfirmPopupComponent(ConfigKeys::ConfirmPopup, "Remove every modulator from \"" + name + "\"?", "Remove All")`; `onConfirm = [this] { state.getRouter().removeAllAssignmentsOn(target); }`; `onCancel` empty; `if (! closeAllConfirm->showOver(*this)) closeAllConfirm.reset();`.
  - The strip is destroyed on the next watch tick after a confirm, never inside the callback, because the tab rebuilds from its own watch.
- [x] `paint()`: fill `getLocalBounds()` with `stripBackgroundKey`'s base colour, fill the top `headerHeight` with `headerBackgroundKey`'s, then `drawRect` the bounds in `stripOutlineKey`'s at `outlineWidth`.
- [x] `resized()`, inside `getLocalBounds().reduced((int) config.getOutlineWidth())`:
  - header = top `headerHeight`: `closeAllButton` takes `header.removeFromRight(headerHeight)`, `bypassToggle` the next `removeFromRight(headerHeight)`, `nameLabel` the rest.
  - footer = bottom `footerHeight`: `amountField` (when built) takes `footer.removeFromRight(amountFieldWidth)`, `amountLabel` the rest.
  - Each of those five areas is handed to its one child through a one-element `std::vector<LayoutParticipant*>` and `layoutRow()`, as `ModulationRowComponent::resized()` does.
  - the analyzer column is `getAnalyzerBounds()`: the remaining area's right `analyzerWidth`, and `analyzerGap` more is taken off before the body.
  - `body->setBounds(remaining)` and `body->layOutContent(0)`.
- [x] `ManualAnchors.h`, after `modulationRowRemove`:
  ```cpp
  inline const juce::String modMatrix { "modMatrix" };
  inline const juce::String modMatrixStrip { "modMatrixStrip" };
  inline const juce::String modMatrixStripBypass { "modMatrixStrip.bypass" };
  inline const juce::String modMatrixStripCloseAll { "modMatrixStrip.closeAll" };
  inline const juce::String modMatrixStripAmount { "modMatrixStrip.amount" };
  ```
  - The same five in `ManualAnchors::all()` after `modulationRowRemove`.
- [x] `res/manual/mod-matrix.md`, every entry with all three bands and Advanced as `*Advanced notes are still to be written.*`:
  - `# Mod Matrix {#modMatrix}` — Beginner "The Assign tab lists every control a modulator moves, one strip per control, grouped under the first modulator that drives it." Expert "Use it to see at a glance everything that moves, and to scale or silence one control's whole modulation without touching each modulator."
  - `## Strip {#modMatrixStrip}` — Beginner "One modulated control: its name, every modulator on it, and how much they move it together." Expert "Each block below the name is one modulator on this control; edit its depth here exactly as in the control's own popup."
  - `## Bypass {#modMatrixStrip.bypass}` — Beginner "Silences every modulator on this control at once, without removing them." Expert "Bypass is the quickest A/B: the control returns to its own value and every assignment keeps its depth for when you switch back."
  - `## Remove All {#modMatrixStrip.closeAll}` — Beginner "Removes every modulator from this control, after asking first." Expert "Removing the last modulator also removes anything that was modulating this control's amount."
  - `## Amount {#modMatrixStrip.amount}` — Beginner "Scales every modulator on this control together, from none to their full depth." Expert "The amount is itself a modulation target: arm a modulator and drag the amount to make one modulator fade another's effect in and out."
- [x] `res/manual/contents.md`: `    - mod-matrix.md` after `    - mod-wheel.md`.
- [x] `res/manual/header.md`, `## Assign {#header.tabAssign}`: Beginner becomes "Shows the Assign tab, where every modulated control has a strip listing its modulators."; Expert becomes "Open it to review, scale and silence modulation per control rather than per modulator."
- [x] Not testable: everything here is layout and drawing (testing rule 2), and its logic is the router's, tested in mm-1 and mm-2.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage`.
- [x] Docs: mirror `docs/human-documentation/src/Modulation/Matrix/ModMatrixStripComponent.md` with a `# ModMatrixStripComponent` title, `## Design reasoning` bullets "One strip per modulated parameter, because every assignment gesture starts from a parameter (§4.4 I7).", "Close-all confirms, because it is destructive and the developer settled every destructive action on the confirm popup.", "The name does not navigate to its control, by the developer's choice over jump-and-glow.", and a `## Source files` list.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): the Mod Matrix strip`.

## 3. The tab

The Assign tab hosts the strip row, rebuilt from the router's order.

- [x] `python scripts/new_file.py --name ModMatrixComponent --type component --dest src/Modulation/Matrix`, then replace the template's class with:
  ```cpp
  #include "Graphics/Components/BaseComponent.h"
  #include "Graphics/Components/General/TextLabelStaticComponent.h"
  #include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
  #include "Graphics/Configs/ConfigKeys.h"
  #include "Modulation/Matrix/ModMatrixConfig.h"
  #include "Modulation/Matrix/ModMatrixStripComponent.h"
  #include "Modulation/ModulationRouter.h"
  #include "Modulation/ModulationUiState.h"

  /**
      The Assign tab: every modulated parameter as a strip, grouped by its earliest modulator in bar order, in one
      sideways-scrolling row.

      Rebuilt from ModulationRouter::orderedStrips() whenever that answer changes, which covers an assignment or a
      strip appearing, disappearing or moving; a value edit changes no index, so it rebuilds nothing.

      Threading: message thread only.

      Ownership & lifetime: owned by the editor; holds the state by reference and must not outlive it. Unwatches in
      its destructor.
  */
  class ModMatrixComponent final : public BaseComponent
  {
  public:
      /** Resolves `key`'s config and builds the strips for the current assignments; a navigation level titled "Mod Matrix". */
      ModMatrixComponent(ConfigKeys::ModMatrixType key, ModulationUiState& state);

      /** Drops this tab's watches. */
      ~ModMatrixComponent() override;

      /** Gives the viewport the whole tab and lays the strip row out. */
      void resized() override;

  private:
      class Content;

      /** One modulator group's horizontal extent in the content, for its label and accent band. */
      struct GroupSpan
      {
          ModulationSourceId source = ModulationSourceId::None;
          int x = 0;
          int width = 0;
      };

      /** Recomputes the strip order and rebuilds when it moved. What both watches fire. */
      void refreshFromState();

      /** Replaces every strip and group label from `model`. */
      void rebuildStrips();

      /** Places the group labels and strips and sizes the content to them. */
      void layoutContent();

      const ModMatrixConfig& config;
      ModulationUiState& state;

      std::vector<ModulationRouter::OrderedStrip> model;
      std::vector<GroupSpan> groupSpans;

      std::unique_ptr<ViewportHorizontalComponent> viewport;
      std::unique_ptr<Content> content;
      std::unique_ptr<TextLabelStaticComponent> emptyLabel;

      std::vector<std::unique_ptr<TextLabelStaticComponent>> groupLabels;
      std::vector<std::unique_ptr<ModMatrixStripComponent>> strips;

      JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixComponent)
  };
  ```
- [x] `ModMatrixComponent.cpp` defines the nested class first:
  ```cpp
  /** The viewed row: owns nothing, and paints each group's accent band under its label. */
  class ModMatrixComponent::Content final : public BaseComponent
  {
  public:
      explicit Content(ModMatrixComponent& ownerToDraw) : owner(ownerToDraw) {}

      void paint(juce::Graphics& g) override
      {
          for (const auto& span : owner.groupSpans)
          {
              g.setColour(owner.state.getAccent(span.source));
              g.fillRect(span.x, owner.config.getContentInset() + owner.config.getGroupLabelHeight(),
                         span.width, owner.config.getGroupAccentHeight());
          }
      }

  private:
      ModMatrixComponent& owner;
  };
  ```
- [x] The constructor: `setNavigationRole(Role::Level)`, `setTitle("Mod Matrix")`, `ManualAnchor::set(*this, ManualAnchors::modMatrix)`; the viewport over `content` (not owned), `viewport->setScrollBarsShown(false, true)`; `emptyLabel` = `TextLabelStaticComponent(config.getEmptyLabelKey(), "Nothing is modulated yet: arm a modulator in the bar, then drag a control.")`, not taking clicks; two watches on `state.getRouter().getDomainStateRegistry()`'s `modAssignmentID` and `modStripID` handles, divisor 4, each calling `refreshFromState()`; then `refreshFromState()`.
  - The `.cpp` includes `"Core/Parameters/DomainStateConfigs.h"`, `"Graphics/Configs/ConfigFactory.h"`, `"Manual/ManualAnchor.h"` and `"Manual/ManualAnchors.h"`; the destructor calls `state.getWatcher().unwatchAll(this)`.
- [x] `refreshFromState()`:
  ```cpp
  std::vector<ModulationSourceId> barOrder;

  for (const auto& source : ModulationUiState::getSources())
      barOrder.push_back(source.id);

  auto fresh = state.getRouter().orderedStrips(barOrder);

  if (fresh == model)
      return;

  model = std::move(fresh);
  rebuildStrips();
  layoutContent();
  ```
- [x] `rebuildStrips()` clears `strips` and `groupLabels`, builds one `ModMatrixStripComponent(config, state, entry)` per model entry, one `TextLabelStaticComponent(config.getGroupLabelKey(), name)` per run of equal `group` (the name from `ModulationUiState::findSource()`), adds all to `content`, and shows `emptyLabel` only when `model` is empty.
- [x] `layoutContent()`:
  - `x` starts at `contentInset`; strip `i > 0` adds `groupGap` when its group differs from strip `i - 1`'s, else `stripGap`.
  - strips run from `top = inset + groupLabelHeight + groupAccentHeight + stripGap` to `height - inset`, where `height` is `viewport->getHeight()` minus `viewport->getScrollBarThickness()` when the row is wider than the viewport.
  - a group's span runs from its first strip's x to its last strip's right; its label takes `(span.x, inset, span.width, groupLabelHeight)`.
  - `content->setSize(juce::jmax(x + inset, viewport->getWidth()), height)`, then `content->repaint()`.
  - Strips have no fixed axis, so `setBounds()` places them; the widgets inside them are placed through `layoutRow()`, which is where the downscale applies.
- [x] `resized()`: `viewport->setBounds(getLocalBounds())`, `emptyLabel->setBounds(getLocalBounds())`, `layoutContent()`.
- [x] `PluginEditor.h`: include `"Modulation/Matrix/ModMatrixComponent.h"`; member `std::unique_ptr<ModMatrixComponent> modMatrix;` after `effectsCanvas`.
- [x] `PluginEditor.cpp`:
  - The matrix panel's anchor becomes `ManualAnchors::modMatrix`, and the "placeholder tab" comment above the four anchors loses the Assign tab from its scope ("The Mix tab has no manual section of its own yet, so it reads as its tab button's entry.").
  - After `effectPanel->addAndMakeVisible(effectsCanvas.get());`: `modMatrix = std::make_unique<ModMatrixComponent>(ConfigKeys::ModMatrix, *modulationUiState); matrixPanel->addAndMakeVisible(modMatrix.get());`.
  - `layoutTabArea()`, after `matrixPanel->setBounds(tabBounds);`: `modMatrix->setBounds(matrixPanel->getLocalBounds().withTop(matrixPanel->getContentTop()).reduced(matrixPanel->getOutlineWidth()));`.
- [x] Not testable beyond `ManualCoverageTests`, which builds the editor and checks the new anchors (testing rule 2 for the rest).
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Docs:
  - `docs/structure.md`, under `Modulation/`: a `Matrix/` folder with `ModMatrixConfig`, `ModMatrixComponent` and `ModMatrixStripComponent` lines, each one sentence.
  - `docs/glossary.md`, before "Mod wheel card": `### Mod Matrix strip` — "*(modulation UI, built 2026-10-24)* — One modulated parameter's column on the Assign tab: its modulators, its bypass and the amount scaling them together."
  - Mirror `docs/human-documentation/src/Modulation/Matrix/ModMatrixComponent.md` with `## Design reasoning` bullets "Strips are grouped by their earliest modulator in bar order, the developer's choice over signal-chain order.", "One sideways-scrolling row of full-height strips, chosen over wrapping and fit-to-width so each analyzer stays tall.", and a `## Source files` list.
  - History line in the `PluginEditor.md` mirror: "2026-10-24: the Assign tab hosts the Mod Matrix instead of an empty panel."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Run `python scripts/run_screenshot_tests.py` once; none of the four keys shows the Assign tab, so all are expected to pass.
- [x] Commit `feat(modulation): the Assign tab shows the Mod Matrix`; set this plan's Status to finished and mm-4's to active.
