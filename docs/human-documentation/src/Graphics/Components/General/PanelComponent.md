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
The base container widget for the plugin's panelled UI: draws background/outline, optionally owns a [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md), and gives subclasses (e.g. [`OvertoneComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md)) a `getContentTop()` layout anchor plus minimize/floating/close behavior for free.

## Design reasoning

**Outline visibility is derived from a colour, not a bool field — because of a circular-include constraint.** [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md) has no `hasOutline` flag. `PanelComponent::paint()` resolves `outlineMainKey` to a [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) and skips drawing the border only if that colour resolves to `ColorManager::Transparent`. This existence-via-transparency approach (matching how header/other optional visuals resolve elsewhere) isn't the "presence of an optional key" pattern used for `headerKey` — `PanelConfig` genuinely cannot ask [`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) whether a colour is transparent itself without introducing a circular include against `ConfigFactory.h`, so the check is pushed to `PanelComponent::paint()`, the one place that already resolves the colour to paint it.

**`close()`'s host-window-aware branching was built to avoid depending on the host's own window chrome — an assumption that may no longer hold.** When the panel's parent is a `juce::AudioProcessorEditor`, `close()` looks for an outer `juce::DocumentWindow` to close, or quits standalone, rather than just detaching itself — the original intent was for the plugin to manage its own "close the whole window" behavior without relying on whatever window frame a given host provides. Since writing this, it's come to light that many hosts don't allow a plugin editor with no host-provided window at all, which may make this branch's premise moot. **Flagged below as an open question rather than resolved now.**

**`updateChildVisibility()`'s routine-resize guard used to be a permanent one-way hide (fixed 2026-07-10, resizes plan §4.1).** The original guard (`if (!force && !child->isVisible()) continue;`) couldn't distinguish "hidden by external logic" (an inactive tab — must stay hidden through a routine resize) from "hidden by this panel's own previous pass" (a child transiently starved above `getContentTop()` — should come back once its bounds are valid again). Both looked identical from `isVisible()` alone, so a transient starvation permanently swallowed the child: it never returned even after later resizes made its bounds valid again. Fixed by tracking the distinction directly rather than inferring it — `childrenHiddenBySelf` (a `std::set<juce::Component*>`) records which children *this panel* set invisible; those are always re-evaluated on the next pass regardless of the `force` guard, while children never in that set (externally hidden) still get skipped exactly as before.

## History & evolution

**Monolithic origin (pre-2026-06-27).** `PanelComponent` originally drew its own header, owned the close/minimize `ButtonComponent`s, and worked out which button was hit via its own `mouseUp`. It was the single most duplicated thing in the early UI — [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) built 7 of them inline with 15+ arguments each, five tab panels identical but for header text. That duplication is what drove the 2026-06-27 header-panel-config session, which extracted [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) out of it and created the whole `Configs/` system.

**Inheritance from day one, briefly muddled, then reaffirmed (2025 → 2026-07-05).** `PanelComponent` has been subclassed since 2025 — `OvertoneComponent : public PanelComponent` exists at `0b13e01`, 2025-11-02, predating this repo — because the developer "started using inheritance because JUCE uses it naturally," not from a weighed comparison.

A short *composition* period followed and became "a bit of a mixed mess." The 2026-07-05 component-manager consolidation resolved it by unifying onto inheritance: composition was formally proposed there and **rejected**, because three cross-cutting needs — keyboard-focus/accessibility ID, a uniform `isResizable()`, and default-size-from-config for Units — each need exactly one home, which is a shared base class rather than composition. Inheritance and composition are not in tension here: everything derives `BaseComponent`, so `PanelComponent` is subclassed *and* is a `BaseComponent`, while `Units/` compose `BaseComponent` widgets and are `BaseComponent`s themselves. See [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).

**Dead weight from the pre-config era was removed 2026-07-04.** A large commented-out constructor sat in
`PanelComponent.h` taking a flat list of bools, colours and strings directly — the literal fossil of the
"plain components with setters" era described in `src/Graphics/_module.md` — alongside three private fields
(`characterMultiplier`, `barrierMultiplier`, `headerBaseline`) that nothing read. All were confirmed dead
rather than groundwork before deletion.

