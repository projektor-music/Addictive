# Effects Polish 4 — Editor Windows

Opens every effect window at its editor's full size, adds previous/next arrows to every mode and option menu, and greys the chorus Voices menu outside Multi.

## Status

- **Finished 2026-10-17;** fxp-5-standard-header is now active.
- Order: fxp-1-canvas-fixes → fxp-2-nodes-and-endpoints → fxp-3-visualizers → **fxp-4-editor-windows** → fxp-5-standard-header → fxp-6-window-detach → fxp-7-modulation-display.
- Last completed: chapter 4.
- Next: none; unit tests pass, the three new ones included, except `UserSettingsManager`'s standalone-qwerty default, which reads this machine's persisted settings.
- Drift: `ChorusEditorComponent` never called `refreshMenusFromState()` at construction, so chapter 3 added the call for the Voices gating to apply on open.

## Settled decisions

- A floating window opens sized to its content whenever the content already has a size, which every effect editor sets from `getPreferredBounds()` (TODO 2026-10-17).
- A content with no size of its own opens at the config's default size, as today, which keeps the LFO, insert, console and manual windows unchanged.
- Every effect editor's mode and option menus become a `MenuStepperComponent`: a back arrow, a forward arrow, then the dropdown, the preset browser's arrangement (TODO 2026-10-17).
- Stepping walks the menu's leaves in order through any folders and wraps at both ends.
- Outside Multi the chorus Voices stepper is disabled and drawn at 40 % opacity, since only Multi reads it (2026-10-17 question round, matching vision §4.3).
- The stepper is a reusable unit with a config, because its arrows' look is worth live editing.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/General/FloatingWindowComponent.h` / `.cpp` | `setContentSize()`. |
| `src/Graphics/Components/General/FloatingLayerComponent.h` / `.cpp` | `open()` sizes to content. |
| `src/Graphics/Units/MenuStepperComponent.h` / `.cpp` | New. |
| `src/Graphics/Configs/Units/MenuStepperConfig.h` | New. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp`, `ConfigRegistry.cpp` | The new family and keys. |
| `src/Effects/Canvas/GenericEffectEditorComponent.h` / `.cpp` | Steppers. |
| `src/Effects/{Chorus,Compressor,Delay,Distortion,Filter,Reverb}/*EditorComponent.h` / `.cpp` | Steppers; chorus gating. |
| `src/Tests/UnitTests/MenuNodeTests.cpp` | Stepping tests. |
| `res/manual/effects.md`, `chorus.md` | Arrows, Voices gating. |
| `docs/structure.md`, `docs/human-documentation/src/...` | Chapter 4. |

---

## Chapter 1 — A window opens at its content's size

Every window opened at 520 × 300, so most effect editors needed resizing before all their knobs showed.

Not testable: window sizes are verified by eye.

### Declaration — `FloatingWindowComponent` (public), added

```cpp
/** Resizes the window so its content area is `width` x `height`, title bar, border and padding added around it. */
void setContentSize(int width, int height);
```

### Declaration — `FloatingWindowComponent` (private), added

```cpp
/** The rectangle resized() gives the content: the content bounds below the header. */
[[nodiscard]] juce::Rectangle<int> contentArea() const;
```

- [x] `resized()` places the content at `contentArea()`.
- [x] `setContentSize()`: `setSize(getWidth() - area.getWidth() + width, getHeight() - area.getHeight() + height)` with `area = contentArea()`.
- [x] `FloatingLayerComponent::open()`: read `content->getBounds()` before moving it; when not empty, call `window->setContentSize()` with it before the cascade position is computed.
- [x] `open()`'s doc: "A content that already has a size opens at that size; one without opens at the config's default."
- [x] Commit.

## Chapter 2 — The menu stepper

Switching modes meant opening a menu every time, where the preset browser already steps with arrows.

Testable under rule 1 (state-machine transitions): which leaf a step lands on.

### Declaration — `src/Graphics/Configs/Units/MenuStepperConfig.h`

```cpp
/**
    Visual style data for a MenuStepperComponent.

    @param buttonIconKey   Key for the two arrow buttons.
    @param menuDropdownKey Key for the dropdown between them.
    @param fixedWidth      Pixel width the stepper keeps on that axis, or std::nullopt if that axis flexes.
    @param fixedHeight     Pixel height, same rule as fixedWidth.
    @param marginKey       Key for the stepper's margin, or std::nullopt for none.
*/
class MenuStepperConfig
{
public:
    /** (the @param list above, repeated) */
    MenuStepperConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                      std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                      std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt);

    [[nodiscard]] ConfigKeys::ButtonIconType   getButtonIconKey()   const { return buttonIconKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }

    bool operator==(const MenuStepperConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<MenuStepperConfig>& describeFields();   // five entries, declaration order

private:
    ConfigKeys::ButtonIconType buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
};
```

### Declaration — `src/Graphics/Units/MenuStepperComponent.h`

```cpp
/** A dropdown with a back and a forward arrow before it, stepping through the dropdown's leaves in order and wrapping at both ends. Message thread. */
class MenuStepperComponent final : public BaseComponent
{
public:
    /** Builds both arrows and the dropdown from `key`'s config, showing `nodes` with `selectedId` chosen. */
    MenuStepperComponent(ConfigKeys::MenuStepperType key, std::vector<MenuNode> nodes, const juce::String& selectedId = {});

