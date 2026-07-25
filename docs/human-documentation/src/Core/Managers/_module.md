# Core/Managers — module doc

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → "A Manager owns, vends, and loads/saves its own file format" — the rule this folder's central reversal produced.
- [`docs/conventions.md`](docs/conventions.md) → "General engineering conventions" → "Single owning collection per object type (the Manager/Factory pattern)" — the shared shape; `ConfigFactory` in [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) is the same pattern applied in the Graphics folder.
- [`docs/glossary.md`](docs/glossary.md) — **Manager** term.
- Sibling helper the load/save half depends on: [`docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md).

## Role
The four singleton owners of state that is **global to the plugin and not parameter-shaped** — colors, fonts, the editor-wide scale step, and user preferences.

## Design reasoning

**One owning collection per object type.** Each Manager is the single place its kind of state lives, vended through a `get(Type)`-style accessor rather than copied around. This is the same principle [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) follows on the Graphics side, and it is the reason components never hold their own colours or fonts — they ask.

**A Manager owns, vends, *and* loads/saves its own file format.** This is the current rule, and it is the *outcome of a reversal* rather than the starting design (below). The generic "read → parse → validate it's a JSON object" boilerplate is shared via [`JsonFileLoader`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md); everything format-specific — which keys exist, what they mean, what a missing one implies — stays in the Manager that owns the format. `JsonFileLoader` deliberately does **not** log, so each Manager's failure wording stays its own.

**Per-field accessors, not bulk structs.** [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) exposes one getter/setter pair per preference rather than a `setSettings(const UserSettings&)`. A bulk struct was actually built and then **rejected by explicit developer override** during the split (`ff65816`), in favour of per-field setters matching `ColorManager::set()`'s shape — the reasoning being that preferences are expected to grow, and a uniform per-field design scales the same way at any count. The struct was dissolved entirely at the merge.

**Missing input is not an error.** Both file-backed Managers treat an absent or unparseable file as "stay at current values," matching a fresh install that has never saved anything. This is deliberate and stated in both headers.

## History & evolution

**Two of the four are the oldest code in the project.** `ColourManager` and [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md) were born on **day one** of the old repository (2025-10-26, `9f210f0`) in `Source/Graphics/` — the interface-first origin of the whole project. They moved to `Core/Managers/` at the CMake migration (`d01275f`). The **`ColourManager` → [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md) rename** (British → American) came later and separately, in `cb3710c` "Standardise code conventions," *not* as part of the move — the British spelling survived roughly eight months. The `Type` enum itself (`Background_1` … `Transparent`) is essentially unchanged since 2025.

**`GraphicsImporter` — born early, dissolved late.** The skin-JSON loader arrived 2025-10-27 (`ae72bbf`, "crude implementation… for handling graphics settings with .json files"), one day after the project started. It was carried into `Core/Importers/` at `d01275f`, and finally **dissolved into `ColorManager`** at `f30ccf1`.

### The split → consolidate reversal — this folder's defining decision

This is the clearest abandoned-approach/successor pair in `Core/`, and both sides are recorded.

**The split (`ff65816`, 2026-07-06).** Under the component-manager consolidation plan, `UserSettingsManager` was **split** into a Manager (state + per-field setters) and an Importer (JSON parsing), explicitly "matching the `ColorManager`/`GraphicsImporter` split." The stated benefit: **clearer seams** — each part independently editable.

**The reversal (`f30ccf1`, 2026-07-12) — six days later.** The resizes plan §5 undid it. `ColorManager` and `UserSettingsManager` now load and save their own format directly via the shared [`JsonFileLoader`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md) helper, and `GraphicsImporter`, `UserSettingsImporter`, and `UserSettings.h` were **all dissolved into their owning Managers**.

**Why the successor won — two reasons, both the developer's own:**
1. **File-structure cost.** One file per Manager "simplifies the file structure massively." The seam benefit was real but not worth the file count.
2. **A growth pressure the split made worse.** Making configuration *editable* needs an "input surface," and under the seam-split layout that "would maybe mean another file" — so the split was actively pushing toward more files precisely where the design was heading. _(This is the same config-growth ↔ manager-consolidation link recorded in [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)'s History.)_

**The reversal is not settled, and the reopening condition is named.** The developer's own framing: the split fought Core's own segmented-systems legibility, which he recognized almost immediately — but a **future need for multiple importers per file type** could reintroduce it. So "one file per Manager" is the current rule, not a permanent one.

**The two newest Managers are inventions of this repo.**
- **`UserSettingsManager`** (`c6665ed`, 2026-07-05) — user-scoped preferences as distinct from preset content. It is the class the split/merge arc above was performed *on*.
- **`GlobalScaleManager`** (resizes plan) — the scale-step ladder (`f86ec7a`) plus the editor-wide downscale step (`2daaa59`, 2026-07-12). It arrived **late in a five-commit correctness arc** and ultimately replaced a per-component local mechanism entirely; see [`docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) for that reversal, which is the second-largest in this folder.

