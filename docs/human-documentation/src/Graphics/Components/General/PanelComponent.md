# PanelComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the shared Components/ reasoning; note its inheritance-vs-composition "open tension" is now **resolved** (see this doc's History).
- [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — the folder root `PanelComponent` derives from; its per-axis `getFixedWidth()`/`getFixedHeight()` overrides forward `PanelConfig`'s fields into `BaseComponent`'s `layoutRow()`.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) (next in the documentation order) — `PanelComponent` owns and drives a `HeaderComponent` when `PanelConfig::hasHeader()`.
- [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Config data vs. component state" — the mechanical spec for why `floating`/`minimized` live on the component, not `PanelConfig`, and how they push down to `HeaderComponent` via setters.
- [`docs/conventions.md`](docs/conventions.md) → "Subclassing `PanelComponent`" — the `getContentTop()` / call-`resized()`-last contract for subclasses.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) — "`resizes` / `floating` / `detach` panel behavior system" entry now records the concrete `minimizeDirection` need surfaced below.

## Role
The base container widget for the plugin's panelled UI: draws background/outline, optionally owns a [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md), and gives subclasses (e.g. [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md)) a `getContentTop()` layout anchor plus minimize/floating/close behavior for free.

## Design reasoning

**The outline width is exposed, because something outside the panel has to clear it (2026-08-20).**
[`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) insets its
viewport off this panel's border, and did so with a literal `1` — a second copy of a number only the panel
knows. `getOutlineWidth()` returns the width in whole pixels, already truncated from the config's float,
and `paint()` now strokes with that same accessor so there is **one** truncation rather than two.

**This is deliberately not spacing, and the distinction is the reusable part.** Under the criterion settled
2026-08-07, a gap a designer *authored* belongs in an `EdgeConfig` band; a measurement that exists only
because a stroke covers pixels must **track** that stroke. The box model does not fix a stroke-derived
inset and was wrongly framed as if it would — putting `1` in a margin key would just move the duplicate,
since it would still not follow the outline when the outline changed.

**Outline visibility is derived from a colour, not a bool field — because of a circular-include constraint.** [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md) has no `hasOutline` flag. `PanelComponent::paint()` resolves `outlineMainKey` to a [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) and skips drawing the border only if that colour resolves to `ColorManager::Transparent`. This existence-via-transparency approach (matching how header/other optional visuals resolve elsewhere) isn't the "presence of an optional key" pattern used for `headerKey` — `PanelConfig` genuinely cannot ask [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) whether a colour is transparent itself without introducing a circular include against `ConfigFactory.h`, so the check is pushed to `PanelComponent::paint()`, the one place that already resolves the colour to paint it.

**`close()`'s host-window-aware branching was built to avoid depending on the host's own window chrome — an assumption that may no longer hold.** When the panel's parent is a `juce::AudioProcessorEditor`, `close()` looks for an outer `juce::DocumentWindow` to close, or quits standalone, rather than just detaching itself — the original intent was for the plugin to manage its own "close the whole window" behavior without relying on whatever window frame a given host provides. Since writing this, it's come to light that many hosts don't allow a plugin editor with no host-provided window at all, which may make this branch's premise moot. **Flagged below as an open question rather than resolved now.**

**`updateChildVisibility()`'s routine-resize guard used to be a permanent one-way hide (fixed 2026-07-10, resizes plan §4.1).** The original guard (`if (!force && !child->isVisible()) continue;`) couldn't distinguish "hidden by external logic" (an inactive tab — must stay hidden through a routine resize) from "hidden by this panel's own previous pass" (a child transiently starved above `getContentTop()` — should come back once its bounds are valid again). Both looked identical from `isVisible()` alone, so a transient starvation permanently swallowed the child: it never returned even after later resizes made its bounds valid again. Fixed by tracking the distinction directly rather than inferring it — `childrenHiddenBySelf` (a `std::set<juce::Component*>`) records which children *this panel* set invisible; those are always re-evaluated on the next pass regardless of the `force` guard, while children never in that set (externally hidden) still get skipped exactly as before.

**A minimized panel keeps the edge its config names.** `setSize()` keeps the top-left corner, so it
moves the *bottom* edge -- correct for a panel hanging from the top of its parent, backwards for a
dock pinned to the bottom of the window, whose header floated up to where its top used to be.
`PanelConfig::minimizesToBottom()` is the one field both paths read.

**Both paths, because there are two owners of a panel's bounds and they must not disagree.** The
panel owns *whether* it is minimized; whatever lays it out owns *where it sits*. A panel that wrote
its own Y would be overwritten by the next window resize and would visibly jump back. So the panel
honours the flag directly -- which is what a panel nobody lays out needs -- and an owner honours it by
anchoring its own layout to the same edge, sizing from `getEffectiveHeight()`. They agree by
construction rather than by two rules kept in step.

**`getEffectiveHeight()` takes the owner's intended height rather than reporting the panel's own.**
Reporting `getHeight()` looks equivalent and is not: a panel laid out by its owner has no independent
full height, and on the first layout pass it has no bounds at all. The modulator dock asked for zero,
was given zero, and never appeared -- fixed 2026-09-10, one commit after the callback landed.

**`getContentTop()` is public, not protected (2026-09-22).** A subclass is not the only thing that
lays this panel's children out — the modulator dock is positioned by `PluginEditor`, which had no
access to the threshold and re-derived the header strip's height from the factory instead. That left
out the panel's own top padding, so the assignment bar sat inside the band the visibility pass hides
and vanished the first time the dock was restored from minimized. Publishing the accessor is what
makes the threshold reachable by whoever is actually doing the layout; the rejected alternative —
keeping it protected and having owners resolve the header config themselves — is exactly the
re-derivation that was already wrong.

### The visibility pass runs after the owner's layout, not before it

`minimize()` used to set the new bounds, run its forced visibility pass, then fire
`onMinimizeChanged()`. That order held for as long as every child's position was measured from the
panel's **top** — such a child keeps a sensible Y while the panel is collapsed, so the pass read it
correctly.

It stopped holding the moment the modulator dock's two cards began hanging from the panel's
**bottom**. At the collapsed height their Y is far negative, the pass read every one of them as
sitting above the content threshold, and hid them — permanently, because the owner's re-layout
afterwards moves children without running another pass.

**The fix is the order, not the rule.** The pass reads child positions and the owner's layout is
what decides them, so the owner has to go first. That is now part of `onMinimizeChanged`'s contract:
it must leave every child where it should sit once restored, because the pass runs on whatever it
leaves behind.

The symptom is worth recognising: the assignment bar came back and nothing else did. Its Y is
measured from the top, so it was the one child the old order still got right.

## History & evolution

**`lowerOffset` became `Panel_Padding` on 2026-08-07.** It had been a private `int lowerOffset = 3` with no accessor, zeroed in the constructor when the panel was headerless. Converting it was the box-model rollout's highest-leverage entry — `PanelComponent` backs seven screenshot keys — and it landed at 0.00% across all of them.

**The interesting part is what the private field had already cost.** Because it had no accessor, the panel's own suite had to *restate* it as a bare `3` to compute the visibility boundary it probes, carrying a comment admitting the duplication and warning that changing the constant would silently stop the test probing anything. That is the failure mode a private layout constant produces: not a wrong number, but a second copy of it somewhere no one looks. The test read the same `EdgeConfig` the panel reads before it was deleted on 2026-09-12, so the two could not drift.

**Two deliberate asymmetries came out of it.** First, only `ModulationPanel` and `OscillatorPanel` carry the key — the other seven panel configs are headerless and leave it `std::nullopt`. Second, `getContentTop()` keeps an explicit *"headerless returns 0"* branch rather than relying on those `std::nullopt`s: the padding means **"clear of the header"**, not "inset from my top edge", so a headerless panel must read 0 even if someone later authors a key onto it. An `EdgeConfig` cannot express that condition, so it stays in code.

**And one place the vocabulary genuinely does not fit, recorded rather than papered over:** this panel does *not* lay its children out from `getContentBounds()`. Its header is a child spanning the full top edge — inside the padding band — so the content box is the wrong rectangle to place it with. The padding is read via `getContentTop()` instead. Every other converted component uses the box accessors directly; this one is the exception, and the reason is structural rather than an oversight.

**Monolithic origin (pre-2026-06-27).** `PanelComponent` originally drew its own header, owned the close/minimize `ButtonComponent`s, and worked out which button was hit via its own `mouseUp`. It was the single most duplicated thing in the early UI — [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) built 7 of them inline with 15+ arguments each, five tab panels identical but for header text. That duplication is what drove the 2026-06-27 header-panel-config session, which extracted [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) out of it and created the whole `Configs/` system.

**Inheritance from day one, briefly muddled, then reaffirmed (2025 → 2026-07-05).** `PanelComponent` has been subclassed since 2025 — `OvertoneComponent : public PanelComponent` exists at `0b13e01`, 2025-11-02, predating this repo — because the developer "started using inheritance because JUCE uses it naturally," not from a weighed comparison.

A short *composition* period followed and became "a bit of a mixed mess." The 2026-07-05 component-manager consolidation resolved it by unifying onto inheritance: composition was formally proposed there and **rejected**, because three cross-cutting needs — keyboard-focus/accessibility ID, a uniform `isResizable()`, and default-size-from-config for Units — each need exactly one home, which is a shared base class rather than composition. Inheritance and composition are not in tension here: everything derives `BaseComponent`, so `PanelComponent` is subclassed *and* is a `BaseComponent`, while `Units/` compose `BaseComponent` widgets and are `BaseComponent`s themselves. See [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).

**Dead weight from the pre-config era was removed 2026-07-04.** A large commented-out constructor sat in
`PanelComponent.h` taking a flat list of bools, colours and strings directly — the literal fossil of the
"plain components with setters" era described in `src/Graphics/_module.md` — alongside three private fields
(`characterMultiplier`, `barrierMultiplier`, `headerBaseline`) that nothing read. All were confirmed dead
rather than groundwork before deletion.

**Per-axis fixed-size forwarding replaced the `bool resizes` flag (2026-07-10, resizes §4.2).** `PanelComponent` now overrides `getFixedWidth()`/`getFixedHeight()` to forward `PanelConfig`'s per-axis `std::optional<int>` fields verbatim, dropping the old whole-component resizable bool. `TuningPanel`'s entry (`fixedWidth = 200`, `fixedHeight = std::nullopt`) is the concrete case this exists for — a single bool couldn't express "fixed width, flexible height." The `updateChildVisibility()` `childrenHiddenBySelf` fix (Design reasoning above) is from the same resizes work (§4.1).

### 2026-09-11 — The header's Init entry is forwarded, not reached through

A panel's owner has no access to its header: `getHeader()` is protected, for subclasses that restyle
their own strip. So the Init entry a header-hosted preset browser raises needed a second forward to
reach the editor, which is what wires it to the scoped reset for that panel's half of the plugin.

*Rejected — promoting `getHeader()` to public so an owner could wire the browser itself:* it hands
every owner the ability to reposition and restyle a header this class is the sole owner of, to buy
one callback. The forward is the shape already used for every other header callback.

## Open questions / friction with Plugin-vision

- **`close()`'s "avoid the host's window chrome" branch may be obsolete.** Needs revisiting once it's confirmed which hosts actually require a native host window around the plugin editor — if none can be avoided, the `DocumentWindow`/standalone-quit special-casing in `close()` may be simplifiable to a plain `removeChildComponent` + delete path.
- **`minimize()` and `resized()` currently assume a header exists, but are meant to tolerate headerless panels too.** This isn't leftover dead logic — it's driven by a decision that panel state fields (`floating`, `minimized`) may end up being driven from outside the panel itself (not only from the header's own close/minimize buttons), so a headerless panel still needs to support being minimized programmatically. The current code doesn't fully handle that case yet (see the in-code "Needs attention" comment on `minimize()`).
- **`minimizeDirection` (or equivalent) is a confirmed, concrete gap, not speculative.** Today, minimizing always anchors to the header and shrinks height. `ModulationPanel` needs the opposite: collapse and snap to the bottom of its assigned space instead of leaving empty space below a header that stays in place. See the updated entry in `docs/overviews/2026-07-04_future-architecture-snapshot.md`.

## Reference

Every member of `PanelComponent`, one line each, grouped by role.

**Lifecycle and JUCE overrides**
- `explicit PanelComponent(ConfigKeys::PanelType key)` — resolves `PanelConfig` from `ConfigFactory`; builds a `HeaderComponent` from `config.getHeaderKey()` when present, wires its close/minimize callbacks, and pushes the initial `floating` value down.
- `~PanelComponent() override` — empty; default member teardown. **Deliberately kept while the 17 leaf classes lost theirs (2026-08-08):** an out-of-line destructor definition anchors the vtable to one translation unit instead of emitting it in every one, which is a property only a polymorphic base has. See `docs/conventions.md` → "Empty destructors". **`PanelComponent` counts as a base despite its name** — `OvertoneComponent` and `TuningPanelComponent` derive from it, which is what kept it out of the sweep.
- `void paint(juce::Graphics&) override` — fills the background colour, and draws the outline unless it resolves to `ColorManager::Transparent`.
- `int getOutlineWidth() const` *(inline)* — the outline's width in whole pixels, as `paint()` strokes it. Exists so a caller inseting content off the border tracks the outline instead of restating it; see Design reasoning.
- `void resized() override` — sizes the header, if present, to the full width and `headerStripHeight()`, then calls `updateChildVisibility()`.

**Window actions**
- `void close()` — see Design reasoning for the host-aware branching.
- `void minimize()` — toggles between full height and header-strip-only height; see Open questions for the headerless gap.
- `bool isFloating() const` *(inline)* / `void setFloating(bool shouldFloat)` — the panel is the source of truth; `setFloating` pushes the value down to its header.

**The `BaseComponent` size contract**
- `std::optional<int> getFixedWidth() const override` / `getFixedHeight() const override` — forward `PanelConfig`'s own per-axis optionals verbatim (resizes plan §4.2). `std::nullopt` forwards through as cleanly as a real value, so any future fixed panel needs only its `PanelConfig` entry, never an override here.
  - `TuningPanel` is the one real case: `fixedWidth = 200`, `fixedHeight = std::nullopt` — fixed width, flexible height, so the panel stretches to fill its row's cross axis instead of centring or starving.
  - **No `isResizable()` override**, because `BaseComponent::isResizable()` is non-virtual and derived from these two.

**Subclass extension point**
- `int getContentTop() const` *(protected)* — header strip height plus the config's **top padding** (`Panel_Padding`, since 2026-08-07 — was a private `lowerOffset` member). Returns 0 outright for a headerless panel. Subclasses must lay out their own children starting here (see `conventions.md`).
- `const PanelConfig& config` *(protected)* — resolved style data.

**Private helpers**
- `int headerStripHeight() const` — resolves `HeaderConfig::getHeight()` via `ConfigFactory`, or 0 when headerless.
- `void updateChildVisibility(bool force = false)` — shows or hides children based on whether they sit below `getContentTop()` and whether the panel is minimized. `force` re-applies even to already-hidden children, and a child in `childrenHiddenBySelf` is always re-evaluated regardless of `force` (see Design reasoning).

**The box model**
- `std::optional<ConfigKeys::EdgeType> getPaddingKey() const override` — forwards `PanelConfig::getPaddingKey()`. ⚠ **This panel does not lay its children out from `getContentBounds()`**, unlike every other converted component: the header is a child spanning the panel's full top edge, which is *inside* the padding band, so the content box is the wrong rectangle for placing it. The padding is read through `getContentTop()` instead. This is the one place the band vocabulary and the code deliberately diverge.

**Private fields**
- No `lowerOffset` field. It was a private `int lowerOffset = 3`, zeroed in the constructor when headerless, until 2026-08-07 — see History.
- `int oldHeight` — height saved on `minimize()`, restored on un-minimize.
- `bool minimized` — current minimize state.
- `bool floating` — current floating state; the source of truth pushed to the header.
- `std::unique_ptr<HeaderComponent> header` — built only if `config.hasHeader()`.
- `std::set<juce::Component*> childrenHiddenBySelf` — children this panel's own `updateChildVisibility()` pass hid, kept in sync (`erase` on show, `insert` on hide) so a transient starvation doesn't hide a child forever.

- `onInitPreset` — fired when this panel's header's preset browser selects Init Preset. Never fired
  by a panel with no header, or whose header declares no preset browser.

## Source files

**Documents this file:**
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)

## Keyboard navigation (2026-10-04)

- A panel is Transparent until `setNavigationLevel(true)`, because a level is a bordered panel or card and not every panel is one.

## Kept child (2026-10-05)

- A minimized panel can keep one child showing, because the modulation dock's assignment bar is the only way to arm a modulator.

- 2026-10-23: `onInitPreset` is replaced by `getPresetBrowser()`, so the editor binds the header's browser itself.

## 2026-10-28 — A panel can leave its top edge undrawn

`setTopOutlineDrawn(false)` replaced placing a panel one row outside its parent to hide that edge under the parent's clip, because the layout lint requires every child inside its parent.

**Visibility leaves mouse settings alone (2026-10-29).** `updateChildVisibility()` only toggles visibility, because forcing `setInterceptsMouseClicks` on visible children turned the editor's mouse-transparent navigation regions into click catchers after the first resize.
