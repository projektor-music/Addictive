# ConfigKeys

## Related docs
- [`docs/conventions.md`](docs/conventions.md) → "Config key & naming conventions" — the nine rules themselves, verbatim (mirrored again as a comment at the top of `ConfigKeys.h` and above the first `emplace()` in `ConfigFactory.cpp`). This file does not repeat the rules; it captures the reasoning behind them.
- [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) — the class that consumes these keys.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture these keys are the vocabulary for.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the close/minimize `StateColorType` sharing example used throughout this file.
- [`docs/glossary.md`](docs/glossary.md) — **Key**, **Co-located (owners)**, **Shared-concept prefix** terms.

## Role
Every `ConfigKeys::XxxType` enum in the plugin — the vocabulary of addressable style/config identities that [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) resolves and every component constructs from.

## Design reasoning

This file is deliberately reasoning-heavy: the naming rules themselves are short, but several of them encode non-obvious history that isn't visible just from reading the rule text in `conventions.md`.

**Alphabetical ordering (rule 1) solves three problems at once, not one.** Every enum, and the matching `ConfigFactory` maps/getters/setters, stay in strict alphabetical order. This was confirmed to serve: (1) fast visual lookup in a long, ever-growing list — the same reason any long list benefits from alphabetizing; (2) keeping `ConfigKeys.h`, `ConfigFactory.h`, and `ConfigFactory.cpp` mechanically in lockstep, so a missing or reordered entry in one file relative to the others is immediately visible rather than needing a diff tool to catch; and (3) consistency with the project's general convention that file/folder listings are themselves kept alphabetical — one ordering rule applied uniformly rather than a special case for this one enum.

**The `StateColorType` co-location/sharing rule (6–9) came from applying an already-established scoping idea to a newer part of the system, not from observing duplication and reacting to it.** Before this rule existed, `CloseButton` and `MinimizeButton` each had their own fully independent `StateColorType` keys, mirroring their separate `ButtonTextType` identities one-for-one. The actual design move was recognizing that a "normal" (non-colour) config key's scope doesn't have to be the same as the scope its *visual role* keys need — colour-role addressability can be deliberately coarser than component addressability. `HeaderButton_Background` moves the scope of that one visual role **up** to the parent that owns both buttons (`Header`), rather than leaving it pinned to each individual button the way the owning `ButtonTextType` keys still are. The owning config keys (`CloseButton`, `MinimizeButton`) never merge — only the colour-role key does, and only where the owners are permanently co-located by design (rule 7). Rule 8's carve-out (a field unique to one merged owner keeps its own key name, e.g. `PresetBrowserMenuDropdown_ListBackground`) exists specifically so this scope-raising is reversible per field: if a button in a shared group ever needs to diverge on one specific colour, the naming scheme already has a place for that key to live without unwinding the whole shared prefix.

## History & evolution

**Extracted as its own header to break an include cycle (`a7d2200`, 2026-07-01).** Keys did not always live in a separate file. They were split out of `ConfigFactory` into `ConfigKeys.h` in the same commit that moved from per-config-type enums to the key system — *specifically* so that configs can hold child keys as fields (e.g. [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s header key) without a circular include back against the factory. That cycle-breaking is the whole reason this file exists as a standalone header rather than living on `ConfigFactory`. See [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md)'s History for the enum→key migration it was part of.

**The `StateColorType` co-location/sharing rule was settled in a dedicated grilling session (2026-07-03, recorded in the 2026-07-02 state-color plan).** It did not come from observing duplication and reacting to it — it came from applying an already-established scoping idea to the newer colour-role layer: a colour role's addressability can be deliberately *coarser* than a component's. Before the rule, `CloseButton` and `MinimizeButton` each had fully independent colour keys mirroring their separate `ButtonTextType` identities; the move was recognizing they are **permanently co-located by design** (always header-mounted) and so may share one `HeaderButton_*` colour role, while their *owning* config keys stay separate. Crucially the sharing is allowed only for owners co-located by design, **never merely because their values happen to match today** — and only at the colour-role level, so font/sizing can still diverge. The second confirmed case is `PresetBrowserMenuItem` / `PresetBrowserMenuDropdown` sharing `PresetBrowserMenu_*` (the dropdown owns and builds its rows). Rule 8's carve-out (a field unique to one merged owner keeps its own key, e.g. `PresetBrowserMenuDropdown_ListBackground`) makes the scope-raising reversible per field. A true cross-*unrelated*-component shared palette (one `InteractiveBackground` reused by arbitrary non-co-located components) was explicitly left out of scope. The source grilling input for this session (`hamburger.txt`) is itself lost — not in the working tree or any commit — so anything that session didn't write into the plan is unrecoverable.

## Open questions / friction with Plugin-vision

- **Alphabetical ordering may not survive the future command system.** Typing `config.HeaderConfig...` interactively (Plugin-vision §10) might benefit from a different key ordering than strict alphabetical (e.g. grouped by usage frequency or subsystem). Not yet decided — alphabetical is confirmed useful today for lookup speed and cross-file sync, but isn't guaranteed to be the final answer once the command system exists.

## Reference

Every `ConfigKeys::XxxType` enum, one line each (one line per **type**, not per individual value — `StateColorType` alone has 61 entries; see its own naming rules 6–9 above for how those are structured):

- `BoxSliderHorizontalType` (1 entry) — keys for [`BoxSliderHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md); today just the harmonic editor control bar's zoom/slope sliders.
- `BoxSliderVerticalType` (1 entry) — keys for [`BoxSliderVerticalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md); today just the harmonic grid's volume/phase sliders.
- `ButtonIconType` (1 entry) — keys for [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md); today just the preset browser's shared icon-button style.
- `ButtonTextType` (3 entries) — keys for [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md): header close/minimize buttons plus the tab buttons.
- `HeaderType` (2 entries) — keys for [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md): the modulation and oscillator panel headers.
- `MenuDropdownType` (1 entry) — keys for [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md); today just the preset browser's dropdown.
- `MenuItemType` (1 entry) — keys for [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md); today just the preset browser's dropdown rows.
- `PanelType` (6 entries) — keys for `PanelConfig`: the harmonic border/content panels, main panel, modulation panel, oscillator panel, tab panels.
- `StateColorType` (61 entries) — the shared colour-role enum resolved via `ConfigFactory::getStateColorConfig()`; grouped by owner prefix per rules 6–9 above, one entry per visual role per owner (or shared group).
- `TextLabelDraggableType` (3 entries) — keys for [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md): the general tuning field plus the octave and coarse-pitch variants.
- `TextLabelStaticType` (1 entry) — keys for [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md); today just the tuning field descriptor labels.
- `ViewportHorizontalType` (1 entry) — keys for [`ViewportHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md); today just the harmonic editor's horizontal viewport.
- `PresetType` (2 entries) — keys for [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md): the default browser and the main-window variant.
- `TuningType` (1 entry) — keys for [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md); today just the default tuning unit configuration.
- Declared in `Graphics/Configs/ConfigKeys.h`, not `ConfigFactory.h`, specifically so configs can hold child keys as fields without a circular include against the factory.
- The nine naming/ordering rules are mirrored verbatim as a comment at the top of this file and above the first `emplace()` in `ConfigFactory.cpp` — keep both comments and `docs/conventions.md` in sync if a rule changes.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h`](src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h)
- [`src/Graphics/Configs/Components/BoxSliderVerticalConfig.h`](src/Graphics/Configs/Components/BoxSliderVerticalConfig.h)
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
- [`src/Graphics/Configs/Components/ViewportHorizontalConfig.h`](src/Graphics/Configs/Components/ViewportHorizontalConfig.h)
