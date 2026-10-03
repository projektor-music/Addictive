# Default skin file

The set runs console polish 1 → console polish 2 → **default skin file** → visual fixes (the chip assignment menu was done first, at the developer's call).

The skins folder gets a complete `Default.json` to read and copy from, because a saved skin only holds differences and the developer expected the defaults to be installed.

## Status

- **Finished.** The visual fixes plan is now active.
- **Last completed:** chapter 1 (`54aa34a`).
- **Next:** nothing; the set continues with the visual fixes plan.
- **Drift:** none; written against `master` at `5949b6c`.
- **Decisions already taken, so nothing below is open:** the empty skin the testing round saved was correct, since nothing differed from the defaults after a reset; on startup a full reference `Default.json` (every palette and config value) is written to `Documents/Addictive/Skins` when missing and never overwritten; `skin.load Default` keeps resetting to the built-ins; `skin.save Default` is refused; both match `Default` in any letter case; loading Default reports how many values it reset.
- **Developer's reasoning, recorded:** a default skin "should be installed".
- **Tests:** no new test file; `SkinManagerTests` and `CommandInterpreterTests` gain cases.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Graphics/Configs/SkinManager.h` / `.cpp` | 1 | `buildDefaults()`, `installReferenceSkin()`, `defaultSkinName`. |
| `src/Console/CommandInterpreter.cpp` | 1 | Refuses saving Default; reports what loading Default reset. |
| `src/Tests/UnitTests/SkinManagerTests.cpp`, `CommandInterpreterTests.cpp` | 1 | New cases. |
| `docs/plugin-vision.md`, `docs/glossary.md`, `docs/human-documentation/…` | 1 | See the checkboxes. |

## 1. The reference skin

### `SkinManager.h`

Public additions:

```cpp
    /** The name skin.load treats as the built-in defaults, and the reference file's name without ".json". */
    static constexpr const char* defaultSkinName = "Default";

    /** The skin object holding every value at its captured default; what the reference file holds. */
    [[nodiscard]] juce::var buildDefaults() const;

    /**
        Writes buildDefaults() to `file`, creating its folder, unless `file` already exists; never changes the active skin.

        @returns whether `file` exists afterwards.
    */
    bool installReferenceSkin(const juce::File& file);
```

Private addition:

```cpp
    /** The skin object over every captured path: each current value that differs when `changedOnly`, else every default. */
    [[nodiscard]] juce::var buildSkin(bool changedOnly) const;
```

- `buildDiff()` becomes `return buildSkin(true);` and `buildDefaults()` is `return buildSkin(false);`; `buildSkin()` is today's `buildDiff()` body, writing the default value instead of the current one when `changedOnly` is false and skipping nothing.
- `initialiseOnce()` calls `installReferenceSkin(skinsFolder.getChildFile(juce::String(defaultSkinName) + ".json"))` right after `captureDefaults()`, and a false return broadcasts the Warning `Reference skin could not be written to <full path>`.
- The class doc gains one sentence: "The skins folder holds a reference Default.json with every default value, installed when missing and never overwritten."

### `CommandInterpreter.cpp`

- The file-local `defaultSkinName` is replaced by `SkinManager::defaultSkinName`.
- `runSkinLoad()` matches Default with `equalsIgnoreCase`, takes `const auto reset = skins.countChangedValues()` before `resetToDefaults()`, and broadcasts `Skin 'Default' loaded: <reset> values reset`.
- `runSkinSave()` refuses a name equal to Default in any case with the Error `Default is the built-in skin; save under another name`, before resolving a file.
- `runSkinReload()` is unchanged.

### Checkboxes

- [x] Add to `SkinManagerTests.cpp` first, "the reference skin holds every default": from the defaults, change `top` by 3, `installReferenceSkin()` to a temp `Default.json` returns true, and the parsed file holds `top` at its default and a `Colours.Background_1` entry.
- [x] Add "an existing reference skin is left alone": a temp `Default.json` holding `{}` still holds `{}` after `installReferenceSkin()`, which returns true.
- [x] Add to `CommandInterpreterTests.cpp` first, before the history cases, "Default cannot be saved over": `skin.save default` logs an Error and creates no file in the temp skins folder.
- [x] Add "loading Default reports what it reset": from the defaults, `config.Edge.TextEntry_Margin.top = 9` then `skin.load Default` leaves `Skin 'Default' loaded: 1 values reset` as the last line and `top` back at its default.
- [x] Implement the `SkinManager` and `CommandInterpreter` changes.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Update `docs/plugin-vision.md` §14.1's **Skin folder** bullet to end: "a full reference `Default.json` is installed there when missing, saving over it is refused, and `skin.load Default` resets to the built-ins rather than reading it."
- [x] Add *Reference skin* to `docs/glossary.md`: "`Default.json` in the skins folder: every default value written out to read and copy from, installed when missing; loading Default resets to the built-ins rather than reading it."
- [x] Append to `docs/human-documentation/src/Graphics/Configs/SkinManager.md` "## Why a reference skin is installed" — "A saved skin holds only differences, so the developer wanted the full defaults installed as a file to read and copy from."
- [x] Commit `feat(skins): install a reference Default skin and protect its name`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from the visual fixes plan and mark it active.
