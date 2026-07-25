# JsonFileLoader

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → "A Manager owns, vends, and loads/saves its own file format" — this helper is the *shared* half of that rule.
- Its two callers: [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md) and [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md).
- The reversal that created it: [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).

## Role
Stateless helper holding the "read → parse → confirm it's a JSON object" boilerplate that every Manager's own `load()`/`loadFromString()` would otherwise repeat.

## Design reasoning

**It exists to make consolidation affordable.** When the Manager/Importer split was reversed and each Manager took back responsibility for its own file format, the *generic* part of that responsibility — open the file, check it is non-empty, parse it, verify the result is an object — would have been duplicated into every Manager. This class is what made "each Manager loads its own format" cost one line per Manager instead of a dozen. It is the smallest piece of the reversal and the reason the reversal did not simply trade one duplication for another.

**It deliberately does not log, and that is the whole boundary.** Failure-message wording is Manager-specific — `"ColorManager: File does not exist, is empty, or could not be parsed: …"` reads very differently from `"UserSettingsManager: … using defaults"`, and the second says something the first does not. So this class returns `std::nullopt` and stays silent; the caller decides what the absence *means* and says so. That split — generic mechanism here, semantics at the caller — is why it can be shared at all.

**`std::optional` rather than a bool-plus-out-parameter or an exception.** The three failure modes it distinguishes (absent, empty, not-an-object) all collapse to the same caller response — "keep current values" — so there is nothing to gain from separating them, and the optional makes the success path unwrappable without a second check.

**Two entry points because there are two sources.** `loadObject()` covers real files; `parseObject()` covers JSON text already in memory, which is the path [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md) uses for the embedded default skin that ships inside the plugin binary. `loadObject()` is implemented in terms of `parseObject()`, so the object-validation rule cannot drift between them.

**An empty file is treated as absent, not as invalid.** `getSize() == 0` short-circuits before parsing — a zero-byte settings file behaves like a fresh install rather than like corruption.

## History & evolution

**Created by the manager merge (`f30ccf1`, 2026-07-12), and `Core/FileHandling/` was created with it.** Both are consequences of the same reversal: dissolving `GraphicsImporter`, `UserSettingsImporter`, and `UserSettings.h` into their owning Managers left a shared remainder that belonged to neither, so it became a folder of its own.

**There is no abandoned predecessor.** Before the merge, this logic lived twice — once inside `GraphicsImporter` and once inside `UserSettingsImporter` — as ordinary inline code rather than as a shared helper. So the history here is not "A replaced B" but "two copies became one," and the interesting decision is the one recorded above: what *not* to share (logging, and therefore meaning).

**It is the only current resident of `Core/FileHandling/`,** which is why that folder has no module doc of its own. The folder was named for a category the developer expects to grow — Core's stated through-line is "paths to the outside," and file reading is one of them — rather than for this one class. See [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).

## Open questions / friction with Plugin-vision

- **JSON-only, in a folder named for file handling generally.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §12's serialization work and §13's skin system both imply more file traffic, not all of it JSON — presets already go through XML via [`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md), which does **not** use this helper. If `FileHandling/` is meant to be the general home for reading things off disk, the boundary between it and `Serialization/` is currently drawn by format rather than by role, and that may not hold.
- **No write-side counterpart.** Each Manager hand-rolls its own save — [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) builds a `DynamicObject` and calls `replaceWithText`, including the create-the-parent-directory step, and [`ColorManager::save()`](docs/human-documentation/src/Core/Managers/ColorManager.md) is an unimplemented stub. If skin saving is ever built, the directory-creation and write boilerplate will exist in two places and this class is the obvious home for it.

## Reference

Both members are `static`; the class holds no state and is never instantiated.

- `static std::optional<juce::var> loadObject(const juce::File&)` — returns `std::nullopt` if the file does not exist, is zero bytes, or does not parse to a JSON object; otherwise the parsed `var`. Delegates the parse to `parseObject()`.
- `static std::optional<juce::var> parseObject(const juce::String&)` — returns `std::nullopt` unless `juce::JSON::parse` yields something for which `isObject()` holds.

## Source files

**Documents this file:**
- [`src/Core/FileHandling/JsonFileLoader.h`](src/Core/FileHandling/JsonFileLoader.h)
- [`src/Core/FileHandling/JsonFileLoader.cpp`](src/Core/FileHandling/JsonFileLoader.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/Core/Serialization/PresetSerializer.cpp`](src/Core/Serialization/PresetSerializer.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)
