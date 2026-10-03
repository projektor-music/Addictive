# Console polish 2 of 2 — completion dropdown

The set runs 1 layout and log → **2 completion dropdown** → default skin file → visual fixes (the chip assignment menu was done first, at the developer's call).

Tab now opens a scrollable list when several candidates remain, and completes values after `=` as well as paths.

## Status

- **Finished.** The default skin file plan is now active.
- **Last completed:** chapter 2 (`f2121a0`); chapter 1 was `ce47373`.
- **Next:** nothing; the set continues with the default skin file plan.
- **Drift:** none; written against `master` at `5949b6c`, assuming console polish 1 as written.
- **Decisions already taken, so nothing below is open:** several candidates show as a dropdown list rather than a log line (the developer's request, replacing §14.1's "Tab twice lists candidates in the log"); the list opens just above the command field, scrolls past `completionRows` rows, and is chosen with the mouse; any other key closes it and Escape closes it without typing; a value completes after `=` for every field with a finite set of texts (bool, enum, justification, and `none` for an optional).
- **Tests:** no new test file; `ConfigRegistryTests` and `CommandInterpreterTests` gain cases.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Core/Reflection/FieldCodec.h` | 1 | Every codec gains `choices()`. |
| `src/Core/Reflection/FieldTable.h` | 1 | `FieldDescriptor::choices`. |
| `src/Graphics/Configs/ConfigRegistry.h` / `.cpp` | 1 | `getValueChoices()`. |
| `src/Console/CommandInterpreter.h` / `.cpp` | 1 | Value completion and `Completion::candidatePrefix`. |
| `src/Tests/UnitTests/ConfigRegistryTests.cpp`, `CommandInterpreterTests.cpp` | 1 | New cases. |
| `src/Graphics/Components/Interactive/MenuListComponent.h` / `.cpp` | 2 | `setMaxVisibleRows()`, `getHeightForRows()`. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | 2 | Completion list keys and entries. |
| `src/Console/ConsoleConfig.h`, `src/Console/ConsoleComponent.h` / `.cpp` | 2 | The completion list. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 2 | `ConsoleConfig` rebuild. |
| `docs/plugin-vision.md`, `docs/structure.md`, `docs/human-documentation/…` | 1, 2 | See each chapter. |

## 1. Value choices and the interpreter

A field that accepts a finite set of texts can name them, so `=` completes like a path segment.

### `FieldCodec.h`

The contract comment gains `static juce::StringArray choices();   // every accepted text when the set is finite, empty otherwise`, and each specialisation gains it:

| Codec | `choices()` |
|---|---|
| `int`, `float`, `double`, `juce::String`, `juce::Colour`, `std::vector<double>` | `{}` |
| `bool` | `{ "true", "false" }` |
| `juce::Justification` | every name in `names()`, in table order |
| `Enum` | `EnumNames::allNames<Enum>()` |
| `std::optional<T>` | `FieldCodec<T>::choices()` with `"none"` appended |

### `FieldTable.h`

`FieldDescriptor` gains, after `typeName`:

```cpp
    /** Every text parse() accepts when that set is finite, empty otherwise; what console completion offers after `=`. */
    juce::StringArray choices;
```

`Fields::accessor()` sets `descriptor.choices = FieldCodec<T>::choices();`.

### `ConfigRegistry`

`ConfigFamily` gains:

```cpp
    /** The field's finite set of accepted texts, or empty; `field` is ignored by the palette. */
    [[nodiscard]] virtual juce::StringArray getValueChoices(const juce::String& field) const = 0;
```

`ConfigFamilyOf` returns the descriptor's `choices` (empty for an unknown field) and `PaletteFamily` returns `{}`.

`ConfigRegistry` gains:

```cpp
    /** The finite set of texts a write to `path` accepts, or empty when the set is open or the path names nothing. */
    [[nodiscard]] juce::StringArray getValueChoices(const ConfigPath& path) const;
```

### `CommandInterpreter`

`Completion` becomes:

```cpp
    /** What a Tab press produces. */
    struct Completion
    {
        // The line after completing; identical to the input when nothing could be added.
        juce::String line;

        // Every candidate when more than one remains, empty otherwise.
        juce::StringArray candidates;

        // The text a candidate follows to form its line; complete(candidatePrefix + candidate) adds its suffix.
        juce::String candidatePrefix;
    };
```

- `completeWord()` sets `candidatePrefix` to its `before` argument.
- `complete()` gains a first branch: a line starting `config.` and containing `=` completes its value — `pathText` is the text between `config.` and the first `=`, trimmed; `partial` is everything after `=`, trimmed at the start; `before` is `"config." + pathText + " = "`; a path that does not parse returns the line unchanged; otherwise it is `completeWord(before, partial, <getValueChoices() entries starting with partial>, {})`.

### Checkboxes

- [x] Add to `ConfigRegistryTests.cpp` first, "value choices name every accepted text": `TextLabelStatic.TuningTextLabelStatic.italic` gives `true, false`; `TextEntry.TextEntry.font` gives every `FontManager::Type` name; `TextEntry.TextEntry.fixedWidth` gives `none`; and `Edge.TextEntry_Margin.top` gives nothing.
- [x] Add to `CommandInterpreterTests.cpp` first, "a value completes after =": `config.TextLabelStatic.TuningTextLabelStatic.italic = t` gives `config.TextLabelStatic.TuningTextLabelStatic.italic = true`, and `config.TextEntry.TextEntry.font = ` stays unchanged with every font name as a candidate and `config.TextEntry.TextEntry.font = ` as `candidatePrefix`.
- [x] Add to the same file, "a candidate's prefix rebuilds its line": `complete("config.StateColor.TextEntry_Background.")` has `candidatePrefix` `config.`, and `complete(prefix + candidates[0]).line` is `config.StateColor.TextEntry_Background.base = `.
- [x] Implement `choices()`, the descriptor field, the registry method and the interpreter changes.
- [x] Run the unit suite until green.
- [x] Commit `feat(console): complete values after = and report each candidate's prefix`.

## 2. The completion list

Several candidates float in a scrollable list just above the command field.

### `MenuListComponent`

Public, after `getScrollOffset()`:

```cpp
    /** Caps how many rows show before the list scrolls, below whatever the window allows; 0 removes the cap. */
    void setMaxVisibleRows(int rows);

    /** The height the list needs to show `rowCount` rows, outline included. */
    [[nodiscard]] int getHeightForRows(int rowCount) const;
```

Private member: `int maxVisibleRows = 0;`.

- `layOutColumns()`: `rowsThatFit` becomes non-const and, when `maxVisibleRows > 0`, is `juce::jmin(rowsThatFit, maxVisibleRows)`, before `needed` is computed.
- `getHeightForRows()` returns `rowCount * itemConfig.getRowHeight() + outlineInset() * 2`.

### `ConfigKeys.h`

- `MenuDropdownType` gains `ConsoleCompletionMenuDropdown` ("The console's Tab-completion list").
- `MenuItemType` gains `ConsoleCompletionMenuItem` ("The console's Tab-completion rows").

### `ConfigFactory.cpp`

```cpp
    menuItemConfigs.emplace(ConsoleCompletionMenuItem,
        MenuItemConfig(ConsoleMenu_Background, ConsoleMenu_BackgroundDeepest, ConsoleMenu_Outline, ConsoleMenu_Text,
                       FontManager::Mono, 13, 1.0f, 20, std::nullopt, std::nullopt, ConsoleMenuItem_Padding));

    // A list style only, anchored above the command field; wide, because a full config path is long.
    menuDropdownConfigs.emplace(ConsoleCompletionMenuDropdown,
        MenuDropdownConfig(ConsoleCompletionMenuItem, ConsoleMenu_Background, ConsoleMenu_Outline, ConsoleMenu_Text,
                           FontManager::Mono, 13, 1.0f, 3.0f,
                           ConsoleMenuDropdown_ListBackground, ConsoleMenuDropdown_ListOutline,
                           1, 160, 480));
```

### `ConsoleConfig`

Two parameters join after `menuDropdownKey`, with fields, getters and `describeFields()` entries in the same place (`completionRows` takes `FieldBounds::nonNegative()`):

```cpp
        @param completionDropdownKey Key for the Tab-completion list.
        @param completionRows        How many candidates the completion list shows before it scrolls.
    ...
                  ConfigKeys::MenuDropdownType menuDropdownKey, ConfigKeys::MenuDropdownType completionDropdownKey,
                  int completionRows, ConfigKeys::TextEntryType entryKey,
```

The `ConsoleComponent` entry passes `ConsoleCompletionMenuDropdown, 10` after `ConsoleMenuDropdown`.

### `ConsoleComponent`

Private additions:

```cpp
    /** Floats the candidates in a list just above the command field, replacing any list already shown. */
    void showCompletions(const CommandInterpreter::Completion& completion);

    /** Replaces the field with the chosen candidate's completed line and hides the list. */
    void chooseCompletion(const juce::String& candidate);

    std::unique_ptr<MenuListComponent> completionMenu;

    // The candidatePrefix of the completion the list is showing.
    juce::String completionPrefix;
```

- The constructor builds `completionMenu` from `config.getCompletionDropdownKey()`, calls `setMaxVisibleRows(config.getCompletionRows())`, and its `onDismiss` hides it.
- Tab: complete the field; set the field to `completion.line` when it changed; `showCompletions()` when `candidates` is not empty, else hide the list; return true.
- `showCompletions()`: store the prefix; `setNodes()` with one leaf per candidate (label and id both the candidate) whose handler calls `chooseCompletion(id)`; `height = completionMenu->getHeightForRows(juce::jmin(candidates.size(), config.getCompletionRows()))`; `completionMenu->showFor(*entry, { 0, -height, entry->getWidth(), height })`.
- `chooseCompletion()`: hide the list, set the field to `interpreter.complete(completionPrefix + candidate).line`, move the caret to the end, and give the field keyboard focus.
- In `keyPressed()`, while the list shows: Escape hides it and returns true; any key other than Tab, Up or Down hides it and falls through.
- `submit()` hides the list.
- The Tab path no longer writes candidates to the log.

### Checkboxes

- [x] Update `ConfigFactoryTests`' `ConsoleConfig` rebuild first.
- [x] Add the two `MenuListComponent` members.
- [x] Add the keys, the entries and the two `ConsoleConfig` parameters.
- [x] Add the completion list to `ConsoleComponent`.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Update `docs/plugin-vision.md` §14.1's **Input aids** bullet: "Up/Down recalls history and Tab completes the current dot-path segment or a value after `=`; several candidates float in a scrollable list above the field."
- [x] Append to `docs/human-documentation/src/Console/ConsoleComponent.md` "## Why completion opens above the field" — "The field sits at the console's bottom edge, so a list hanging below it would have no room."
- [x] Commit `feat(console): show Tab candidates in a list above the command field`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from the default skin file plan and mark it active.
