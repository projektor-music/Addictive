# WaveformDisplayConfig.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The component it configures: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- The sibling config it follows, including the one mistake it deliberately does not copy: [`docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md).
- The config its view key resolves, and where the trace style went: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md).
- Where the panel key resolves, and what it carries: [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md).
- The registry it is stored in: [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md).
- [`docs/conventions.md`](docs/conventions.md) — the config/key/factory triple and the key-naming rules.

## Role
Style data for a `WaveformDisplayComponent`: the panel it is drawn as, which three views it hosts, the options button and menu it opens, the label naming the current view, and the time-base options the menu offers. Eleven fields.

## Design reasoning

**It describes only what `PanelComponent` does not, and that is the design rather than an accident of the block being simple.** The block is drawn as a panel, so its background, outline, padding and per-axis flexibility all live on the `PanelConfig` its panel key resolves. Restating any of them here would create a second place the same appearance could be decided from — and the copy that lost would lose **silently**, because nothing would read it. What is here is the chrome the panel knows nothing about: the button, the menu, and which view to build.

**Nothing about the trace is here either, and that is the same rule applied one level down.** The block hosts a view and the view owns the picture, so line colours and thicknesses live on [`WaveformComputedViewConfig`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md) and [`WaveformMeasuredViewConfig`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md). What this config names is *which views to build*, as child keys — the same shape as the panel key beside it, and **one per view the block can show**.

**The time options are here rather than on the measured view's config, and the split is the point.** The view knows how to draw a window of any length; **which** lengths a user may pick between is a menu decision, and the menu belongs to the block. The four values are 5, 10, 20 and 50 ms — one cycle of a 20 Hz fundamental at the top, and about 220 samples at 44.1 kHz at the bottom, below which the trace becomes a handful of line segments.

**Every option must stay at or under `Constants::analysisMaxWindowMilliseconds`**, which is the ceiling the audio tap's ring was sized for. Exceeding it does not fail — it silently eats the history the trigger searches back through, which is exactly the kind of degradation that reads as a design choice. The view clamps as a backstop, but **this list is where the rule is actually kept**.

**The label's style is here for the same reason the button's is**: the label names the *current view*, and which view is current is the block's business, not any view's. `Small` at 11 px, because it names the picture rather than labelling a control — sized to be readable and ignorable at once.

**That is not hypothetical: the sibling config next door has exactly that defect.** [`OutputSectionConfig`](docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md) carries an `OutputSectionComponent_Padding` key, but `PanelComponent::getPaddingKey()` forwards the *PanelConfig's* key, which is `std::nullopt` for that panel — so the output module's authored 8px inset has never been applied and nothing surfaced it. This block's padding is registered on `WaveformDisplayPanel` instead, where the base class actually looks for it.

**The panel key is held as a CHILD KEY**, the way `OutputSectionConfig` and `OvertoneConfig` do it, so the component takes one key rather than two: `WaveformDisplayComponent` derives `PanelComponent` and passes `getPanelKey()` straight up to its base. That indirection is also what keeps block-specific numbers out of `PanelConfig`, which every panel in the plugin shares.

**No fixed-size fields**, for the same reason. The block flexes on both axes, that comes from the `PanelConfig`, and `PanelComponent` already forwards it — so there is deliberately nothing here for a `getFixedWidth()`/`getFixedHeight()` override to read.

**Co-located with its component rather than living in `Graphics/Configs/`.** That placement is the rule and not a convenience: `Graphics/Configs/Components` holds configs for *reusable* widgets, and this one configures a section-specific Unit that only the overtone generator builds. `OutputSectionConfig`, `HarmonicEditorConfig` and `OvertoneConfig` sit beside their own components for the same reason.

**The menu key is a `MenuDropdownType` even though this block has no dropdown.** That is the config type `MenuListComponent` reads its whole row style from, so the key is borrowed for its list half and its trigger half — the trigger box's own background, outline, text and rounding — goes unread. Naming the key after the config type it resolves is what keeps `ConfigFactory`'s one-map-per-type rule intact; inventing a `MenuListType` would have meant a sixteenth map holding a subset of an existing one.

**The menu is registered at one column, where the preset browser allows six.** A preset library is browsed by scanning and the editor is far wider than it is tall, so spending width to keep options visible beats spending a scrollbar to hide them. This menu holds a handful of view and scale options rather than a library, and it opens **over the block's own trace** — so a wide list would cover the very thing being configured.

**The options button is 18px, against the envelope graph's fit button at 27.** That one is a fit action reached mid-drag and wants a comfortable target, and it sits in a corner an AHDSR curve has already fallen away from. This one is opened rarely and sits over a picture that reaches every corner, so it is sized to stay out of the way rather than to invite a click.

**Its colour keys duplicate roles the envelope graph's button and the preset browser's menu already resolve to, and they are still separate keys.** Rule 7 shares a colour key only between owners co-located by design, which a waveform display and a preset browser are not. Restyling one must not silently restyle the other — the same call [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) made against the envelope card's equivalents.

