# Console 3 of 4 — commands and skins

The set runs 1 logging → 2 config reflection → **3 commands and skins** → 4 console window.

The command language the console speaks, and the skin files that make a live edit outlive the session (`plugin-vision.md` §14 and §14.1).

## Status

- **Finished.** Plans 1–3 are finished; plan 4 is active.
- **Last completed:** chapter 2.
- **Next:** nothing; plan 4 follows.
- **Drift:** none; written against `master` at `68ff2c3`.
- **Decisions already taken, so nothing below is open:** skins ship in the demo; a skin stores only values
  that differ from the built-in defaults and loads as an override on top of those defaults; one file holds
  the palette and every config family; user skins live in `Documents/Addictive/Skins`; `settings.json`
  remembers the active skin; `repaint` is explicit after a config write, while a skin load re-lays out by
  itself; `log.save` writes to `Documents/Addictive/Logs`; Up/Down history and Tab completion; `help` and
  `config.list` ship.
- **Tests come first:** this plan adds `SkinManagerTests.cpp` and `CommandInterpreterTests.cpp`, the
  suite's 49th and 50th files, which is the cap the developer raised it to.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Core/FileHandling/UserFolders.h` | 1 | New; the user-content folders. |
| `src/Core/Managers/UserSettingsManager.h` / `.cpp` | 1 | `activeSkin`. |
| `src/Tests/UnitTests/UserSettingsManagerTests.cpp` | 1 | The round-trip case covers `activeSkin`. |
| `src/Tests/UnitTests/SkinManagerTests.cpp` | 1 | New; written before the manager. |
| `src/Graphics/Configs/SkinManager.h` / `.cpp` | 1 | New. |
| `src/PluginEditor.cpp` | 1 | Startup goes through `SkinManager::initialiseOnce()`. |
| `src/Tests/UnitTests/CommandInterpreterTests.cpp` | 2 | New; written before the interpreter. |
| `src/Console/CommandHistory.h` / `.cpp` | 2 | New. |
| `src/Console/CommandInterpreter.h` / `.cpp` | 2 | New. |
| `docs/conventions.md` | 1 | Where user-created files live. |
| `docs/structure.md` | 1, 2 | `UserFolders`, `SkinManager`, `Console/`. |
| `docs/glossary.md` | 1 | *Active skin*. |
| `docs/human-documentation/…` | 1, 2 | Mirrored docs for every new `src/` file. |

## 1. Skins

A skin file is the saved difference from the defaults, so it stays valid as fields are added.

### `src/Core/FileHandling/UserFolders.h`

```cpp
#pragma once

#include <JuceHeader.h>

/** Where the plugin keeps files the user makes and may want to find, share or hand-edit. */
class UserFolders
{
public:
    UserFolders() = delete;

    /** Documents/Addictive. */
    [[nodiscard]] static juce::File root()  { return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Addictive"); }

    /** Documents/Addictive/Skins. */
    [[nodiscard]] static juce::File skins() { return root().getChildFile("Skins"); }

    /** Documents/Addictive/Logs. */
    [[nodiscard]] static juce::File logs()  { return root().getChildFile("Logs"); }
};
```

### `UserSettingsManager`

```cpp
    /** The active skin's name without ".json", or empty for the built-in defaults. */
    [[nodiscard]] juce::String getActiveSkin() const;

    /** Stores the active skin's name; nothing is written to disk. */
    void setActiveSkin(const juce::String& name);

private:
    juce::String activeSkin;
```

`load()` reads `"activeSkin"` with the current value as default and `save()` writes it.

### The file format

The existing `Default.json` shape, with a `Configs` object beside `Colours`; every value is the field's formatted text.

```json
{
  "Graphics": {
    "Colours": { "Background_1": "1A1A2E" },
    "Configs": {
      "Edge":   { "TextEntry_Margin": { "top": "7" } },
      "Header": { "FloatingWindowHeader": { "name": "\"Console\"" } }
    }
  }
}
```

### Declaration — `src/Graphics/Configs/SkinManager.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include <map>

/**
    Loads and saves skins: files holding the palette and config values that differ from the built-in defaults.

    The defaults are a snapshot of every ConfigRegistry path, taken after the embedded Default.json has been
    applied and before any user skin. A load always resets to that snapshot first, so a value the file does
    not mention goes back to its default instead of keeping the previous skin's.

    Every value goes through ConfigRegistry::set(), so a skin file is validated by the same codecs as a
    console write. Rejected entries are reported, never fatal.

    Singleton, message thread only.
*/
class SkinManager
{
public:
    static SkinManager& getInstance();

