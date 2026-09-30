# ColorManager

## Related docs
- Module doc: [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md) — the Manager pattern and the split→consolidate reversal this file was on the winning side of.
- [`docs/conventions.md`](docs/conventions.md) → "A Manager owns, vends, and loads/saves its own file format".
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §13 "Skin / Config System" — the system this file is the loading half of.
- Parsing helper: [`docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md).
- Every colour field in the Graphics configs resolves through this class — see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).

## Role
Owns the plugin's colour palette as a `Type` → `juce::Colour` map, and loads skin overrides onto it from JSON.

## Design reasoning

**The enum is the palette, and it is semantic rather than literal.** Names are roles (`Background_1`, `Text_header`, `Foreground_2`, `Selected`), not colours. That is what makes a skin possible: a skin file re-points roles, and every widget that asked for a role follows automatically without knowing what changed.

**`Transparent` is a role too, and deliberately not importable.** It is alpha-0, and pointing a config's colour field at it means **"don't draw this."** That is how `TuningPanelComponent` is made invisible without a special case in the painting code — see [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md). Note that `Transparent` is **absent from the skin-import name map** in `applyGraphicsObject()`, while every other role is present: a skin cannot set anything to transparent. This was a deliberate call pending a decision on whether skin files should carry alpha at all.

**Defaults live in the constructor, not in a file.** The palette is fully populated before any file is read, so the plugin has a complete, correct look with no skin present. Loading is therefore always an *override* pass, never an initialization — and a partial or malformed skin degrades to "some roles overridden, the rest at their defaults" rather than to a broken UI.

**Missing or unparseable input leaves the map untouched**, and each failure path logs with a `ColorManager:`-prefixed message. This is why [`JsonFileLoader`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md) deliberately does not log — the wording belongs to whoever owns the format.

**Skin colours are RGB only.** `applyGraphicsObject()` reads exactly six hex characters (`RR`,`GG`,`BB`); anything shorter is skipped with a warning. There is no alpha channel in the skin format today, which is the mechanical counterpart of the `Transparent` decision above.

## History & evolution

**This is day-one code.** Born as `ColourManager` in the old repository's `Source/Graphics/` on **2025-10-26** (`9f210f0`, "Basic panel & button test with custom paint functions") — the project's first commit with real content. The interface came first, and the colour system came with it.

**Moved, then renamed — two separate events.** It was relocated to `Core/Managers/` at the Projucer→CMake migration (`d01275f`, 2026-06-26). The **`ColourManager` → `ColorManager` rename** (British → American, along with `Colour_1` → `Color_1` and `colourMap` → `colorMap`) came separately in `cb3710c` "Standardise code conventions" — a blanket convention pass across 41 files (25 of them touched by the `Colour`→`Color` rename itself), not a decision about this class. The British spelling had survived roughly eight months.

**It absorbed `GraphicsImporter` (`f30ccf1`, 2026-07-12).** The skin-JSON loader had been a separate class since 2025-10-27 (`ae72bbf`), one day after the project began. The 2026-07-12 reversal dissolved it into this class, which is why `load()`/`loadFromString()`/`applyGraphicsObject()` live here now. The reasoning for that reversal — and the six-day-old split it undid — is in [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md); the short version is that one-file-per-Manager massively simplified the file structure, and the seam the split bought was not worth the file count.

**A skin-key spelling bug outlived the rename.** `717ba34` fixed a `ColorManager`/`GraphicsImporter` mismatch where the skin key was still `Colour_1` while the enum had become `Color_1` — silently dropping that one colour override. A direct consequence of renaming an enum that a *string* map also has to agree with; the header still warns about it, in the `/** */` block on `enum Type` itself — the enum has to be kept in agreement with both the constructor's default palette and `applyGraphicsObject()`'s name map, and the compiler checks neither. That warning had been a trailing `//` naming `loadFromString()` as the map's home, one level above where it actually lives; it was rewritten as a block and repointed at `applyGraphicsObject()` on 2026-07-26.

**The enum itself has barely changed since 2025** — the `Background_1` … `Transparent` set is essentially the original.

- 2026-09-30: the hand-written skin-name map was replaced by the generated `EnumNames` table, so a new role's skin name no longer has to be added by hand; `Transparent` is still refused.

## Open questions / friction with Plugin-vision

- **`save()` is a stub that reports success.** It takes a `juce::File`, ignores it, and returns `true`. A caller cannot distinguish "skin saved" from "nothing happened," which is worse than returning `false` would be. Skin *saving* is simply not built — [`docs/plugin-vision.md`](docs/plugin-vision.md) §13 assumes a round trip that currently only goes one way.
- **Skin alpha is unresolved.** The `Transparent`-non-importable decision was made *pending* a decision on whether skin files should support alpha at all. If they should, both the six-character hex parse and the name map need widening.
- **`get()` inserts on miss.** `colorMap[type]` is `std::map::operator[]`, so a `Type` somehow absent from the map would be silently created as a default-constructed `juce::Colour` — `PixelARGB { 0, 0, 0, 0 }`, i.e. *fully transparent*, not black — rather than flagged. That makes the failure worse than it sounds: the widget draws nothing at all instead of drawing something obviously wrong. Harmless while the constructor populates every enumerator, but it makes adding an enumerator without updating the constructor fail quietly — exactly the failure the header's `Type` block warns about.

## Reference

- `static ColorManager& getInstance()` — the singleton accessor (function-local static).
- Deleted copy constructor and copy assignment.
- `enum Type` — the 16 palette roles: `Background_1/2/3`, `Background_popup`, `Text_header/main/alt`, `Foreground_1/2/3`, `Selected`, `Black`, `White`, `Color_1`, `Textfield`, `Transparent`.
- `juce::Colour get(Type)` — vends a role's current colour.
- `void set(Type, juce::Colour)` — overrides one role.
- `bool load(const juce::File&)` — reads a skin file, delegating the parse to `JsonFileLoader::loadObject()`; logs and returns `false` on any failure.
- `bool loadFromString(const juce::String&)` — same, from JSON text; this is the path used for the embedded default skin, which works in every build config and when deployed because it ships inside the plugin binary.
- `bool save(const juce::File&)` — **unimplemented stub; always returns `true`.**
- `ColorManager()` *(private)* — populates `colorMap` with all 16 defaults.
- `bool applyGraphicsObject(const juce::var&)` *(private)* — walks `Graphics` → `Colours` in the parsed skin, maps each name to a `Type` via a static string map (which omits `Transparent`), parses `RRGGBB`, and applies it.
- `std::map<Type, juce::Colour> colorMap` *(private)* — the palette itself.

## Source files

**Documents this file:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/FileHandling/JsonFileLoader.h`](src/Core/FileHandling/JsonFileLoader.h)
- [`src/Core/FileHandling/JsonFileLoader.cpp`](src/Core/FileHandling/JsonFileLoader.cpp)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