## Open questions / friction with Plugin-vision

- **The singleton choice is provisional, and the two halves of it have different confidence.** For `ColorManager`/`FontManager` the developer does **not recall** the reasoning — they are the pattern of their time (day-one code), and everything since has matched them. For **[`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) he is actively doubtful**: it was an **AI-suggested decision he accepted on trust**, and he now reads it as "a bit much for 1 value" given it holds editor-lifetime state that [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) could simply own. → Treat the singleton posture here as **provisional-pending-demo**, and specifically flag `GlobalScaleManager` as a candidate to become editor-owned.

  > **✅ RECOVERED 2026-07-25 from the ChatGPT export — and the answer weakens the pattern rather than justifying it.** The origin is a single exchange on **2025-10-26** (thread "Additive synth project vault"), in which the developer wrote: *"ok let's do design principles a bit cus I see a font manager coming up. Essentially I want one of those `getInstance()` functions for a font manager class so I can call it whenever and just store the font data in one place & call it in many places in the code. **I do recall that design having an actual design name also**."*
  >
  > Three things follow, none of which the code could have told us:
  > - **He arrived at the mechanism from the requirement, not from a pattern.** He described `getInstance()` before he had a name for it; the assistant supplied the *name* ("Singleton"), not the architecture. He was asking what the thing was called.
  > - **The origin is `FontManager` alone**, driven by a concrete need — fonts loaded once from binary data, used across many components. `ColorManager` inherited the shape **by precedent**, not by a fresh decision.
  > - **There was never a deliberate stance on global state.** It was the shape that fit "load once, use everywhere."
  >
  > **So the singleton posture has no architectural argument defending it** — which makes the "provisional" reading above *stronger*, not weaker. A future refactor should treat it as a 2025 convenience choice that propagated, not as settled principle. Full triage: `docs/extra/2026-07-25_chatgpt-export-triage.md` (volatile — this summary is the durable record).

- **Skin saving is unbuilt.** `ColorManager::save()` is an unimplemented stub. [`docs/plugin-vision.md`](docs/plugin-vision.md) §13's skin system assumes a round trip that does not exist yet.

## Reference

- [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md) — the colour palette; the only Manager that loads from embedded binary data by default.
- [`docs/human-documentation/src/Core/Managers/FontManager.md`](docs/human-documentation/src/Core/Managers/FontManager.md) — the five font aliases, loaded once.
- [`docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) — the single editor-wide downscale step.
- [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) — user-scoped preferences (oversampling factor, editor size).

## Source files

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Core/Managers/GlobalScaleManager.h`](src/Core/Managers/GlobalScaleManager.h)
- [`src/Core/Managers/GlobalScaleManager.cpp`](src/Core/Managers/GlobalScaleManager.cpp)
- [`src/Core/FileHandling/JsonFileLoader.h`](src/Core/FileHandling/JsonFileLoader.h)
- [`src/Core/FileHandling/JsonFileLoader.cpp`](src/Core/FileHandling/JsonFileLoader.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)
