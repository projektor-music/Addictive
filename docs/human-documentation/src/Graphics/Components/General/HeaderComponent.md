# HeaderComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the shared Components/ reasoning (self-resolving keys, near-identical-widgets-stay-separate) this file builds on.
- [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — the folder root `HeaderComponent` now derives from (a plain `BaseComponent` descendant, so it lives in `General/`).
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — the owning component; `floating`/`minimized` are `PanelComponent`'s state, pushed down here via `setFloating()`.
- [`docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Config data vs. component state" and "Parent/child data flow" — the mechanical spec for the push-down pattern and why `PanelComponent` reads `HeaderConfig::getHeight()` to size its header strip.
- [`docs/glossary.md`](docs/glossary.md) — **Key**, **Config** terms; `closeButtonKey`/`minimizeButtonKey`/`presetBrowserKey` all follow the optional-key-means-presence pattern.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) §2 "IconManager" — the planned fix backing the close/minimize migration noted below.

## Role
Renders a panel's title bar and hosts its optional close/minimize buttons and preset browser, driven entirely by [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) plus `floating`/state pushed in from the owning [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md).

## Design reasoning

**The floating vs. docked decorative-bar styles are a deliberate visual signal, not a performance shortcut.** `paint()` calls one of two very different renderers depending on `floating`: `drawHeaderBars` (a gradient fill, five lines with sine-varying opacity, and edge glow) for a docked header, or `drawHeaderBarsFloating` (a plain repeating dashed line, no gradient or glow) for a floating one. The simpler floating style is intentional — it's meant to visually read as "this window is now floating/detached," distinct from a docked panel's normal look, rather than being a cheaper render path chosen because a floating window repaints more often during dragging.

**`resized()` and `rightReservedWidth()` disagree on purpose, and the difference is now an authored
value (2026-08-20).** `resized()` places each button flush against the next (`x -= sz`, no gap) because the
strip is meant to read as one block, while `rightReservedWidth()` adds a per-button clearance so the title
text and the decorative bars stop short of that strip. The two functions had to be read together to see
that the mismatch was intentional; the clearance now lives in
[`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) as
`buttonStripClearance`, and the site says why. **The value is unchanged at 2** — this buys a name and a
retuning point, not a different layout, and screenshots confirmed nothing moved.

**close/minimize are [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md)s with hardcoded "X"/"-" glyphs — a known migration candidate, not a permanent choice.** This predates [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) (added in the icon-button system work). Now that icon buttons exist as a sibling widget family, close/minimize are expected to migrate to `ButtonIconComponent` once suitable icon assets exist for them — flagged below rather than changed now, since it's a cross-cutting asset/config change, not a doc-session-scoped fix.

**The pop-out button is a fourth optional child, and the first one whose presence is decided at
RUNTIME as well as by config (2026-09-05).** The other three exist if and only if their key is
supplied. This one is supplied by the config *and* shown or hidden per instance, because whether it
has anything to open is a property of what currently occupies the panel — an insert slot's occupant —
and a config key cannot change while the plugin runs. `setPopOutButtonVisible()` also releases the
width the button reserved, so the title and the decorative bars run through the space it would have
taken: an absent button is absent rather than an invisible gap.

**`setTitle()` exists for the same reason.** A header's name is a config value, and an insert slot's
name is its occupant's. An empty override means "use the config's name", which is what every header
but a slot's does — so nothing that existed before this had to change.

## History & evolution

**Extracted from a monolithic `PanelComponent` in the first config session (2026-06-27, header-panel-config plan).** Before configs existed, `PanelComponent` was monolithic: it drew its own header, owned the close/minimize `ButtonComponent`s, and used its own `mouseUp` to work out which button had been hit. [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) constructed 7 such panels inline with 15+ arguments each, where the five tab panels were identical *except for the header text*. Removing that duplication is what created `HeaderComponent`: the header was pulled into its own component, and the close/minimize hooks became `std::function<void()> onClose`/`onMinimize` callbacks — chosen deliberately to match the `ButtonComponent::onClick` pattern already in the codebase rather than inventing a listener interface. This is the same session, and the same duplication problem, that created the whole `Configs/` system (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)).

**The pop-out button and the runtime title arrived with the harmonic chain's insert slots
(2026-09-05).** Both were forced by the same thing: a slot's header shows an effect's name and an
effect's remove button, and *whether* it shows a pop-out depends on whether that effect has an
expanded editor. Nothing before this needed a header to change after construction. The alternative
considered was giving the slot its own hand-drawn header strip rather than reusing this class, which
was rejected — the slot would then have re-implemented the title, the button strip and the decorative
bars, and the six slots in one bar would have drifted apart visually.

**close/minimize have been `ButtonTextComponent`s ("X"/"-") from the start** — they predate `ButtonIconComponent` entirely. That's why they're the pre-icon-system leftover flagged for migration below; it was never a considered choice of text over icons, just chronology.

