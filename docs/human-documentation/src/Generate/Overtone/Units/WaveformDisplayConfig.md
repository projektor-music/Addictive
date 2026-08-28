# WaveformDisplayConfig.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The component it configures: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- The sibling config it follows, including the one mistake it deliberately does not copy: [`docs/human-documentation/src/Generate/Overtone/Units/OutputSectionConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionConfig.md).
- Where the panel key resolves, and what it carries: [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md).
- The registry it is stored in: [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md).
- [`docs/conventions.md`](docs/conventions.md) — the config/key/factory triple and the key-naming rules.

## Role
Style data for a `WaveformDisplayComponent`: the panel it is drawn as, how its trace is stroked, and the options button and menu it opens. Six fields.

## Design reasoning

**It describes only what `PanelComponent` does not, and that is the design rather than an accident of the block being simple.** The block is drawn as a panel, so its background, outline, padding and per-axis flexibility all live on the `PanelConfig` its panel key resolves. Restating any of them here would create a second place the same appearance could be decided from — and the copy that lost would lose **silently**, because nothing would read it. What is here is the trace, and the button and menu that the panel knows nothing about either.

**That is not hypothetical: the sibling config next door has exactly that defect.** [`OutputSectionConfig`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionConfig.md) carries an `OutputSectionComponent_Padding` key, but `PanelComponent::getPaddingKey()` forwards the *PanelConfig's* key, which is `std::nullopt` for that panel — so the output module's authored 8px inset has never been applied and nothing surfaced it. This block's padding is registered on `WaveformDisplayPanel` instead, where the base class actually looks for it.

**The panel key is held as a CHILD KEY**, the way `OutputSectionConfig` and `OvertoneConfig` do it, so the component takes one key rather than two: `WaveformDisplayComponent` derives `PanelComponent` and passes `getPanelKey()` straight up to its base. That indirection is also what keeps block-specific numbers out of `PanelConfig`, which every panel in the plugin shares.

**No fixed-size fields**, for the same reason. The block flexes on both axes, that comes from the `PanelConfig`, and `PanelComponent` already forwards it — so there is deliberately nothing here for a `getFixedWidth()`/`getFixedHeight()` override to read.

**Co-located with its component rather than living in `Graphics/Configs/`.** That placement is the rule and not a convenience: `Graphics/Configs/Components` holds configs for *reusable* widgets, and this one configures a section-specific Unit that only the overtone generator builds. `OutputSectionConfig`, `HarmonicEditorConfig` and `OvertoneConfig` sit beside their own components for the same reason.

**The trace is 1.5px rather than the envelope curve's 2.** The line is 2048 points wide and can double back on itself within a single pixel column, where a thicker stroke fills in as a solid band instead of reading as a waveform. The envelope curve has no such crowding — it is monotone within each stage — so the two numbers differ for a reason rather than by drift.

**The menu key is a `MenuDropdownType` even though this block has no dropdown.** That is the config type `MenuListComponent` reads its whole row style from, so the key is borrowed for its list half and its trigger half — the trigger box's own background, outline, text and rounding — goes unread. Naming the key after the config type it resolves is what keeps `ConfigFactory`'s one-map-per-type rule intact; inventing a `MenuListType` would have meant a sixteenth map holding a subset of an existing one.

**The menu is registered at one column, where the preset browser allows six.** A preset library is browsed by scanning and the editor is far wider than it is tall, so spending width to keep options visible beats spending a scrollbar to hide them. This menu holds a handful of view and scale options rather than a library, and it opens **over the block's own trace** — so a wide list would cover the very thing being configured.

**The options button is 18px, against the envelope graph's fit button at 27.** That one is a fit action reached mid-drag and wants a comfortable target, and it sits in a corner an AHDSR curve has already fallen away from. This one is opened rarely and sits over a picture that reaches every corner, so it is sized to stay out of the way rather than to invite a click.

**Its colour keys duplicate roles the envelope graph's button and the preset browser's menu already resolve to, and they are still separate keys.** Rule 7 shares a colour key only between owners co-located by design, which a waveform display and a preset browser are not. Restyling one must not silently restyle the other — the same call [`OutputSectionComponent`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md) made against the envelope card's equivalents.

**`operator==` is defaulted, field by field**, so a whole config can be compared in one expression. It exists for the round-trip test: comparing getter by getter meant naming every field, and a field added later than the assertion was written went unchecked.

## History & evolution

**Created 2026-08-28**, alongside the component, as part of the chapter that turned the generator row's last placeholder into a real block. It is the fifteenth entry in `ConfigFactory`'s get/set set.

**Its round-trip test flips the trace thickness**, joining `AhdsrGraphConfig`, `EdgeConfig`, `HarmonicEditorConfig`, `OvertoneConfig` and `StateColorConfig` as a family that carries no fixed size and therefore cannot flip the `fixedWidth` sentinel every other family uses.

**Gained three fields on 2026-08-29**, when the scale menu was built: the options button's key, the menu's key, and the button's size. The class doc's "only the trace is described here" reasoning survived that unchanged — the three additions are all things `PanelComponent` knows nothing about, which is the same test the trace passed.

## Open questions / friction with Plugin-vision

- **The second scale mode added no field here, as expected.** Absolute mode's reference is computed from the declared harmonic defaults rather than authored, so there was nothing for this config to carry.
- **The view selector the menu is built to absorb is not represented.** It should need no new key either — a view is another group of leaves in the same menu — but that is a prediction, not a verified fact.
- **`WaveformDisplayPanel_OutlineAccent`, `_Selected` and `_BackgroundHover` are inherited from the placeholder and are unused by anything this block draws.** They are part of the `PanelConfig` contract every panel fills in, not decisions this block made.

## Reference

- `WaveformDisplayConfig(ConfigKeys::PanelType panelKey, ConfigKeys::StateColorType traceKey, float traceThickness, ConfigKeys::ButtonIconType optionsButtonKey, ConfigKeys::MenuDropdownType menuKey, int optionsButtonSize)`
- `getPanelKey()` — the `PanelConfig` this block is drawn as. Its background, outline, padding and per-axis flexibility are all this block's, reached through here.
- `getTraceKey()` — the reconstructed cycle's line colour.
- `getTraceThickness()` — trace stroke width in pixels.
- `getOptionsButtonKey()` — the icon button that opens the options menu.
- `getMenuKey()` — the options menu's row and list style. Only the config's list half is read.
- `getOptionsButtonSize()` — side length of the square options button, in pixels.
- `operator==` — defaulted, field by field.

**Registered as:** `WaveformDisplayConfig(WaveformDisplayPanel, WaveformDisplay_Trace, 1.5f, WaveformDisplayButtonIcon, WaveformDisplayMenuDropdown, 18)` under `ConfigKeys::WaveformDisplayComponent`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/WaveformDisplayConfig.h`](src/Generate/Overtone/Units/WaveformDisplayConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/OutputSectionConfig.h`](src/Generate/Overtone/Units/OutputSectionConfig.h)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
