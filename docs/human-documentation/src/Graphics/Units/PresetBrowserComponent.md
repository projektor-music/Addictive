# PresetBrowserComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md) — what a Unit is, and why `Components/` and `Units/` are separate folders.
- [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) — the purely compositional config this pairs with (no colours of its own).
- [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) — the sibling Unit with a mandatory, immediately-consumed registry reference — the contrasting case this file's removed, never-consumed one used to be.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) — `IconManager`; this file hardcodes its own back/forward/menu icon glyphs as raw Phosphor codepoints.

## Role
A back/forward/menu icon-button cluster plus a preset-name dropdown, composed from [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) and [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — the header-hosted (or standalone) preset browser widget.

## Design reasoning

**This Unit holds no `ParameterRegistry` reference**, unlike its sibling [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md), which takes one and consumes it immediately. The browser deals in preset *names* and emits callbacks; nothing it does today needs parameter access. It once carried an unused registry pointer, removed in 2026-07-04 — see History.

**`paint()` draws exactly one thing since 2026-08-08: a fill across its own border box.** It was empty before that, and what read as the browser's background was each child filling its own bounds — so the gaps `resized()` leaves between the buttons and the dropdown showed whatever was behind the browser, and the strip never looked like one surface. Chapter 6.4 gave [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) its first colour field for this. **`fillRect(getBorderBounds())`, never `fillAll()`** — this component carries a margin, and `fillAll()` is the one call that floods it.

**Derives [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) directly (2026-07-09, resizes plan Chapter 1) — there is deliberately no `BaseUnit` intermediate.** Same migration as [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md)'s, and the same reasoning (see that doc): the shared fixed-size contract, two one-line forwards to `PresetBrowserConfig`'s `fixedWidth`/`fixedHeight` fields, and `applyFixedSizeFromConfig()` at the end of the constructor. Both fields are `std::optional<int>` since resizes plan §4.2; `isResizable()` is derived from them, non-virtual, and not forwarded.

**Its two host call sites still lay it out by hand.** [`PluginEditor`](docs/human-documentation/src/PluginEditor.md)'s tab row and [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md)'s header row each read `getFixedWidth()` themselves — dereferencing the optional, since both are always set — rather than calling `layoutRow()`. Retrofitting them was the resizes plan's explicitly optional stretch scope, not part of this migration.

**The menu button stopped being dead on 2026-09-03, and the component owns its list rather than reporting the click.** `onMenu` existed from the start and nothing ever assigned it, so the hamburger was a button that did nothing. It now opens a `MenuListComponent` this component builds and holds, with one entry — Init preset — and reports only the *choice*, through `onInitPreset`.

Owning the list does not break the "presentation only" rule this component is built on: a menu is presentation, and what its rows mean still leaves through a callback. The component knows nothing about what resetting is; [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) wires the callback to the processor.

**`onMenu` is kept and still fires, as a notification rather than a request.** Nothing assigns it today. Removing it would be a wider change than this one needed, and its documented meaning — "the menu button was clicked" — is still true.

**Rejected: making the preset dropdown's existing dead "Init" leaf real instead.** It is right there in the stub menu and would have been a smaller change. It lost because that whole node set is documented in its own function as a stub to be **replaced outright** when a real preset source arrives, so real behaviour put inside it would just have to be moved out again. The hamburger menu is the one that survives: Save, Save as and Reveal are the entries expected to join Init preset there.

**The list is styled from the same `MenuDropdownConfig` as the preset dropdown's own list**, which is `conventions.md` rule 7's co-location case rather than convenience — the two lists are permanently part of one strip, and a skin edit that restyled one and not the other would look like a bug.

**It anchors on the button, not on the strip**, the way the waveform display's options menu does, so the list opens under the thing that was clicked. That is also why Chapter 2's width work had to land first: the hamburger is another small icon button, and a list sized from its anchor would have shipped rendering every row as an ellipsis on day one.

**Its menu list wires `onDismiss`, because a `MenuListComponent` reports an outside click rather than
acting on it.** The list reports so its owner can update its own state in the same breath, so an owner
that assigns nothing leaves the list floating until a row is chosen — which is how the hamburger menu
shipped, closable only by picking Init Preset or Reset Interface Size.

## History & evolution

**Deleted: the stored-but-never-read `ParameterRegistry*` (`9e5666e`, 2026-07-04).** The constructor used to accept `ParameterRegistry* registry = nullptr`, held on the component, read nowhere. Investigating *why* it existed found it was speculative groundwork for a **randomization system that had not been designed** (now [`docs/plugin-vision.md`](docs/plugin-vision.md) §7's "Randomization (OPEN)"). The reasoning generalizes and is the point worth keeping: the project *does* tolerate groundwork ahead of its consumer (the `resizable` flag lived unconsumed for six weeks and was kept) — but here there was **no consuming logic anywhere and no near-term design**, so it was deleted outright, with explicit intent to re-add once randomization is actually designed and the dependency's shape is clear. This is the same "capability now, consumer later" judgement applied in the *other* direction: keep groundwork when a consumer is coming, drop it when none is.

The removal was less trivial than the plan expected: it had recorded that no call site passed a real registry pointer, and [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) did. A call-site claim written during planning needs re-verifying when the change is actually made.

**Fixed-size migration + `BaseComponent` (2026-07-09, resizes plan Chapter 1).** Like `TuningComponent`, the browser's size authority moved into its config (`PresetBrowserConfig` gained `fixedWidth`/`fixedHeight`; the `28` height was the value the screenshot harness had been hardcoding per entry) and it derived `BaseComponent` for the shared fixed-size contract — see the Design reasoning above and [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md)'s History.

### 2026-09-11 — The menu's entries follow what the owner wired

The hamburger menu was built once, in the constructor, and held one hardcoded row. That was fine
while there was one browser; it stopped being fine the moment a second action existed that belongs to
only one of them. **Reset Interface Size** resizes the editor, which is the interface's own property
and not a component's, so it must appear on the bar at the top of the window and on neither the
generator's nor the modulation dock's header.

The rule chosen is that an entry is drawn **only when its callback is wired**, and nothing here
branches on which browser it is. That is what forces the menu to be rebuilt on every open: an owner
assigns its callbacks after constructing the browser, so a menu built in the constructor is always
the menu of a browser nothing has been wired to yet.

*Rejected — a config flag, or a constructor argument, saying which entries this instance offers:* it
states the same fact twice, once in the config and once in the wiring, and the two are then free to
disagree — a browser offering an entry whose callback is unassigned is a row that does nothing, which
is exactly the defect this change exists to remove.

The `Init preset` label became `Init Preset` in the same edit, under the Title Case rule settled on
2026-09-06 in [`docs/conventions.md`](docs/conventions.md); it was missed when that rule was applied
across the tree because this string lives in a menu node rather than on a widget.

## Reference

Every member of `PresetBrowserComponent`, one line each:

- `explicit PresetBrowserComponent(ConfigKeys::PresetType type)` — takes only its config key (see History for the removed `registry` parameter); builds back/forward/menu `ButtonIconComponent`s and the preset `MenuDropdownComponent`; ends with `applyFixedSizeFromConfig()` (after the children exist — `setSize()` fires `resized()` immediately).
- `std::function<void()> onBack`, `onForward`, `onMenu` — forwarded from the composed `ButtonIconComponent`s' `onClick`. `onMenu` is a **notification** since 2026-09-03: the button opens this component's own menu either way.
- `std::function<void()> onInitPreset` — fired when the menu's Init preset row is chosen. The component reports the choice; the owner decides what resetting means. Optional, and unassigned in the screenshot harness.
- `void toggleMenu()` *(private)* — opens the hamburger's list under the button, or closes it if already open. `showFor()` refuses a parentless anchor, so this is inert during construction and in the headless harness.
- `std::unique_ptr<MenuListComponent> menu` *(private)* — built in the constructor and held for the component's lifetime. Not a child: `showFor()` reparents it onto the top-level component when it opens, so it is never laid out here.
- `std::function<void(int)> onPresetSelected` — forwarded from the composed `MenuDropdownComponent`'s `onSelect`.
- `void paint(juce::Graphics&) override` — fills `getBorderBounds()` with `config.getBackgroundKey()`'s base colour. Resolves the colour directly through `ConfigFactory`/`ColorManager` rather than via `resolveColor()`, which lives on `BaseInteractiveComponent`; this is a plain `BaseComponent` with no hover or press state, so the base colour is the only one it can draw.
- `void resized() override` — lays out back/forward on the left, menu on the right, the preset dropdown filling the remaining space. Contains **no spacing arithmetic**: each child carries its own margin (see [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md)) and paints inside it, so the three slots are laid end to end and the gaps fall out of adjacent margins meeting. A slot is the square side length plus that child's `getTotalMarginWidth()`, because a margin sits *inside* a child's bounds — handing it exactly the side length would shrink the button rather than space it. Works from `getContentBounds()` rather than `getLocalBounds()` since 2026-08-07, so the browser's *own* margin insets it within whatever slot its host hands over.
- `getMarginKey() const override` — forwards the config's margin key. This is what keeps the browser clear of the header strip; before 2026-08-07 each host applied that inset itself via a `verticalOffset`, which meant a host that forgot rendered the browser too large — see [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md)'s History.
- `getFixedWidth()` / `getFixedHeight()` `const override` — the `BaseComponent` contract (`std::optional<int>` since resizes plan §4.2), each a one-line forward to the matching `PresetBrowserConfig` field (added 2026-07-09, resizes plan Chapter 1). No `isResizable()` override any more — derived, non-virtual, on `BaseComponent`.
- `const PresetBrowserConfig& config` *(private)* — resolved style data.
- `std::unique_ptr<ButtonIconComponent> backButton`, `forwardButton`, `menuButton` *(private)* — the three icon buttons; back/forward/menu glyphs (`0xE138`, `0xE13A`, `0xE2F0`) are hardcoded Phosphor codepoint literals at construction — the `IconManager` candidate fix applies here too.
- `std::unique_ptr<MenuDropdownComponent> presetDropdown` *(private)* — the preset-name dropdown.

- `onResetInterfaceSize` — fired when the Reset Interface Size entry is chosen. Wiring it is what
  makes the entry appear at all.
- `rebuildMenu()` — private; fills the menu with the entries this instance's wired callbacks earn it.
  Called from `toggleMenu()` on every open rather than once at construction.

## One menu per effect window (2026-10-24)

- 2026-10-24: `setWindowAction()` adds the hosting window's Detach or Attach as the menu's last entry, because the developer wanted an effect window to show one menu rather than two.

## Source files

**Documents this file:**
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

## Why the Console entry appears only when wired

The console is interface-wide, so like Reset Interface Size it belongs only on the browser whose owner wires it, which is the editor's own bar.

## Computer Keyboard Notes removed (2026-10-03)

The menu entry is gone because the toggle moved to the keyboard strip's voice section.

## Keyboard navigation (2026-10-04)

- A menu opened by a key takes keyboard focus; one opened by the mouse does not.
- `onOpenManual` adds a "Manual" entry and `onManualLevelChosen` a "Manual Level" folder, each offered only when wired, and the icon buttons and the dropdown carry Title Case titles since they show no text of their own.


## Keyboard Navigation checkbox and Help (2026-10-04)

The "Keyboard Navigation" entry is now a checkbox that toggles in place, and the key list moved to a separate "Help" entry because the developer expects it to grow into the whole manual.

## Manual button (2026-10-05)

- The manual button moved into the preset browser so every header's manual button sits and looks the same.

The manual button sits left of the menu button in every browser, so the menu button ends the row the way close ends a header.

A header-hosted browser's buttons are the close button's size, flush with no margin, and its dropdown fills the strip, while the main window's browser keeps its own look under its own keys.

- 2026-10-23: the stub list is gone; Save As and Rename happen inline in the name field rather than in a dialog, and Delete sits behind a Confirm Delete submenu.

- 2026-10-24: Delete became one menu entry that raises a [`ConfirmPopupComponent`](docs/human-documentation/src/Graphics/Units/ConfirmPopupComponent.md), because the developer found a one-entry confirm submenu a strange usage pattern.
