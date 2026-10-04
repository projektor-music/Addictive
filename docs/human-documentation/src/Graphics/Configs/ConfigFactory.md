# ConfigFactory

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — why the setters exist ahead of a decided command-system mechanism, and the `StateColorConfig` fallback design this factory vends.
- [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md) — the key vocabulary this factory resolves.
- [`docs/conventions.md`](docs/conventions.md) → "Ownership — `ConfigFactory`" and "Known exception to rule 1" — the singleton pattern and the one documented out-of-order `emplace()` call.
- [`docs/glossary.md`](docs/glossary.md) — **ConfigFactory**, **Config**, **Key** terms.

## Role
The singleton store of every config instance in the plugin, one `std::map<KeyType, ConfigType>` per config type, vended by key — the concrete class the "tree of references, not objects" model from `src/Graphics/_module.md` resolves through, and the Graphics-side instance of the codebase's general "single owning collection per object type" pattern (`docs/conventions.md`, shared with [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)/[`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)).

## Design reasoning

**[`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) is accessed through this same factory rather than a separate one, deliberately.** Even though `StateColorConfig` is structurally different from every other config here — referenced *by* other configs as a shared colour-role lookup, not owned by one widget type, and living in `Configs/Shared/` rather than mirroring `Components/`/`Units/` — it's still fundamentally "a key resolves to a value" like everything else on `ConfigFactory`. A separate factory for it was considered and rejected as an arbitrary second singleton with no real benefit over keeping one factory for every key-to-config lookup in the system.

## History & evolution

The reactive→proactive origin of *why configs exist* lives in [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md); this section covers the factory class's own shape decisions.

**The singleton+map shape was pattern-matched, not weighed against alternatives.** The developer adopted a singleton because he likes the concept — "a thing that lives somewhere that I can call & get information from," an analogy for a runtime database — and because `ColorManager`/`FontManager` already had exactly that shape, so the factory followed the grain. It is explicitly *not* a settled choice: the multi-instance / per-skin hazard (one global factory can't cleanly hold two different skins at once) is acknowledged as a real potential issue, and DI or a [`PluginEditor`](docs/human-documentation/src/PluginEditor.md)-owned factory are on the table if the singleton hits limits. Recorded as current-rationale-pending-demo, consistent with the project's go-&-fix-later posture (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)'s History and [`docs/plugin-vision.md`](docs/plugin-vision.md) §1).

**Abandoned: one hand-written `enum class Panel { Main, Tab, Modulator }` per config type (2026-06-27 → `a7d2200`, 2026-07-01).** The first `ConfigFactory` shape carried a bespoke enum per config type on the factory itself. It was superseded by the key-based [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md) system, which also (a) extracted `ConfigKeys.h` into its own header specifically to break the `Config` ↔ `ConfigFactory` include cycle keys would otherwise create, and (b) merged the configs into header-only value objects — which is why `ConfigFactory.cpp` is to this day the *only* `.cpp` under `Configs/`.

**Abandoned: configs embedding child configs by value (2026-06-27 → `a7d2200`).** [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md) originally held a [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) *by value*. Replaced by configs holding child **keys**, because editing one shared config in place should restyle the whole tree — which by-value embedding defeats, since every owner carries its own copy. This is the same one-instance-per-key principle that killed the shared-style-layer idea (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)).

**Why config fields are private, non-`const`, with getters — a C++ constraint, not a style preference.** `ConfigFactory` stores configs in `std::map` and writes them with `insert_or_assign`, which requires the value type to be copy-assignable; **any `const` member deletes the copy-assignment operator** and breaks the map. Non-`const` private fields keep the compiler-generated assignment while still hiding writes behind the getter interface. (Two smaller rules share this root: `[[nodiscard]]` on every getter, since discarding a getter's result is always a mistake; and members named `floating`/`header`/`outline` rather than `isFloating`/`hasHeader`/`hasOutline`, purely because C++ forbids a member and a method sharing a name.)

**The `const XConfig&` components hold — the skin-reload model.** The mechanism is real and already load-bearing: because a component holds a *reference* and reads through it on every `paint()`, replacing a config's value propagates to every reader on the next frame, with no per-component wiring and no invalidation protocol. `insert_or_assign` assigns into the existing map node, so the reference stays valid while its value changes. The reference-holding convention, and the setters that exist here ahead of any caller, exist to make that work.

> **⚠ The entry point does not exist yet.** This doc previously described a `ConfigFactory::initialize()` that "rebuilds every config in place" on a skin change — **there is no such method**, in this class or anywhere else, and there never has been in this repository. Configs are populated exactly once, in the private constructor; nothing rebuilds them. The half that is built is the *propagation*; the half that is missing is anything that would trigger it. Corrected 2026-07-26, when writing this class's header contract ("populated once, in the private constructor — nothing is lazily built") contradicted the paragraph above it. `docs/lessons.md` carries the same phantom method in its 2026-06-27 entry, and that entry is a *recommendation* rather than a description, which is probably how the confusion started.

## Reference

Every member of `ConfigFactory`, one line per config type (getter + setter + backing map are the same mechanical shape 17 times over, so grouped together rather than listed as 51 separate lines):

- `static ConfigFactory& getInstance()` — singleton accessor, same pattern as `ColorManager`/`FontManager`.
- `ConfigFactory(const ConfigFactory&) = delete`, `operator=(const ConfigFactory&) = delete` — non-copyable singleton.
- `ConfigFactory()` *(private)* — constructs and populates every map's entries; the `stateColorConfigs.emplace(…)` list lives here, 76 entries as of 2026-07-26.
- **BoxSliderHorizontalConfig**: `getBoxSliderHorizontalConfig(key)` / `setBoxSliderHorizontalConfig(key, config)`, backed by `boxSliderHorizontalConfigs`.
- **BoxSliderVerticalConfig**: `getBoxSliderVerticalConfig(key)` / `setBoxSliderVerticalConfig(key, config)`, backed by `boxSliderVerticalConfigs`.
- **ButtonIconConfig**: `getButtonIconConfig(key)` / `setButtonIconConfig(key, config)`, backed by `buttonIconConfigs`.
- **ButtonTextConfig**: `getButtonTextConfig(key)` / `setButtonTextConfig(key, config)`, backed by `buttonTextConfigs`.
- **EdgeConfig**: `getEdgeConfig(key)` / `setEdgeConfig(key, config)`, backed by `edgeConfigs`. Added 2026-07-30 and **deliberately unpopulated** — its two keys exist so the layout helper can be tested against a real key, but their values belong to the first component conversion, so `getEdgeConfig()` throws for both until then. That is the same contract every other family already carries for an unpopulated key, not a special case.
- **HeaderConfig**: `getHeaderConfig(key)` / `setHeaderConfig(key, config)`, backed by `headerConfigs`.
- **MenuDropdownConfig**: `getMenuDropdownConfig(key)` / `setMenuDropdownConfig(key, config)`, backed by `menuDropdownConfigs`.
- **MenuItemConfig**: `getMenuItemConfig(key)` / `setMenuItemConfig(key, config)`, backed by `menuItemConfigs` (constructed before `menuDropdownConfigs` — the one documented out-of-alphabetical-order exception, see `conventions.md`).
- **PanelConfig**: `getPanelConfig(key)` / `setPanelConfig(key, config)`, backed by `panelConfigs`.
- **TextLabelDraggableConfig**: `getTextLabelDraggableConfig(key)` / `setTextLabelDraggableConfig(key, config)`, backed by `textLabelDraggableConfigs`.
- **TextLabelStaticConfig**: `getTextLabelStaticConfig(key)` / `setTextLabelStaticConfig(key, config)`, backed by `textLabelStaticConfigs`.
- **ViewportHorizontalConfig**: `getViewportHorizontalConfig(key)` / `setViewportHorizontalConfig(key, config)`, backed by `viewportHorizontalConfigs`.
- **PresetBrowserConfig**: `getPresetBrowserConfig(key)` / `setPresetBrowserConfig(key, config)`, backed by `presetBrowserConfigs`.
- **TuningConfig**: `getTuningConfig(key)` / `setTuningConfig(key, config)`, backed by `tuningConfigs`.
- **StateColorConfig**: `getStateColorConfig(key)` / `setStateColorConfig(key, config)`, backed by `stateColorConfigs`.

**Two notes that apply to all 14:**

- They are declared in the same alphabetical order as the key enums in [`ConfigKeys.h`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md), which is what keeps the three files mechanically in lockstep.
- **A setter exists for every type, and none is called anywhere yet** — deliberate groundwork for the skin and live-command systems; see `_module.md`'s Open questions.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)

## The keyboard strip's menus and caption (2026-10-03)

`KeyboardScaleMenuDropdown` copies `MusicalScaleMenuDropdown` with `opensUpward` set, and the strip's lowest note is now 12.

## The voice section's third row (2026-10-03)

`VoiceKeyboardButtonIcon` takes the voice toggles' colours, and the voice section narrows to 166px with 22px rows and 3px gaps so three rows fit.

## The waveform display's bar (2026-10-03)

`WaveformDisplayMenuDropdown` now styles the two option dropdowns, and the display's entry gains its caption key and bar widths.

## Display bar and amp envelope card width (2026-10-04)

The waveform display's Scale and Time captions are centred in their cells, and the view name gets an 8px `labelInset`.
The amp envelope card and its panel shrink from 420 to 357px, and the modulator rack takes the freed space, because the shorter time fields no longer need the room and the modulation cards do (the developer's reasoning).


## Descriptor labels and the Always/Overlap switch (2026-10-04)

Every descriptor label uses Text_main so they all read alike, and the Always/Overlap switch has its own text key so Legato and Scaled keep theirs.


## The insert slot's pop-out button (2026-10-04)

The insert slot's pop-out button reuses the LFO's pop-out colours under its own keys.
