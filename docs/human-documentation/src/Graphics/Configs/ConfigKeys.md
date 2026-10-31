# ConfigKeys

## Related docs
- [`docs/conventions.md`](docs/conventions.md) → "Config key & naming conventions" — the ten rules themselves, verbatim (mirrored again as a comment at the top of `ConfigKeys.h`). This file does not repeat the rules; it captures the reasoning behind them.
- [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) — the class that consumes these keys.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture these keys are the vocabulary for.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the close/minimize `StateColorType` sharing example used throughout this file.
- [`docs/glossary.md`](docs/glossary.md) — **Key**, **Co-located (owners)**, **Shared-concept prefix** terms.

## Role
Every `ConfigKeys::XxxType` enum in the plugin — the vocabulary of addressable style/config identities that [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) resolves and every component constructs from.

## Design reasoning

This file is deliberately reasoning-heavy: the naming rules themselves are short, but several of them encode non-obvious history that isn't visible just from reading the rule text in `conventions.md`.

**Alphabetical ordering (rule 1) solves three problems at once, not one.** Every enum, and the matching `ConfigFactory` maps, getters and setters, stay in strict alphabetical order. That serves:

1. **Fast visual lookup** in a long, ever-growing list — the ordinary reason to alphabetize anything.
2. **Mechanical lockstep** between `ConfigKeys.h`, `ConfigFactory.h` and `ConfigFactory.cpp`, so a missing or reordered entry in one file relative to the others is visible at a glance instead of needing a diff tool.
3. **Consistency** with the project's general convention that file and folder listings are kept alphabetical — one ordering rule applied uniformly, not a special case for this one enum.

**The `StateColorType` co-location rule (rules 6–9): a colour role may be addressed more coarsely than the component that owns it.** This is the key idea, and it is the one thing about this file that is not obvious from the rule text.

A "normal" config key's scope does not have to match the scope its *visual role* keys need. `HeaderButton_Background` moves that one visual role **up** to the parent owning both buttons (`Header`), while the owning `ButtonTextType` keys — `CloseButton`, `MinimizeButton` — stay separate. **Owning config keys never merge; only the colour-role key does.**

Two guards keep this from sprawling:

- **Sharing is allowed only for owners co-located *by design*** (rule 7) — never merely because their values happen to match today. `CloseButton`/`MinimizeButton` qualify because they are always header-mounted; `PresetBrowserMenuItem`/`PresetBrowserMenuDropdown` qualify because the dropdown owns and builds its rows.
- **Rule 8 makes the scope-raising reversible per field.** A field unique to one merged owner keeps its own key — e.g. `PresetBrowserMenuDropdown_ListBackground` — so if one member of a shared group ever needs to diverge on a single colour, the naming scheme already has somewhere to put it without unwinding the shared prefix.

Sharing applies at the colour-role level only, so font and sizing can still diverge freely. A true cross-*unrelated*-component palette — one `InteractiveBackground` reused by arbitrary non-co-located components — was explicitly left out of scope.

## History & evolution