    SkinManager(const SkinManager&) = delete;
    SkinManager& operator=(const SkinManager&) = delete;

    /** What a load did. */
    struct LoadResult
    {
        // False when the file was missing or not a JSON object; nothing changed in that case.
        bool readable = false;

        int appliedCount = 0;

        // One "<Colours or Configs path>: <reason>" line per refused entry.
        juce::StringArray rejected;
    };

    /**
        The first call per process applies Default.json, captures the defaults, and loads `activeSkinName`
        from `skinsFolder` if it is not empty; every later call does nothing.

        An unreadable active skin broadcasts a Warning and clears the active name. Called by every editor's
        constructor, so a second editor does not reset what the first one edited.
    */
    void initialiseOnce(const juce::File& skinsFolder, const juce::String& activeSkinName);

    /** Snapshots every path's current value as the defaults. */
    void captureDefaults();

    /** Writes every path whose value differs from its captured default back to that default. */
    void resetToDefaults();

    /**
        Resets to the defaults, then applies `file`, and makes its name the active skin.

        An unreadable file changes nothing, including the active name.
    */
    LoadResult load(const juce::File& file);

    /** Applies a skin object on top of the current values, without resetting first. */
    LoadResult applyJson(const juce::var& skin);

    /**
        Writes buildDiff() to `file`, creating its folder, and makes its name the active skin.

        @returns whether the write succeeded.
    */
    bool save(const juce::File& file);

    /** The skin object holding every value that differs from its default. */
    [[nodiscard]] juce::var buildDiff() const;

    /** How many values differ from their defaults. */
    [[nodiscard]] int countChangedValues() const;

    [[nodiscard]] juce::String getActiveSkinName() const;
    void setActiveSkinName(const juce::String& name);

    /** Every "*.json" in `skinsFolder`, without the extension, sorted. */
    [[nodiscard]] static juce::StringArray listSkinNames(const juce::File& skinsFolder);

private:
    SkinManager() = default;

    // Dot-path -> the formatted value it had when the defaults were captured.
    std::map<juce::String, juce::String> defaults;

    juce::String activeSkinName;
    bool initialised = false;
};
```

### `PluginEditor.cpp`

The constructor's `ColorManager::loadFromString(Default_json)` call is removed, and after the settings load it calls:

```cpp
    SkinManager::getInstance().initialiseOnce(UserFolders::skins(), UserSettingsManager::getInstance().getActiveSkin());
