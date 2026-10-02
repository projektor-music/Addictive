# Chip assignment menu

Right-clicking a modulator's chip on the assignment bar opens a menu that removes all of its assignments or one of them.

## Status

- **Finished 2026-10-02**, run ahead of the rest of its set at the developer's call.
- **Last completed:** chapter 1.
- **Next:** nothing; the developer's manual pass over the whole set follows the set's last plan.
- **Drift:** none; written against `master` at `5949b6c`.
- **Decisions already taken, so nothing below is open:** the menu lists "Remove All" first, then one "Remove <target>" per assignment from that modulator, named by the parameter's own name or, for a domain-state target, by the label its control shows; a chip with no assignments opens no menu; a right-click never arms the chip.
- **Tests:** no new test file; `ModulationRouterTests` gains a naming case.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Modulation/ModulationRouter.h` / `.cpp` | 1 | `targetName()`; bindings carry a display name. |
| `src/Tests/UnitTests/ModulationRouterTests.cpp` | 1 | Naming case. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | 1 | The chip menu's keys and entries. |
| `src/Modulation/ModulationChipConfig.h` | 1 | `menuDropdownKey`. |
| `src/Modulation/ModulationChipComponent.h` / `.cpp` | 1 | The right-click menu. |
| `docs/plugin-vision.md`, `docs/human-documentation/…` | 1 | See the checkboxes. |

## 1. Naming targets and the menu

### `ModulationRouter`

`TargetBinding` gains, after `parameter`:

```cpp
        // What the interface calls this target: the parameter's own name, or the label an entry's control shows.
        juce::String displayName;
```

Public, after `findAssignment()`:

```cpp
    /** What the interface calls `target`, or an empty string for a target nothing has bound. */
    [[nodiscard]] juce::String targetName(ModTarget target) const;
```

- `bindParameter()` sets `binding.displayName = parameter->getName(64)`.
- `bindEntry()` gains a third parameter, `const juce::String& displayName`, stored on the binding; its private declaration and doc follow ("Binds `target` to a domain-state entry shown as `displayName`, throwing if that entry does not exist.").
- The five `bindEntry()` calls pass `"Mute"`, `"Invert"`, `"Hard Clip"`, `"Soft Clip"` and `"LFO 1 Timebase"` (the first four are the output toggles' own labels).

### `ConfigKeys.h`

- `MenuDropdownType` gains `ModulationChipMenuDropdown` ("The list a chip's right-click opens").
- `MenuItemType` gains `ModulationChipMenuItem` ("The rows of a chip's right-click list").
- `EdgeType` gains `ModulationChipMenuItem_Padding` ("Left inset of a chip menu row's label text from its own edge").
- `StateColorType` gains `ModulationChipMenu_Background`, `ModulationChipMenu_BackgroundDeepest`, `ModulationChipMenu_Outline`, `ModulationChipMenu_Text`, `ModulationChipMenuDropdown_ListBackground` and `ModulationChipMenuDropdown_ListOutline`, commented like their `PresetBrowserMenu` counterparts.

### `ConfigFactory.cpp`

- The six colours copy `PresetBrowserMenu_` and `PresetBrowserMenuDropdown_` of the same suffix exactly.
- `edgeConfigs.emplace(ModulationChipMenuItem_Padding, EdgeConfig(0, 0, 0, 6));`

```cpp
    menuItemConfigs.emplace(ModulationChipMenuItem,
        MenuItemConfig(ModulationChipMenu_Background, ModulationChipMenu_BackgroundDeepest,
                       ModulationChipMenu_Outline, ModulationChipMenu_Text,
                       FontManager::Main, 13, 1.0f, 22, std::nullopt, std::nullopt, ModulationChipMenuItem_Padding));

    // A list style only: the chip itself is what the right-click lands on.
    menuDropdownConfigs.emplace(ModulationChipMenuDropdown,
        MenuDropdownConfig(ModulationChipMenuItem,
                           ModulationChipMenu_Background, ModulationChipMenu_Outline, ModulationChipMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           ModulationChipMenuDropdown_ListBackground, ModulationChipMenuDropdown_ListOutline,
                           1, 140, 320));