    /** Fired with the new leaf's id when the dropdown picks one or an arrow steps. */
    std::function<void(const juce::String& id)> onSelect;

    /** Replaces the dropdown's entries. */
    void setNodes(std::vector<MenuNode> nodes);

    /** Shows `id` as chosen without firing onSelect. */
    void setSelectedId(const juce::String& id);

    [[nodiscard]] juce::String getSelectedId() const;

    /** Steps one leaf back (-1) or forward (+1), wrapping, and fires onSelect. */
    void step(int direction);

    /** The leaf id `direction` steps from `currentId` reach in `nodes`, depth first, wrapping; the first or last leaf when `currentId` is not a leaf; empty when there are no leaves. */
    [[nodiscard]] static juce::String steppedId(const std::vector<MenuNode>& nodes, const juce::String& currentId, int direction);

    void resized() override;

    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

private:
    const MenuStepperConfig& config;
    std::vector<MenuNode> nodes;
    std::unique_ptr<ButtonIconComponent> backButton, forwardButton;
    std::unique_ptr<MenuDropdownComponent> dropdown;
};
```

- [x] Tests first, in `MenuNodeTests`: "steppedId walks leaves through folders" (a folder holding b and c between leaves a and d: a→b, c→d, d→a forward; a→d back), "steppedId starts at an end for an unknown id" (+1 gives a, −1 gives d), "steppedId on no leaves is empty".
- [x] Write `MenuStepperConfig.h` by hand (the scaffolder's component interview is interactive) and the stepper's `.h` / `.cpp`.
- [x] Arrows use glyphs `0xE138` and `0xE13A` (named constants), titles "Previous" and "Next", each a square of the content height carved off the left, back first; the dropdown takes the rest.
- [x] The dropdown's `onSelect` and `step()` both call `onSelect` through a stack copy.
- [x] `ConfigKeys`: new `enum MenuStepperType { EffectEditorMenuStepper }`; `ButtonIconType` gains `MenuStepperButtonIcon`; state colours `MenuStepperButtonIcon_Background`, `_Outline`, `_Icon` take `WaveformDisplayMenu_Background`, `_Outline`, `_Text`'s values; edge key `MenuStepperButtonIcon_Margin` is `EdgeConfig(1, 0)`.
- [x] Register `MenuStepperButtonIcon` as `ButtonIconConfig(MenuStepperButtonIcon_Background, MenuStepperButtonIcon_Outline, MenuStepperButtonIcon_Icon, FontManager::Icon, 12, 1.0f, 3.0f, std::nullopt, std::nullopt, MenuStepperButtonIcon_Margin)`.
- [x] `ConfigFactory`: `menuStepperConfigs` map, `getMenuStepperConfig()` / `setMenuStepperConfig()`, and `EffectEditorMenuStepper` as `MenuStepperConfig(MenuStepperButtonIcon, EffectsCanvasMenuDropdown)`; `ConfigRegistry`: `addFamily("MenuStepper", ...)` in alphabetical place.
- [x] Commit.

## Chapter 3 — Every effect editor steps

The seven editors with menus each hold `MenuDropdownComponent`s built from `EffectsCanvasMenuDropdown`.

Not testable: wiring, verified by eye.

- [x] Replace each pair below with `std::unique_ptr<MenuStepperComponent>` built from `ConfigKeys::EffectEditorMenuStepper`, keeping its nodes, selected id, `onSelect`, `ManualAnchor` and bounds: `GenericEffectEditorComponent` (`modeMenu`, `optionMenu`), `ChorusEditorComponent` (`modeMenu`, `voicesMenu`), `CompressorEditorComponent` (`modeMenu`, `detectorMenu`), `DelayEditorComponent` (`modeMenu`, `timeModeMenu`), `DistortionEditorComponent` (`modeMenu`), `FilterEditorComponent` (`typeMenu`, `slopeMenu`), `ReverbEditorComponent` (`modeMenu`, `tonalityMenu`).
- [x] Each header swaps its `MenuDropdownComponent.h` include for `Graphics/Units/MenuStepperComponent.h` where no other dropdown remains.
- [x] `ChorusEditorComponent::refreshMenusFromState()`: `voicesMenu->setEnabled(multi)` and `setAlpha(multi ? 1.0f : disabledAlpha)`, with `multi` the mode being `ChorusMode::Multi` and `constexpr float disabledAlpha = 0.4f` in the `.cpp`.
- [x] Commit.

## Chapter 4 — Manual, docs and verification

- [x] `res/manual/effects.md`: the Mode and Option sections' Beginner bands gain "The arrows step to the previous or next choice."; `res/manual/chorus.md`'s Voices section says it applies in Multi only and is greyed otherwise.
- [x] `docs/structure.md` lists `MenuStepperComponent` and `MenuStepperConfig`.
- [x] `docs/glossary.md`: "Menu stepper — a dropdown with back and forward arrows that step through its leaves, wrapping."
- [x] Create `docs/human-documentation/src/Graphics/Units/MenuStepperComponent.md` and `.../Configs/Units/MenuStepperConfig.md` from this plan's decisions, and append one sentence each to the mirrored docs of `FloatingWindowComponent` and `FloatingLayerComponent`, without reading them; then `python scripts/check_doc_links.py`.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes, including the three new tests.
- [x] Commit, tick, and set Status to finished with fxp-5 active.