```

### Checkboxes

- [x] Write `src/Tests/UnitTests/SkinManagerTests.cpp` first (`juce::UnitTest("SkinManager", "Graphics")`,
  serialization round-trip category); each case starts from `ColorManager::loadFromString(Default_json)`
  plus `captureDefaults()`, and the file ends with `resetToDefaults()` and the active name restored:
  - [x] "nothing differs at the defaults" — `countChangedValues()` is 0.
  - [x] "the diff holds exactly what changed" — after `Edge.TextEntry_Margin.top = 7` and
    `Color.Background_1 = 1A1A2E`, the diff has those two values and `countChangedValues()` is 2.
  - [x] "save then load round-trips" — save to a temp file, reset, load; both values are back and
    `appliedCount` is 2.
  - [x] "a load resets what the file does not mention" — with `top` changed, loading a file holding only a
    colour puts `top` back to its default.
  - [x] "a bad entry is refused and the rest still apply" — a file with `top: "abc"` and `left: "5"` gives
    one rejected line and `left` 5.
  - [x] "an unreadable file changes nothing" — a missing file leaves `top` changed and the active name as it was.
  - [x] "Default.json's own shape applies cleanly" — `applyJson` on it refuses nothing.
- [x] Extend `UserSettingsManagerTests`' round-trip case with `activeSkin`.
- [x] Create `UserFolders.h` (`new_file.py --type header`) and `SkinManager.h` / `.cpp` (`--type cpp`, in `src/Graphics/Configs`).
- [x] Add `activeSkin` to `UserSettingsManager`.
- [x] Switch the editor's startup to `initialiseOnce()`.
- [x] Run the unit suite until green.
- [x] Append to `docs/conventions.md` → "General engineering conventions": "Files the user creates or may
  hand-edit live under `Documents/Addictive/<Kind>/` (`UserFolders`), next to the AppData rule for settings."
- [x] Add *Active skin* to `docs/glossary.md`: the user skin loaded on top of the defaults, remembered in `settings.json`.
- [x] Add `UserFolders` and `SkinManager` to `docs/structure.md` and create their mirrored docs, recording
  why a skin is a diff and why a load resets first.
- [x] Commit `feat(skins): load and save skins as differences from the defaults`.

## 2. The command interpreter

One class turns a typed line into an action and log lines, with no UI, so every command is testable headless.

### The commands

| Command | Does |
|---|---|
| `config.<Family>.<Key>.<field> = <value>` | `ConfigRegistry::set`; on success broadcasts `config.<path>: <old> -> <new>` as a highlighted Info line, on failure logs `config.<path>: <error>` as Error. |
| `config.Color.<Name> = <RRGGBB>` | The same, for the palette. |
| `config.get <path>` | Logs `<path> = <value> (<type>)`; for `Family.Key` of a non-palette family, one such line per field. |
| `config.list [prefix]` | With no prefix, one line per family: `<Family> (<n> keys)`; with one, every path starting with it, as `config.get` formats them, at most `listLimit` lines and then `... and <n> more`. |
| `repaint` | Calls the context's `relayout`, then logs `Repainted`. |
| `skin.load <name>` | `Default` resets to the defaults and clears the active skin; any other name loads `<skins>/<name>.json`; logs a highlighted `Skin '<name>' loaded: <n> values` plus one Warning per refused entry, stores the active name, persists settings and relayouts. |
| `skin.save <name>` | Saves the diff to `<skins>/<name>.json`, logs `Skin saved to <full path> (<n> values)`, stores the active name and persists settings. |
| `skin.reload` | `skin.load` of the active name, or of `Default` when none is active. |
| `log.save [name]` | Writes this log to `<logs>/<name>` (".txt" appended when the name has no extension), default `log-<YYYY-MM-DD_HH-MM-SS>.txt`; logs `Log saved to <full path>`. |
| `help` | One Info line per row of this table. |

Parsing rules:

- The line is trimmed; an empty line does nothing and is not echoed.
- Every non-empty line is first echoed to this instance's log as `> <line>` at Info.
- A line starting `config.` whose next segment is not `get` or `list` is a write: the path is the text
  before the first `=`, the value everything after it, both trimmed; a missing `=` is the Error
  `config writes are config.<path> = <value>`.
- Every other command splits at the first whitespace; the argument is trimmed and loses one pair of surrounding double quotes.
- A skin or log name containing `/`, `\` or `..` is the Error `a name cannot contain a path`.
- Anything else is the Error `Unknown command '<first word>'; type help`.

### Completion

- After `config.get ` or `config.list `, the argument completes as a path.
- After `skin.load ` or `skin.save `, the argument completes against `SkinManager::listSkinNames()`, plus
  `Default` for `skin.load`.
- A first word starting `config.` followed by an uppercase letter completes as a write path.
- Any other first word completes against `getCommandNames()`.
- A single candidate replaces the word, followed by `.` when it is a family or key, ` = ` when it is a leaf
  in a write, and a space when it is a command that takes an argument.
- Several candidates extend the word to their longest common prefix and are all returned, so the console can
  list them when a Tab changed nothing.

### Declaration — `src/Console/CommandHistory.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include <optional>

/**
    Up/Down browsing over the lines a console has run, stored outside it so a rebuilt console keeps them.

    Message thread only.
*/
class CommandHistory
{
public:
    /** @param storage the processor's list, which must outlive this object. */
    explicit CommandHistory(juce::StringArray& storage);

    /** Records a run line, skipping an empty line and a repeat of the newest; keeps the newest `capacity` lines and stops browsing. */
    void add(const juce::String& line);

    /**
        The line before the one shown, or std::nullopt when already at the oldest.

        The first call of a browse remembers `currentLine`, the unsent text next() returns to.
    */
    [[nodiscard]] std::optional<juce::String> previous(const juce::String& currentLine);

    /** The line after the one shown, the remembered unsent text past the newest, or std::nullopt when not browsing. */
    [[nodiscard]] std::optional<juce::String> next();

    /** How many lines are kept. */
    static constexpr int capacity = 100;

private:
    juce::StringArray& entries;