**`operator==` is defaulted, field by field**, so a whole config can be compared in one expression. It exists for the round-trip test: comparing getter by getter meant naming every field, and a field added later than the assertion was written went unchecked.

## History & evolution

**Created 2026-08-28**, alongside the component, as part of the chapter that turned the generator row's last placeholder into a real block. It is the fifteenth entry in `ConfigFactory`'s get/set set.

**Gained five more fields later on 2026-08-29**, when the measured view became selectable: the measured view's child key, the label's colour, font and height, and the time-option list. The list is the only field here that is neither a child key nor a single authored number, and it is also the only one carrying a constraint another file owns.

**Gained three fields on 2026-08-29**, when the scale menu was built: the options button's key, the menu's key, and the button's size. The class doc's "only what the panel does not describe" reasoning survived that unchanged — all three are things `PanelComponent` knows nothing about, which is the same test the trace had passed.

**Lost the trace and gained a view key later the same day**, when the block was split into a host and a view. `traceKey` and `traceThickness` moved to [`WaveformComputedViewConfig`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md) unchanged, including the 1.5px reasoning; `computedViewKey` replaced them. That is a net loss of one field, and the config's shape is now four child keys and one authored number.

**Its round-trip test flips the options button's size.** It flipped the trace thickness until the split took that field away; it still joins `AhdsrGraphConfig`, `EdgeConfig`, `HarmonicEditorConfig`, `OvertoneConfig`, `WaveformComputedViewConfig` and `StateColorConfig` as a family that carries no fixed size and therefore cannot flip the `fixedWidth` sentinel every other family uses.

## Open questions / friction with Plugin-vision

- **The second scale mode added no field here, as expected.** Absolute mode's reference is computed from the declared harmonic defaults rather than authored, so there was nothing for this config to carry.
- **The prediction that the view selector would need no new key held, and the other half of it did not.** The menu itself needed none — a view is another group of leaves. But each view the block can build needs a child key here, and the spectrum duly added the eleventh field. **A fourth view would add a twelfth**, which is the one axis on which this config grows without bound.
- **The time-option list's ceiling is enforced in two places and owned by neither.** `Constants` holds the number, this list must respect it, and the view clamps as a backstop. Nothing fails if the list is wrong; it just draws a shorter trace than it says.
- **`WaveformDisplayPanel_OutlineAccent`, `_Selected` and `_BackgroundHover` are inherited from the placeholder and are unused by anything this block draws.** They are part of the `PanelConfig` contract every panel fills in, not decisions this block made.

## Reference

- `WaveformDisplayConfig(ConfigKeys::PanelType panelKey, ConfigKeys::WaveformComputedViewType computedViewKey, ConfigKeys::ButtonIconType optionsButtonKey, ConfigKeys::MenuDropdownType menuKey, int optionsButtonSize, ConfigKeys::WaveformMeasuredViewType measuredViewKey, ConfigKeys::StateColorType labelKey, FontManager::Type labelFont, int labelHeight, std::vector<double> timeOptionsMilliseconds)`
- `getPanelKey()` — the `PanelConfig` this block is drawn as. Its background, outline, padding and per-axis flexibility are all this block's, reached through here.
- `getComputedViewKey()` — the computed-cycle view this block hosts. Its trace colour and thickness are reached through here.
- `getOptionsButtonKey()` — the icon button that opens the options menu.
- `getMenuKey()` — the options menu's row and list style. Only the config's list half is read.
- `getOptionsButtonSize()` — side length of the square options button, in pixels.
- `getMeasuredViewKey()` — the measured-waveform view this block hosts.
- `getSpectrumViewKey()` — the measured-spectrum view this block hosts.
- `getLabelKey()` / `getLabelFont()` / `getLabelHeight()` — the view label's colour, font alias and text height.
- `getTimeOptionsMilliseconds()` — the window lengths the `Time` menu offers, shortest first. Each at or under the analysis ceiling.
- `operator==` — defaulted, field by field.

**Registered as:** `WaveformDisplayConfig(WaveformDisplayPanel, WaveformComputedViewComponent, WaveformDisplayButtonIcon, WaveformDisplayMenuDropdown, 18, WaveformMeasuredViewComponent, WaveformDisplay_Label, FontManager::Small, 11, { 5.0, 10.0, 20.0, 50.0 }, SpectrumMeasuredViewComponent)` under `ConfigKeys::WaveformDisplayComponent`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/WaveformDisplayConfig.h`](src/Generate/Overtone/Units/WaveformDisplayConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Graphics/Configs/Units/OutputSectionConfig.h`](src/Graphics/Configs/Units/OutputSectionConfig.h)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)

## A bar of view buttons and dropdowns (2026-10-03)

The options button became three view buttons (`viewButtonKey`, `viewButtonSize`), the menu key now styles the Scale and Time dropdowns, and the caption key, four widths and a gap lay the bar out.

## `labelInset` (2026-10-04)

`labelInset` is the space between the panel's left border and the view name, 8px in the default skin.


## labelInset (2026-10-04)

`labelInset` now pads both sides of the view name inside its box, which starts at the panel's left border.
