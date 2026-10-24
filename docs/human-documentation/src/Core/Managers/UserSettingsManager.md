# UserSettingsManager

## Related docs
- Module doc: [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md) — this is the class the split→consolidate reversal was performed *on*.
- [`docs/conventions.md`](docs/conventions.md) → "A Manager owns, vends, and loads/saves its own file format".
- Parsing helper: [`docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md).
- Defaults come from [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md).
- Contrast with preset content: [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md).

## Role
Owns **user-scoped preferences** — settings that belong to the person, not to a sound — and persists them as a small JSON file.

## Design reasoning

**The dividing line is "personal vs. musical," and it is the reason this class exists separately from the preset system.** `oversamplingFactor` is the clarifying example: a sound *can* be deliberately authored around a particular oversampling setting, but the setting itself is a machine/CPU preference and belongs to the user. Preset content goes through [`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md); anything the user would expect to survive *changing presets* belongs here.

**One getter/setter pair per field, not a bulk struct.** This is a deliberate, explicitly-overridden decision rather than a default (see History). It matches `ColorManager::get(Type)`/`set(Type, …)`'s per-key shape, and the stated reasoning is growth: preferences are expected to multiply, and a uniform per-field design scales identically whether there are three or thirty.

**Defaults are real values, not sentinels.** `editorWidth`/`editorHeight` default to `Constants::width`/`height`, so a fresh install with no settings file still opens at the documented 1300×700 reference. Loading is therefore an override pass over a valid state — the same design as [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)'s palette.

**Missing or unparseable input is not an error.** `load()` logs and returns `false`, leaving every field at its current value — indistinguishable, by design, from a fresh install that has never saved. Per-property reads use `getProperty(name, currentValue)`, so a *partial* file overrides only the keys it contains rather than resetting the rest.

**`save()` creates its own parent directory** rather than requiring every caller to know that a fresh install has no settings folder yet. Harmless when it already exists.

**Restoring the persisted editor size is not this class's job.** It owns and vends the value; [`PluginEditor`](docs/human-documentation/src/PluginEditor.md)'s constructor decides to apply it. The header states this explicitly — the Manager is a store, not an actor.

## History & evolution

**New to this repository** (`c6665ed`, 2026-07-05). There is no old-repo ancestor; user preferences did not exist as a concept before the resizes work needed to persist an editor size.

**It is the class the manager split→consolidate reversal happened to** — the fullest version of that story is in [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md), but this file is where both halves landed:

- **Split (`ff65816`, 2026-07-06).** Divided into a Manager (state + setters) and a `UserSettingsImporter` (JSON parsing), explicitly "matching the [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)/`GraphicsImporter` split." That commit was the *final* chapter of the component-manager consolidation plan.
- **Reversed (`f30ccf1`, 2026-07-12), six days later.** `UserSettingsImporter` and `UserSettings.h` were dissolved back into this class, which now loads and saves its own format directly through the shared [`JsonFileLoader`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md). The winning reasons: one file per Manager simplifies the file structure massively, and making configuration editable would have needed an "input surface" that under the split layout "would maybe mean another file."

**A rejected design inside that arc, worth keeping.** During the split, a **bulk `UserSettings` struct** with `setSettings(const UserSettings&)` was built — and **rejected by explicit developer override** in favour of the per-field setters this class still has, for future expandability. The struct was then dissolved entirely at the merge. So the per-field shape survived two opportunities to become a struct, which is stronger evidence of intent than the code alone shows.

## Open questions / friction with Plugin-vision

- **`oversamplingFactor` is owned here but §18 is locked elsewhere.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §18 settles the oversampling design (including that additive is exempt); this class currently stores a bare `int` with no validation, no enumerated set of legal factors, and no consumer wiring documented here. Worth reconciling when §18 is implemented.
- **The split's reopening condition still applies.** A future need for **multiple importers per file type** could reintroduce the Manager/Importer separation — the reversal is the current rule, not a permanent one.
- **No versioning on the settings file.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §11/§12 establish that *presets* carry a version stamp and that newer-version files are refused. User settings have no equivalent, so an older build reading a newer settings file silently takes whatever keys it recognizes. Probably acceptable for preferences, but it is undecided rather than decided.

## Reference

- `static UserSettingsManager& getInstance()` — singleton accessor (function-local static).
- Deleted copy constructor and copy assignment.
- `int getOversamplingFactor() const` / `void setOversamplingFactor(int)` — the oversampling preference.
- `int getEditorWidth() const` / `void setEditorWidth(int)` — persisted editor width.
- `int getEditorHeight() const` / `void setEditorHeight(int)` — persisted editor height.
- `bool load(const juce::File&)` — parses via `JsonFileLoader::loadObject()`, then reads each key with the current value as its fallback; logs and returns `false` if the file is absent, empty, or unparseable.
- `bool save(const juce::File&) const` — creates the parent directory, builds a `juce::DynamicObject` of the three fields, and writes it as JSON text.
- `UserSettingsManager() = default` *(private)*.
- `int oversamplingFactor = 1` *(private)*.
- `int editorWidth = Constants::width` *(private)*.
- `int editorHeight = Constants::height` *(private)*.

## Source files

**Documents this file:**
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Core/FileHandling/JsonFileLoader.h`](src/Core/FileHandling/JsonFileLoader.h)
- [`src/Core/FileHandling/JsonFileLoader.cpp`](src/Core/FileHandling/JsonFileLoader.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/Core/Serialization/PresetSerializer.cpp`](src/Core/Serialization/PresetSerializer.cpp)


## Keyboard navigation flag (2026-10-04)

Keyboard navigation mode is stored per host type, off by default in both, like the QWERTY toggle.

- 2026-10-24: `getDefaults()` added, so the default-value tests stop reading whatever settings file an earlier suite's editor loaded into the live instance.