    // Index into entries of the line shown, or -1 when not browsing.
    int cursor = -1;

    juce::String unsentLine;
};
```

### Declaration — `src/Console/CommandInterpreter.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Logging/LogHistory.h"

#include <functional>

/**
    Runs console command lines and completes partial ones.

    Writes its results to the log it is given; a config write or skin load is also broadcast to every
    instance's log, because ConfigFactory and ColorManager are process-global.

    Message thread only.
*/
class CommandInterpreter
{
public:
    /** Everything a command reaches outside the config system. */
    struct Context
    {
        // This instance's log; must outlive the interpreter.
        LogHistory* log = nullptr;

        // Re-lays out and repaints whatever shows configs; the repaint command and every skin load call it.
        std::function<void()> relayout;

        // Writes settings.json after the active skin changes.
        std::function<void()> persistSettings;

        juce::File skinsFolder;
        juce::File logsFolder;
    };

    /** What a Tab press produces. */
    struct Completion
    {
        // The line after completing; identical to the input when nothing could be added.
        juce::String line;

        // Every candidate when more than one remains, empty otherwise.
        juce::StringArray candidates;
    };

    explicit CommandInterpreter(Context context);

    /** Echoes, runs and logs one line. */
    void execute(const juce::String& line);

    [[nodiscard]] Completion complete(const juce::String& line) const;

    /** "config.get", "config.list", "help", "log.save", "repaint", "skin.load", "skin.reload", "skin.save". */
    [[nodiscard]] static juce::StringArray getCommandNames();

    /** How many paths config.list prints before summarising the rest. */
    static constexpr int listLimit = 200;

private:
    void runWrite(const juce::String& line);
    void runGet(const juce::String& argument);
    void runList(const juce::String& argument);
    void runRepaint();
    void runSkinLoad(const juce::String& name);
    void runSkinSave(const juce::String& name);
    void runSkinReload();
    void runLogSave(const juce::String& name);
    void runHelp();

    /** `name` under `folder` with `extension` added when it has none, or an invalid File when the name holds a path. */
    [[nodiscard]] static juce::File resolveName(const juce::File& folder, const juce::String& name,
                                                const juce::String& extension);

    Context context;
};
```

### Checkboxes

- [x] Write `src/Tests/UnitTests/CommandInterpreterTests.cpp` first (`juce::UnitTest("CommandInterpreter", "Core")`,
  parsing and state-machine category), with a context over a local `LogHistory`, a counting `relayout`, a
  no-op `persistSettings` and temp folders; restore every config, the defaults and the active skin at the end:
  - [x] "a write changes the config and broadcasts the change" — `config.Edge.TextEntry_Margin.top = 9`
    makes the factory's `top` 9 and the log's last line highlighted.
  - [x] "config.get prints the value and its type" — the last line ends `= 9 (int)`.
  - [x] "a refused write logs an error and changes nothing".
  - [x] "a write with no = explains the form".
  - [x] "an unknown command is an error naming it".
  - [x] "repaint calls the relayout hook once".
  - [x] "a quoted skin name is unquoted" — `skin.save "My Skin"` creates `My Skin.json` in the temp folder.
  - [x] "a skin name holding a path is refused" — `skin.save ../x`.
  - [x] "loading a missing skin is an error and changes nothing".
  - [x] "log.save writes the log" — the file's line count equals the log's entry count.
  - [x] "completion finishes one word at a time" — `con` → `config.`, `config.g` → `config.get `,
    `config.Edge.TextEntry_M` → `config.Edge.TextEntry_Margin.`, `config.Edge.TextEntry_Margin.to` →
    `config.Edge.TextEntry_Margin.top = `, and `config.Color.Background_` stays unchanged with four candidates.
  - [x] "history browses back, forward and home" — after `a` and `b`, `previous("draft")` gives `b` then `a`
    then nothing, and `next()` gives `b`, then `draft`, then nothing.
  - [x] "history skips empty lines and repeats and keeps only its capacity".
- [x] Create `src/Console/CommandHistory` and `src/Console/CommandInterpreter` with `new_file.py --type cpp --dest src/Console`.
- [x] Run the unit suite until green.
- [x] Add `Console/` to `docs/structure.md` as shared infrastructure beside `Modulation/`, with both files.
- [x] Create both mirrored docs, recording why the interpreter has no UI and why history lives in the processor.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Commit `feat(console): add the command interpreter and history`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 4 and mark it active.