**Gained [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) ancestry in the 2026-07-05 consolidation.** Like every `Components/` widget, `HeaderComponent` became a `BaseComponent` descendant when the base hierarchy was introduced. It's a plain (non-interactive-family) descendant, so it sits in `General/`; its own paint-fresh color reads never needed the [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) treatment. The floating-vs-docked decorative-bar split (Design reasoning above) is a later addition tied to the panel `floating` system.

**Its close/minimize buttons were repalettised to match the preset browser on 2026-08-08 (Chapter 6.3).**
They had been on the accent-blue scheme (`Text_header` background, `Color_1` on select) while the preset
browser sitting inches away in the same strip used the neutral `Background_2`/`Background_3`/`Selected`
ramp — so two adjacent controls read as if they came from different skins. `HeaderButton_Background` and
`HeaderButton_Text` now carry the browser's values exactly.

**The keys stay separate, and that was the explicit instruction — no merging.** Matching values is not
the same as sharing a key: the header buttons and the browser buttons are **not co-located** in the
`StateColorType` sense, so a shared key would couple their *future* restyling to each other rather than
merely aligning them today. Duplicated values here are deliberate, not an extraction candidate.

**The outline hover was the last holdout, and it closed on 2026-08-09.** The 2026-08-08 pass deliberately
left `HeaderButton_Outline`'s hover on `Color_1` where the browser uses `Foreground_3`, on the reasoning
that the outlines were already close and an accent hover was wanted on the window chrome specifically.
**Seeing it in the running plugin overturned that.** `Foreground_2` (`#0E222B`) and `Foreground_3`
(`#11242D`) are three units apart per channel, so the browser's outline effectively does not change on
hover and its icon alone carries the pointer cue — while the header's outline flared bright blue
(`#1C8CC4`). The two controls sit inches apart in the same strip, so the one divergence was enough to
undo what matching the other two ramps had bought. Repointed to `Foreground_3`; all three ramps now
mirror the browser value-for-value.

**Why this needed a human, and why no test caught it:** the divergence only exists in the hover state,
and the screenshot suite renders idle state exclusively — the fix produced **zero** baseline movement,
in both directions. The 2026-08-08 note predicted exactly this ("worth a look during the manual check;
if it reads wrong, it is a one-line change") and it was right on both counts. **The general lesson is
that a colour decision defended on paper is not verified until it is seen** — "already close enough"
was a judgement made by reading two hex ramps side by side, and it did not survive the pointer moving
across the real widget.

### 2026-09-11 — The preset browser's Init entry reaches the owner

The header built a [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
whenever its config declared one and then wired nothing to it, so every header-hosted **Init preset**
row was dead by construction — the callback existed on the browser and had no route out of the
header. `onInitPreset` is that route, wired unconditionally inside the same `hasPresetBrowser()`
branch that builds the browser, exactly as `onClose` and `onMinimize` are wired unconditionally and
simply never fire without their buttons.

`onResetInterfaceSize` is deliberately **not** forwarded. The interface's own size is not a
header-hosted browser's to offer, and the browser draws that entry only where it is wired — so
declining to forward it is the whole of the mechanism that keeps the row off a component's menu.

## Open questions / friction with Plugin-vision

- **Migrate close/minimize buttons from `ButtonTextComponent` to `ButtonIconComponent`** once icon assets for them exist, to match the rest of the header's icon-button-driven controls (randomize, manual, etc. per `docs/overviews/2026-07-04_future-architecture-snapshot.md`'s header component list) instead of staying the pre-icon-system leftover.
- **That migration should target the future `IconManager`, not a raw hardcoded glyph.** See the `IconManager` entry in `docs/overviews/2026-07-04_future-architecture-snapshot.md` §2 — the plan is for icons to be resolved by key through a manager (which internally fetches from [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)) rather than passed as a hardcoded `juce::String` codepoint at each construction site, the same scattered-values-to-single-manager pattern already applied to colors and fonts. Not yet studied as a concrete redesign; close/minimize migrating straight to a raw icon literal (skipping `IconManager`) would just recreate the same hardcoding problem one level later.

## Reference

Every member of `HeaderComponent`, one line each, grouped by role.

**Lifecycle and JUCE overrides**
- `explicit HeaderComponent(ConfigKeys::HeaderType key)` — resolves `HeaderConfig`, and builds `closeButton`, `minimizeButton`, `presetBrowser` and `popOutButton` only for the keys `HeaderConfig` actually supplies.
- `void paint(juce::Graphics&) override` — sets the title font (italic or not, per `config.isItalic()`) at `getHeaderHeight() * config.getTextHeightRatio()`, draws the outline lines, dispatches to `drawHeaderBars`/`drawHeaderBarsFloating`, then draws the title text into a box of that same computed height.
- `void resized() override` — lays out close, minimize, pop-out and presetBrowser right-to-left, using `getHeaderHeight()` as the square button size. Skips the pop-out when it is hidden.

**Interface to the owning panel**
- `std::function<void()> onClose` / `onMinimize` — fired by the close and minimize buttons; `PanelComponent` wires these to its own `close()`/`minimize()`. A subclass may rewire `onClose` afterwards, and an insert slot does — its X empties the slot rather than deleting the panel.
- `std::function<void()> onPopOut` — fired by the pop-out button; unwired until floating windows exist.
- `void setTitle(juce::String)` — overrides the config's name, or restores it when given an empty string. Repaints.
- `void setPopOutButtonVisible(bool)` — shows or hides the pop-out on this instance, releasing its reserved width when hidden. Does nothing on a header whose config declares no pop-out button.
- `int getHeaderHeight() const` — returns `HeaderConfig::getHeight()`. `PanelComponent` reads this to size the header strip before the header draws itself.
- `void setFloating(bool shouldFloat)` — pushed in by the owning `PanelComponent`; sets `floating` and repaints (see Design reasoning in `PanelComponent.md`).

**Decorative-bar renderers** *(private)*
- `void drawHeaderBars(juce::Graphics&, int x, int y, int width, int height) const` — the gradient, five-line and edge-glow style used while docked.
- `void drawHeaderBarsFloating(juce::Graphics&, int x, int width, int height) const` — the simpler dashed-line style used while floating.
- `bool popOutButtonShowing() const` — whether the config declares a pop-out button *and* this instance is currently showing it. Both `resized()` and `rightReservedWidth()` gate on this rather than on the config alone.
- `int rightReservedWidth() const` — total width reserved right-to-left for whichever of close/minimize/pop-out/presetBrowser are present, so the bars don't draw behind them. Adds `HeaderConfig::getButtonStripClearance()` per button, which is why it exceeds the strip `resized()` lays out.

**Private fields**
- `const HeaderConfig& config` — resolved style data.
- `bool floating` — pushed in from `PanelComponent`; selects which decorative-bar renderer `paint()` uses.
- `std::unique_ptr<ButtonTextComponent> closeButton`, `minimizeButton` — built only if their optional key is present.
- `std::unique_ptr<PresetBrowserComponent> presetBrowser` — built only if `presetBrowserKey` is present.
- `std::unique_ptr<ButtonTextComponent> popOutButton` — built only if `popOutButtonKey` is present; shown or hidden per instance on top of that.
- `bool popOutVisible` — instance state, not config: whether this header currently shows its pop-out.
- `juce::String titleOverride` — empty means "use the config's name".

- `onInitPreset` — fired when this header's preset browser selects Init Preset. Never fired if the
  config declares no preset browser.

## Source files

**Documents this file:**
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)