**Per-axis fixed-size forwarding replaced the `bool resizes` flag (2026-07-10, resizes §4.2).** `PanelComponent` now overrides `getFixedWidth()`/`getFixedHeight()` to forward `PanelConfig`'s per-axis `std::optional<int>` fields verbatim, dropping the old whole-component resizable bool. `TuningPanel`'s entry (`fixedWidth = 200`, `fixedHeight = std::nullopt`) is the concrete case this exists for — a single bool couldn't express "fixed width, flexible height." The `updateChildVisibility()` `childrenHiddenBySelf` fix (Design reasoning above) is from the same resizes work (§4.1).

## Open questions / friction with Plugin-vision

- **`close()`'s "avoid the host's window chrome" branch may be obsolete.** Needs revisiting once it's confirmed which hosts actually require a native host window around the plugin editor — if none can be avoided, the `DocumentWindow`/standalone-quit special-casing in `close()` may be simplifiable to a plain `removeChildComponent` + delete path.
- **`minimize()` and `resized()` currently assume a header exists, but are meant to tolerate headerless panels too.** This isn't leftover dead logic — it's driven by a decision that panel state fields (`floating`, `minimized`) may end up being driven from outside the panel itself (not only from the header's own close/minimize buttons), so a headerless panel still needs to support being minimized programmatically. The current code doesn't fully handle that case yet (see the in-code "Needs attention" comment on `minimize()`).
- **`minimizeDirection` (or equivalent) is a confirmed, concrete gap, not speculative.** Today, minimizing always anchors to the header and shrinks height. `ModulationPanel` needs the opposite: collapse and snap to the bottom of its assigned space instead of leaving empty space below a header that stays in place. See the updated entry in `docs/overviews/2026-07-04_future-architecture-snapshot.md`.

## Reference

Every member of `PanelComponent`, one line each, grouped by role.

**Lifecycle and JUCE overrides**
- `explicit PanelComponent(ConfigKeys::PanelType key)` — resolves `PanelConfig` from `ConfigFactory`; builds a `HeaderComponent` from `config.getHeaderKey()` when present, wires its close/minimize callbacks, and pushes the initial `floating` value down.
- `~PanelComponent() override` — empty; default member teardown.
- `void paint(juce::Graphics&) override` — fills the background colour, and draws the outline unless it resolves to `ColorManager::Transparent`.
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
- `int getContentTop() const` *(protected)* — header strip height plus `lowerOffset`. Subclasses must lay out their own children starting here (see `conventions.md`).
- `const PanelConfig& config` *(protected)* — resolved style data.

**Private helpers**
- `int headerStripHeight() const` — resolves `HeaderConfig::getHeight()` via `ConfigFactory`, or 0 when headerless.
- `void updateChildVisibility(bool force = false)` — shows or hides children based on whether they sit below `getContentTop()` and whether the panel is minimized. `force` re-applies even to already-hidden children, and a child in `childrenHiddenBySelf` is always re-evaluated regardless of `force` (see Design reasoning).

**Private fields**
- `int lowerOffset` *(default 3)* — extra gap below the header strip before content starts; forced to 0 when headerless.
- `int oldHeight` — height saved on `minimize()`, restored on un-minimize.
- `bool minimized` — current minimize state.
- `bool floating` — current floating state; the source of truth pushed to the header.
- `std::unique_ptr<HeaderComponent> header` — built only if `config.hasHeader()`.
- `std::set<juce::Component*> childrenHiddenBySelf` — children this panel's own `updateChildVisibility()` pass hid, kept in sync (`erase` on show, `insert` on hide) so a transient starvation doesn't hide a child forever.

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
- [`src/Generators/OvertoneGenerator/OvertoneComponent.h`](src/Generators/OvertoneGenerator/OvertoneComponent.h)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.cpp`](src/Generators/OvertoneGenerator/OvertoneComponent.cpp)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
