# Addictive — Codebase Overview

_Generated: 2026-06-28. Companion to [`2026-06-27_codebase-overview.md`](2026-06-27_codebase-overview.md) and [`2026-06-26_codebase-overview.md`](2026-06-26_codebase-overview.md). Revisit after each major feature sprint._

The 06-27 snapshot ended with the config refactor **partially wired** (header drawing migrated but not owned by `PanelComponent`, `ConfigFactory` an empty stub) and flagged a visibly-broken UI (panels rendered no headers). That work has since been committed (`c4901a0`), and **today's session finished and extended the entire config-driven UI system.** This document focuses on:

1. What changed today — completing and extending the UI refactor.
2. The **fundamental design of the refactored UI system** (the core deliverable).
3. New **conventions & practices** introduced today.
4. Status of the prior overview's open items.
5. Remaining issues (UI loose ends + the deferred engine bugs).
6. Future upgrades from `TODO.txt`, and an **overall plan for the next steps**.

---

## 1 — What changed today (2026-06-28)

A long, incremental session that took the config system from "data layer done, wiring unfinished" to "every Graphics component and Unit is config-driven, vended by a complete `ConfigFactory`," plus a set of usability improvements on the harmonic editor.

### 1.1 — Config system completion
| Area | Change |
|------|--------|
| `ConfigFactory` | Built out from stub → full `getInstance()` singleton. One typed `std::map<EnumType, XxxConfig>` **per config type**, each with a `getXxxConfig(key)` (`.at()`) and `setXxxConfig(key, …)` (`insert_or_assign`). Constructor populates all entries, **leaf configs before the parents that embed them**. |
| All panels via factory | `PluginEditor` now holds **no config members** — `MainPanel`, `TabPanel`, `ModulationPanel`, `OscillatorPanel` are pulled from the factory by key. The four tab panels + settings share one `TabPanel` config instance. |
| New component configs | `ButtonConfig`, `BoxSliderConfig` (later split — see 1.3), `DraggableTextLabelConfig`, `HorizontalViewportConfig` (Components) and `TuningConfig` (Units). Each follows the dual-Doxygen shape. |
| Components converted | `ButtonComponent`, `BoxSliderComponent`, `DraggableTextLabel`, `HorizontalViewport`, `TuningComponent` all take a single `const XxxConfig&` (plus runtime args). Dead default constructors removed. |
| Child-config embedding | `HeaderConfig` embeds a `ButtonConfig` (its close/minimize buttons); `TuningConfig` embeds a `DraggableTextLabelConfig` (its five fields) — mirroring `PanelConfig`'s `std::optional<HeaderConfig>`. |

### 1.2 — Header ownership + PanelComponent subclassing contract
- `PanelComponent` now **owns** its `HeaderComponent` (created when `config.hasHeader()`), `addAndMakeVisible`s it, and wires `header->onClose`/`onMinimize` to `close()`/`minimize()`. The old duplicate `closeButton`/`minimizeButton` + `mouseUp` were removed.
- `isFloating`/`hasOutline` were reclassified: **floating is runtime panel state** (`PanelComponent::isFloating()`/`setFloating()`), pushed to the header via `HeaderComponent::setFloating()`/`setOutline()`. They are no longer config fields on the header.
- Added `PanelComponent::getContentTop()` (header height + `lowerOffset`) as the single source of truth used by both `updateChildVisibility()` and subclass layout. Fixed two subclass bugs surfaced by `OvertoneComponent`: children were hidden (visibility pass ran before they were positioned / threshold mismatch) and minimize→restore left them invisible (`updateChildVisibility(bool force)` now distinguishes the authoritative minimize action from passive resizes).

### 1.3 — Box slider split + LookAndFeel retirement
- `BoxSliderComponent`/`BoxSliderConfig` split into **`VerticalBoxSliderComponent`** (harmonic volume/phase) and **`HorizontalBoxSliderComponent`** (zoom/slope), each with its own config — a strict 1-to-1 component↔config match. The vertical variant hardcodes its style (vertical, no text box, 0..1 range, linear skew); the horizontal leaves the range to the caller.
- `BoxSliderLookAndFeel` **deleted** and the now-empty `Graphics/LookAndFeels/` folder removed; the sliders self-paint. `paint()` now chooses fill direction by **slider style**, not aspect ratio (fixes a wide-but-vertical slider drawing horizontally).