## 2026-09-10 — The strip carries accessories its owner supplies

An insert slot's three target toggles needed to live in the header, and the header must not know
what an insert target is.

`setAccessories()` is the split that keeps that true: the owner builds the components and keeps
owning them, and the header only reserves their width and places them. They are raw pointers for
exactly that reason — a `unique_ptr` here would delete a slot's toggles out from under it, which is
the mistake the `addAndMakeVisible()` inside invites.

They read LEFT TO RIGHT in the order given, so a caller passing `{ volume, phase, ratio }` sees them
in that order. The header's own buttons are laid out right-to-left from the config, so the list is
walked backwards to place them — the caller's order is the screen's order, not the walk's.

`rightReservedWidth()` became public in the same change, because what the accessories cost is now a
thing a caller and a test both need to see.

Rejected: the header building the toggles from its own config. It would have had to learn what a
target is, what the chain is, and which block the slot shows — all to position three components it
has no other reason to know about.

## 2026-09-10 — No config declares a pop-out button any more

The insert slot was the only header that had one, and its expanded editor is now opened by clicking
the slot's preview band instead — two controls for one action, in an 18px strip three target toggles
had just moved into.

`ConfigKeys::InsertSlotPopOutButton` and its `ButtonTextConfig` were deleted along with the
declaration.

The mechanism here stayed: `popOutButton`, `onPopOut`, `setPopOutButtonVisible()` and
`popOutButtonShowing()` are all still built and still correct. It is one of four optional children
built only when the config names one, and a header going without is the normal state for three of
them already. Deleting a working, config-driven capability because today's four headers happen not
to use it would be a bet against the next panel that wants one.

## Manual button (2026-10-05)

- The manual button moved into the preset browser so every header's manual button sits and looks the same.

A header exposes its title block width so a face can shrink to its title, and skips its bars when there is no room for them.

The pop-out button draws Phosphor's arrow-square-out glyph, the common "open in new window" symbol, and `getPopOutButton()` lets an owner re-anchor it.

Every listed header is 20 px, the OvertoneGenerator's height, and every header button uses the close button's colours, 2 px outline and 4 px rounding under its own key.

- 2026-10-23: `onInitPreset` is gone because the preset browser is now exposed and bound directly, and a leading accessory lets a window's content put a component in the title bar.

The title divider is drawn only when bars follow it, so a header with a short title on a wider card has no stray line.