**Extracted as its own header to break an include cycle (`a7d2200`, 2026-07-01).** Keys did not always live in a separate file. They were split out of `ConfigFactory` into `ConfigKeys.h` in the same commit that moved from per-config-type enums to the key system — *specifically* so that configs can hold child keys as fields (e.g. [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s header key) without a circular include back against the factory. That cycle-breaking is the whole reason this file exists as a standalone header rather than living on `ConfigFactory`. See [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md)'s History for the enum→key migration it was part of.

**The `StateColorType` co-location rule was settled in a dedicated grilling session** (2026-07-03, recorded in the 2026-07-02 state-color plan). The rule itself is described under Design reasoning; what matters historically is where it came from.

**It was not a reaction to observed duplication.** Before it, `CloseButton` and `MinimizeButton` each carried fully independent colour keys mirroring their separate `ButtonTextType` identities — and nothing was wrong with that. The session instead applied an already-established scoping idea to the newer colour-role layer, which is why the rule generalizes cleanly rather than reading as a one-off fix.

**The session's source input is lost.** The grilling material (`hamburger.txt`) is not in the working tree or any commit, so anything that session did not write into the plan is unrecoverable.

## Open questions / friction with Plugin-vision

- **Alphabetical ordering may not survive the future command system.** Typing `config.HeaderConfig...` interactively (Plugin-vision §10) might benefit from a different key ordering than strict alphabetical (e.g. grouped by usage frequency or subsystem). Not yet decided — alphabetical is confirmed useful today for lookup speed and cross-file sync, but isn't guaranteed to be the final answer once the command system exists.

## Reference

One line per **enum type**, not per individual value — `StateColorType` alone holds 76 of them; see naming rules 6–9 above for how those are structured, and rule 10 for `EdgeType`. Entry counts are as of 2026-07-30 and grow with the interface.

- `BoxSliderHorizontalType` (1 entry) — keys for [`BoxSliderHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md); today just the harmonic editor control bar's zoom/slope sliders.
- `BoxSliderVerticalType` (1 entry) — keys for [`BoxSliderVerticalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md); today just the harmonic grid's volume/phase sliders.
- `ButtonIconType` (1 entry) — keys for [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md); today just the preset browser's shared icon-button style.
- `ButtonTextType` (3 entries) — keys for [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md): header close/minimize buttons plus the tab buttons.
- `EdgeType` (2 entries, added 2026-07-30) — the shared box-model enum resolved via `ConfigFactory::getEdgeConfig()`; one entry per band per owner, per rule 10. Seeded with the preset browser's icon-button and dropdown margins, which are the first conversion's own keys — the enum was deliberately not left empty, so that the `BaseComponent` inset helper had a real key to be unit-tested against before any component consumed it.
- `HeaderType` (2 entries) — keys for [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md): the modulation and oscillator panel headers.
- `MenuDropdownType` (1 entry) — keys for [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md); today just the preset browser's dropdown.
- `MenuItemType` (1 entry) — keys for [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md); today just the preset browser's dropdown rows.
- `PanelType` (9 entries) — keys for `PanelConfig`: the harmonic border and content panels, main panel, modulation panel, oscillator panel, output-section panel, tab panels, tuning panel, and waveform-display panel.
- `StateColorType` (76 entries) — the shared colour-role enum resolved via `ConfigFactory::getStateColorConfig()`; grouped by owner prefix per rules 6–9 above, one entry per visual role per owner (or shared group).
- `TextLabelDraggableType` (3 entries) — keys for [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md): the general tuning field plus the octave and coarse-pitch variants.
- `TextLabelStaticType` (1 entry) — keys for [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md); today just the tuning field descriptor labels.
- `ViewportHorizontalType` (1 entry) — keys for [`ViewportHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md); today just the harmonic editor's horizontal viewport.
- `PresetType` (2 entries) — keys for [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md): the default browser and the main-window variant.
- `TuningType` (1 entry) — keys for [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md); today just the default tuning unit configuration.
**Two notes that apply to the whole file:**

- The enums are declared in `Graphics/Configs/ConfigKeys.h`, not `ConfigFactory.h`, specifically so configs can hold child keys as fields without a circular include back against the factory.
- The ten naming and ordering rules are mirrored verbatim as a comment at the top of `ConfigKeys.h`. **Keep that comment and `docs/conventions.md` in sync if a rule changes.** `ConfigFactory.cpp` carries only the *ordering* half of rule 1 above its first `emplace()`, not a second full copy — this doc and `docs/conventions.md` both claimed otherwise until 2026-07-30, when adding rule 10 sent a session looking for the third copy to update and found it had never existed.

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

## KeyboardScaleMenuDropdown (2026-10-03)

The keyboard strip's own dropdown key, so its menus open upward while the oscillator's scale menus stay unchanged.

## VoiceKeyboardButtonIcon (2026-10-03)

The voice section's latching computer-keyboard toggle.

## WaveformDisplayTextLabelStatic (2026-10-03)

The Scale and Time captions in the waveform display's bar.


## GlideOverlapButton_Text (2026-10-04)

`GlideOverlapButton_Text` exists so the Always/Overlap switch's label colour can differ from the voice toggles'.


## InsertSlotButtonIcon (2026-10-04)

`InsertSlotButtonIcon` and its margin and three colour keys style the insert slot's pop-out button.

## InsertSlotButtonIcon restyled (2026-10-31)

`InsertSlotButtonIcon` now uses the header button keys; its old margin and colour keys remain for `NodePopupButtonIcon` alone.
