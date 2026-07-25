# FontManager

## Related docs
- Module doc: [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → "General engineering conventions" → "Single owning collection per object type (the Manager/Factory pattern)".
- Sibling with the same shape and origin date: [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md).

## Role
Owns the plugin's five font aliases, each backed by an `.otf` compiled into `BinaryData`, and hands them out as ready `juce::Font` objects.

## Design reasoning

**Aliases, not typefaces.** Like [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)'s roles, the `Type` enum names *jobs* — [`Main`](docs/human-documentation/src/Tests/Main.md), `Header`, `Header_italic`, `Small`, `Icon` — not font families. Which physical weight backs each alias is documented in `res/Fonts/FONTS.txt`, deliberately outside the code, so swapping a face is a resource change rather than a code change.

**Fonts are loaded once, lazily, on first `get()`.** `loadFonts()` runs only when the map is empty. This matters because `juce::Typeface::createSystemTypefaceFor` is not free and the alternative — constructing typefaces at each use site — was the original behaviour and was explicitly fixed (see History).

**Everything is embedded, nothing is on disk.** All five faces come from `BinaryData`, so they work identically in every build configuration and after deployment, with no installation step and no missing-font fallback path to reason about. This is the same reasoning that makes [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)'s default skin an embedded string.

**`cleanup()` exists for shutdown ordering, not for memory.** A singleton holding JUCE `Font` objects can outlive JUCE's own graphics teardown; clearing the map explicitly gives the host a defined point to release them rather than relying on static-destruction order.

## History & evolution

**Day-one code, alongside `ColorManager`.** Created 2025-10-26 (`9f210f0`) in the old repository's `Source/Graphics/`, and moved to `Core/Managers/` at the CMake migration (`d01275f`, 2026-06-26). Its shape has changed less than any other Manager's.

**The one substantive change: load-once.** `bef5f43` (2025-10-30, "made FontManager load fonts only once & fixed italic font on PanelComponent") introduced the lazy-populate-then-cache behaviour that `get()` still has. The abandoned approach was re-creating typefaces per request; the same commit fixed the italic header font, which is why `Header_italic` is a first-class alias rather than a runtime style flag on `Header`.

**The `Icon` alias is the newest addition** (`a7d2200`, 2026-07-01). The Phosphor icon font was added as `res/Fonts/Icon.otf` (source and MIT licence kept under `res/Fonts/phosphor/`) to back the new [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md). It is a font alias rather than an image set because icons then inherit the same colour-role and sizing machinery as text, with no separate asset pipeline.

**Unlike `ColorManager`, this Manager never gained a file format.** It was untouched by the 2026-07 split→consolidate reversal — there is no font skin, so there was nothing to split or merge. That is why the "a Manager loads/saves its own format" rule in [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md) has no counterpart here.

## Open questions / friction with Plugin-vision

- **Fonts are not skinnable, and colours are.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §13's skin system currently reaches colours only. Whether a skin should be able to substitute a typeface is undecided; if it should, this class needs the `load()`/`loadFromString()` half `ColorManager` already has.
- **`TypeStrings` is unused.** The header carries a parallel `const char* TypeStrings[5]` array of alias names with no reader anywhere in `src/`. It looks like groundwork for the same string→enum mapping `ColorManager::applyGraphicsObject()` does for skins — i.e. the beginning of the font-skinning above — but nothing states that. Also note it is a **public non-static data member of a singleton**, and it carries a stray double semicolon.

## Reference

- `static FontManager& getInstance()` — singleton accessor (function-local static).
- Deleted copy constructor and copy assignment.
- `enum Type` — `Main`, `Header`, `Header_italic`, `Small`, `Icon`.
- `const char* TypeStrings[5]` — the alias names as strings; **currently unread** (see Open questions).
- `juce::Font get(Type)` — returns the alias's font, populating the whole map on first call.
- `void cleanup()` — clears the map, for controlled teardown.
- `FontManager() = default` *(private)*.
- `void loadFonts()` *(private)* — creates all five typefaces from `BinaryData`.
- `std::map<Type, juce::Font> fonts` *(private)* — the cache; emptiness is the "not loaded yet" flag.

## Source files

**Documents this file:**
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Tests/Main.cpp`](src/Tests/Main.cpp)