### 1.4 — Harmonic-editor usability (the modifier work)
- **Custom incremental drag** on both box sliders: each drag event is scaled by the sensitivity *at that instant* and accumulated in proportion space, so the modifier is read **live** and there's no jump. `onDragStart`/`onDragEnd` still fire from the base `mouseDown`/`mouseUp` (verified against JUCE source) so the viewport-scroll toggle keeps working.
- **Ctrl = fine control:** ×4 drag distance while held, engaging/disengaging mid-drag. The old JUCE modifier velocity-swap ("strange ctrl mode") was disabled. Drag sensitivity now lives in the box-slider config.
- **Ctrl also bypasses the 0.5 snap** on the vital side (slope = 1), letting the user edit finely around the standard saw series. Gated in all three places it could reassert (the slider `onValueChange`, the inverse-slope calc, and the `parameterChanged` round-trip), each polling Ctrl live.
- **Double-click reset is now slope-aware:** the slider's double-click-return value is recomputed to the *sloped* default whenever the slope changes, so a reset lands on the standard series at the current slope instead of the slope-0 position.

### 1.5 — Smaller fixes & docs
- `ButtonComponent::mouseExit` dead `false;` → `hovering = false;` (the long-standing Bug #2 from 06-26). Removed the leftover `DBG()` in `DraggableTextLabel::paint`.
- `build_release_vst3.py` now keys its "already configured?" check off `CMakeCache.txt`, not the folder's existence — fixes the Release build failing with *"missing CMakeCache.txt"* against a stale empty `VST3 Release/` dir.
- `CLAUDE.md` and `docs/structure.md` substantially expanded (see §3).

---

## 2 — The refactored UI system (fundamental design)

This is the heart of the project now. Every custom graphical element is **config-driven**: a value object carries all of its style, and the component receives exactly one of them.

### 2.1 — Configs are value objects, vended by `ConfigFactory`
```
ConfigFactory (singleton, getInstance())
  ├── std::map<PanelType,               PanelConfig>
  ├── std::map<HeaderType,              HeaderConfig>           (embeds ButtonConfig)
  ├── std::map<ButtonType,              ButtonConfig>
  ├── std::map<VerticalBoxSliderType,   VerticalBoxSliderConfig>
  ├── std::map<HorizontalBoxSliderType, HorizontalBoxSliderConfig>
  ├── std::map<LabelType,               DraggableTextLabelConfig>
  ├── std::map<ViewportType,            HorizontalViewportConfig>
  └── std::map<TuningType,              TuningConfig>           (embeds DraggableTextLabelConfig)
```
- **One map per config type** (not one big heterogeneous map) — configs are flat value objects with no common base, so each getter returns the exact `const XxxConfig&` with no casting or `variant`/`any`.
- A component takes a **single `const XxxConfig&`** and holds it for its lifetime. Per-instance *content* (a button's label, a label's bound `parameter&`/`decimalPlaces`) stays a constructor argument so one config serves many instances and the factory's key count stays low.
- **Parent configs embed child configs by value** (`PanelConfig`→`std::optional<HeaderConfig>`→`ButtonConfig`; `TuningConfig`→`DraggableTextLabelConfig`). Presence of an optional child encodes intent (a panel with a header vs. without) — no separate `bool` flag.
- **Lifetime:** the factory singleton outlives every component, so a `const&` into its maps is always valid; `std::map` is node-based so references survive later inserts. `PluginEditor` therefore owns no config members. The only place the old declaration-order rule still applies is a component owning a config *by value* (e.g. `HarmonicEditor`'s two local `PanelConfig`s).

### 2.2 — Config data vs. component state
A config is **immutable, shared style**. A component may still hold its own fields, but only for **runtime state that changes per-instance** (e.g. `PanelComponent::floating`, `minimized`). When such state must be rendered by a child, the owner is the single source of truth and **pushes it down via a setter** rather than duplicating it in the child's config.

### 2.3 — `resizes` groundwork
Every config carries a `bool resizable` / `isResizable()` (trailing `resizes` ctor arg) meaning the element rescales with its parent (`true`) or keeps a fixed shape (`false`). **It is threaded through but not yet consumed** by any `resized()` — the behaviour pass is still to come. It is **duplicated per config**, not held in a base class (the deliberate decision was to keep configs flat).

### 2.4 — `PanelComponent` subclassing contract
A subclass overriding `resized()` must: lay its children out starting at `getContentTop()`, and call `PanelComponent::resized()` **last** (after positioning them), so the base header layout + visibility pass see real bounds. Minimize/restore is authoritative over content visibility (`updateChildVisibility(true)`); routine resizes are passive. `OvertoneComponent` is the reference example.

### 2.5 — Box-slider drag model
Both box sliders drive the drag themselves (snap-to-mouse off, JUCE velocity-swap disabled): each mouse delta is scaled by the live sensitivity and accumulated in proportion space (unsnapped, so snapped sliders like zoom don't stall). This is what makes the live-Ctrl fine mode possible. The two variants currently **duplicate** this logic — the obvious factor-out point if a third variant appears.

---

## 3 — New conventions & practices (documented in `CLAUDE.md`)

| Area | Convention |
|------|-----------|
| **Coverage** | Every Graphics component/Unit is config-driven; new components ship with a matching `<Name>Config` + a `ConfigFactory` map/enum/getter. Strict 1-to-1 component↔config. |
| **Content vs. style** | Configs hold only shared style; per-instance content (labels, bound params, decimalPlaces) stays a ctor arg to keep config count low. Live `juce` references can never live in a value config. |
| **`resizes`** | Duplicated per config (not a base class); groundwork only, not yet consumed. |
| **Subclassing `PanelComponent`** | `getContentTop()` for child layout; base `resized()` called last; minimize authoritative, resizes passive. |
| **Doxygen** | Full `@param` list on **both** the class block and the constructor, so CLion shows it both at construction sites (class doc) and in the parameter-info popup. |
| **Modifier keys** | **Ctrl = finer control** (live-read via `getCurrentModifiersRealtime()`, e.g. ×4 drag, snap bypass); **Alt = alternative tool**; **Shift = modulation** (TBD). New section "Usability & design practices" in `CLAUDE.md`. |
| **Planned systems** | The manual/preset system, configurable-constants system, and logging system (from `TODO.txt`) are now described in `CLAUDE.md` as the agreed direction. |

`docs/structure.md` is up to date with the split box sliders, all new configs, and the removed `LookAndFeels/` folder.

---

## 4 — Status of the 06-27 overview's open items

| 06-27 item | Status now |
|------------|-----------|
| §5.1 — `PanelComponent` renders no header (visual regression) | ✅ **Fixed** — owns + lays out `HeaderComponent`, wires callbacks. |
| §5.2 — `ConfigFactory` empty stub | ✅ **Done** — full singleton vending all config types. |
| §5.3 — `lowerOffset` double-count in `HeaderComponent` | ✅ Resolved during the header-height rework (`getContentTop`). |
| §5.4 — commented-out 15-arg constructor | ⚠️ Still present in `PanelComponent.h` (the old multi-arg block). Safe to delete. |
| §5.6 — duplicate close/minimize buttons in `PanelComponent` | ✅ Removed. |
| §6 🔴1 — `ButtonComponent` `false;` bug | ✅ Fixed. |
| §6 🔴2/3 — CWG 1626 `constexpr layout{}` in `OvertoneComponent.h`/`HarmonicEditor.h` | ❌ **Still open** — clang build-breakers; untouched today. |
| 9.3 — `decimalPlaces` into `ParameterConfigs` | ❌ Still hardcoded at the `makeLabel` sites (now passed as a ctor arg to `DraggableTextLabel`). |
| 9.4 — config-driven layout | 🟡 Style layer complete; structural layout constants still in `PluginEditor.cpp`. The `resizes` field is the seed for the layout-behaviour half. |
| 9.5 — HeaderComponent split | ✅ Complete and owned. |
| Engine wiring (tuning), Bugs #4/#5/#6 | ❌ Untouched — see §5. |

---

## 5 — Remaining issues

### UI / tooling (introduced or still open)
- **Behaviour change to flag:** zoom & slope sliders now use relative drag (no click-to-jump) and the live-Ctrl fine mode, matching the harmonic sliders. Intentional, but a UX shift worth confirming feels right.
- **Drag logic duplicated** across `VerticalBoxSliderComponent` and `HorizontalBoxSliderComponent` — factor out when a third variant appears.
- **CWG 1626 conformance errors** (`OvertoneComponent.h`, `HarmonicEditor.h`) — still present; will break a clang/clang-tidy build (MSVC tolerates them).
- **Commented-out dead constructor** in `PanelComponent.h`.
- The `resizes` field exists everywhere but does nothing yet.

### Engine / generation (deliberately deferred — developer will revisit later)
The synthesis-side bugs from prior overviews remain open and are **out of scope for the current UI focus**:
- **Bug #4 (UNSAFE):** `activeNotes` shared across audio/message threads without synchronisation.
- **Bug #5 (LEAK):** inactive notes never removed from `activeNotes`.
- **Bug #6 (STUB):** `getStateInformation`/`setStateInformation` empty — no state persistence (also blocks presets).
- **Tuning not wired to the engine:** the `TuningComponent` UI writes to the APVTS, but `OvertoneEngine::noteOn` still derives frequency straight from the MIDI note (see 06-27 §4 for the exact wiring plan).

---

## 6 — Future upgrades (`TODO.txt`)

| # | Item | Depends on / notes |
|---|------|--------------------|
| Configurable constants | Live-editable constants via in-plugin menu, exportable as `.json` for release. | Composes with the existing `GraphicsImporter`/skin `.json` pipeline and `ConfigFactory`. |
| Logging system | In-plugin log window for activity/errors (DAW-friendly, where `DBG()` is invisible); may double as a command input for the constants above. | Pairs with the constants console — shared UI surface. |
| Config classes for all components | ✅ **Largely delivered today.** Remaining: anything new ships with its config. |
| Preset browser + manual buttons | Per-component presets; manual-mode tooltips; manual PDF/`.md` viewer. As header components. | Presets are parameter snapshots → **blocked on state persistence (Bug #6)**. |
| `resizes` + `minimizeToBottom` + floating/detach panels | Implement the layout-behaviour half: consume `resizes`, add `minimizeToBottom` (modulation panel), draggable floating panels, possibly detach-to-window. | Builds directly on today's `resizes` groundwork and `floating` state. |
| Tuning → engine + TuningComponent redesign | Wire the 5 tuning params into `OvertoneEngine`; redesign the tuning layout (stacked octave/semitone/cent + label/display pairs), introduce a `StaticTextLabelComponent` + config, mark the unit non-resizing. | Engine wiring per 06-27 §4. |

---

## 7 — Overall plan for the next steps (recommended order)

The UI architecture is now solid and consistent; the project is well-placed to either deepen the UI or close the audio loop. Suggested sequencing:

1. **Quick hygiene pass (small, high-value).** Fix the two CWG 1626 conformance errors (explicit aggregate init), delete the commented-out `PanelComponent` constructor. Keeps a clang/clang-tidy build green and the tree clean before the next feature.
2. **Implement `resizes` behaviour + the structural-layout half of 9.4.** This is the natural next UI step — the field, the `floating` state, and `minimizeToBottom` all belong together, and it finally makes layout config-driven end to end. Start with consuming `resizes` in `resized()`, then `minimizeToBottom` for the modulation panel, then floating/draggable panels.
3. **Wire tuning into the engine** (06-27 §4) and move `decimalPlaces` into `ParameterConfigs` while in that neighbourhood. Closes the most visible "does nothing" gap, and is the developer's stated longer-term target.
4. **State persistence (Bug #6)**, then the **configurable-constants + logging window** (shared UI surface). Persistence unblocks presets and is foundational for everything user-facing.
5. **Preset browser + manual system** last — it depends on (4) and is the largest feature.
6. **Engine robustness (Bugs #4/#5)** whenever the synthesis code is next opened — not blocking UI work, but required before shipping.

The tuning-component redesign (TODO line 11) slots in alongside (3); it also motivates the planned `StaticTextLabelComponent` + config, a clean exercise of the now-established pattern.

---

_End of overview. Correct any inaccuracies directly in this file and re-date the heading. Prior snapshots remain valid for the engine internals and the full pre-refactor bug inventory; this file supersedes the UI-system sections._

---

## Appendix A — Config keys conversion (later 2026-06-28)

A second sitting the same day reworked the config system's *plumbing* (not its concepts). The body above describes the system as it stood mid-refactor — **embedded child configs, `.h`/`.cpp` config pairs, and the original component names.** This appendix records the three phases that superseded those details. Concepts (§2.2–§2.5) are unchanged; the data flow and naming below replace §1.1, §1.3 names, and §2.1.

### A.1 — Phase 1: header-only configs
Every config is a pure value object (data + getters, no out-of-line logic), so each one was merged into a single header — constructor defined inline in the class, the `.cpp` deleted. `ConfigFactory.cpp` is now the **only** `.cpp` left under `Configs/`. Fewer files; the factory is the one place configs are built.

### A.2 — Phase 2: component & config renames
Components were renamed **primary-function-first, qualifier last, ending in `Component`**, so relatives sort together. A component's config shares its name with `Config` for `Component`.

| Old | New |
|-----|-----|
| `DraggableTextLabel` | `TextLabelDraggableComponent` |
| `StaticTextLabel` | `TextLabelStaticComponent` |
| `VerticalBoxSliderComponent` | `BoxSliderVerticalComponent` |
| `HorizontalBoxSliderComponent` | `BoxSliderHorizontalComponent` |
| `HorizontalViewport` | `ViewportHorizontalComponent` |

(Configs renamed in lockstep: `TextLabelDraggableConfig`, `TextLabelStaticConfig`, `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig`, `ViewportHorizontalConfig`.) `ConfigFactory`'s enums, maps and getters were renamed to match and are declared in alphabetical order mirroring the `Graphics/Components` file order.

### A.3 — Phase 3: full key-based config passing (the core change)
**Configs no longer embed child configs by value — they hold the child's *key*.** This is the fix that makes the skin system real: an embedded copy goes stale when the shared instance in the factory is edited, whereas a key always resolves to the one true instance.

- **New `ConfigKeys.h`** holds every key enum (one per config type) plus the canonical naming/ordering conventions comment. The enums had to leave `ConfigFactory.h`: once configs reference key types, keeping them in the factory header creates a cycle (factory includes the configs; the configs would include the factory). `ConfigKeys.h` is dependency-free and included by both sides.
- **Configs hold keys:** `PanelConfig` → `std::optional<ConfigKeys::HeaderType>`; `HeaderConfig` → optional `ButtonType` close/minimize keys; `TuningConfig` → its field/descriptor keys. Presence of the optional still encodes "build this child."
- **Components take a key, not a config:** every ctor now takes a `ConfigKeys::XType` and resolves its own config in the init list (`config(ConfigFactory::getInstance().getXConfig(key))`). A parent passes its child's key straight down (`HeaderComponent(config.getHeaderKey())`). Construction sites shrink to a key plus per-instance content. Trade-off: every component now depends on the `ConfigFactory` singleton.
- **`ConfigFactory` construction is flat** — configs are built with child keys, so there's no longer a leaf-before-parent ordering requirement (this **reverses** §1.1's "leaf configs before the parents" note). Maps/getters/setters use `ConfigKeys` types in alphabetical order.
- **`HarmonicEditor`'s two local `PanelConfig` members are gone** — they became factory entries (`HarmonicBorderPanel`, `HarmonicContentPanel`). **No component or editor holds a config by value any more**, so the §2.1 declaration-order caveat no longer applies anywhere.
- **`PanelComponent::headerStripHeight()`** is the new home for the parent-reads-child pattern: holding only the header key, the panel resolves the `HeaderConfig` from the factory to compute its header strip height.

### A.4 — Key naming/ordering ruleset (now in `ConfigKeys.h` + `CLAUDE.md`)
1. Enums/maps declared alphabetically, mirroring `Graphics/Components` file order.
2. Component classes/files end in `Component`, primary-function-first.
3. A config shares its component's name (`Config` for `Component`); so does its factory map.
4. Keys grouped by the element they configure, general key first then specifics; an underscore marks a key for one specific parameter (`TuningTextLabelDraggable`, `TuningTextLabelDraggable_Octave`, `TuningTextLabelDraggable_CoarsePitch`).
5. When one general config isn't enough, append the distinguishing style with no underscore (`TuningTextLabelDraggableBold`).

### A.5 — Status & open points
- Compiles clean; **functional testing deferred to 2026-06-29** before further work.
- Non-tuning key names (`ControlBoxSliderHorizontal`, `HarmonicBoxSliderVertical`, `HarmonicViewportHorizontal`, `TuningTextLabelStatic`, `HarmonicBorderPanel`, `HarmonicContentPanel`) were chosen during conversion and are easy to revise.
- The §5 issue list still applies, **except** the box-slider drag duplication note — that code is unchanged but now lives under the renamed components. The CWG 1626 errors and the commented-out `PanelComponent` ctor remain open.

_End of appendix._