```

- The `ModulationChip` entry passes `ModulationChipMenuDropdown` as the new `menuDropdownKey`.

### `ModulationChipConfig.h`

A required parameter joins after `hoverBoost`, with its field, getter and `describeFields()` entry in the same place:

```cpp
        @param menuDropdownKey Key for the list a right-click opens.
    ...
                         float armedOpacity, float restOpacity, float hoverBoost,
                         ConfigKeys::MenuDropdownType menuDropdownKey,
                         std::optional<int> fixedWidth = std::nullopt,

    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
```

### `ModulationChipComponent`

Includes `Graphics/Components/Interactive/MenuListComponent.h` and `<memory>`. The class doc gains: "**Right-clicking opens a removal menu** — Remove All, then one entry per assignment this modulator drives — and never arms."

```cpp
protected:
    /** Remembers whether this press is a right-click, and opens the removal menu when it is. */
    void pressBegan(const juce::MouseEvent& e) override;

    /** Arms this chip's modulator, which disarms it when it was already armed; a right-click does nothing. */
    void clicked() override;

private:
    /** Fills and opens the removal menu under the chip; does nothing when this modulator drives no target. */
    void showAssignmentMenu();

    /** Removes the assignment onto the target whose number is `id`, or every one of this modulator's for "remove-all". */
    void removeChosen(const juce::String& id);

    std::unique_ptr<MenuListComponent> assignmentMenu;

    // Whether the press in progress is a right-click, so its release does not also arm.
    bool popupPress = false;
```

- The constructor builds `assignmentMenu` from `ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuDropdownKey())`, and its `onDismiss` hides it.
- `pressBegan()`: `popupPress = e.mods.isPopupMenu()`, then `showAssignmentMenu()` when true.
- `clicked()`: clears `popupPress` and returns when it was set; otherwise `state.arm(source)` as today.
- `showAssignmentMenu()`: walk `getAssignmentCount()`, and for each `getAssignment(i)` whose `source` is this chip's add `{ "Remove " + router.targetName(info.target), juce::String((int) info.target), {} }`; return when none were added; prepend `{ "Remove All", "remove-all", {} }`; `setNodes()` with a handler that hides the menu then calls `removeChosen(id)`; `showFor(*this, getLocalBounds())`.
- `removeChosen()`: for `remove-all`, walk the assignments from the last index down and `removeAssignment(i)` for each from this source; otherwise `findAssignment(source, (ModTarget) id.getIntValue())` and remove it when found, resolved at the click like `ModulationRowComponent::removeAssignment()`.

### Checkboxes

- [x] Add "a target is named by its parameter or its label" to `ModulationRouterTests.cpp` first: `targetName(ModTarget::Osc1_OutputMute)` is `Mute`, `targetName(ModTarget::AmpEnv_Attack)` equals that parameter's `getName(64)`, and `targetName(ModTarget::None)` is empty.
- [x] Add `displayName`, `targetName()` and the `bindEntry()` parameter.
- [x] Add the keys, the config parameter and the factory entries.
- [x] Add the menu to `ModulationChipComponent`.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Append to `docs/human-documentation/src/Modulation/ModulationChipComponent.md` "## The right-click menu" — "The developer asked for a chip's right-click to remove all of its modulator's assignments or a specific one; a right-click never arms."
- [x] Append to `docs/plugin-vision.md` §4.5's **Compact modulator bar (I2)** bullet: "Right-clicking a compact card opens a menu that removes all of that modulator's assignments or one of them (added 2026-10-02)."
- [x] Commit `feat(modulation): remove assignments from a chip's right-click menu`.
- [x] Tick this plan's boxes and set Status to finished; the developer's manual pass over the whole set is next.
