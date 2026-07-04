# StateColorConfig — Keyed-State Refactor

Planning session output (grilled via `/grill-me`), 2026-07-04. Resolves the second Known Issue
from the new-file config-scaffolding plan (since archived to
`docs_old/plans/2026-07-04_new-file-config-scaffolding.md`): `StateColorConfig`'s fixed
base/hover/select triple doesn't scale as more component types share the config, and the exact
number of interaction states a role needs varies (some need 1, some 3, some may eventually need
more).

## Context — what problem this solves

Today `StateColorConfig` (`src/Graphics/Configs/Shared/StateColorConfig.h`) is a fixed triple:
`base` (mandatory) plus optional `hover`/`select`, each falling back through a hardcoded chain
(select → hover → base). Every call site reads `.getBase()` / `.getHover()` / `.getSelect()`.

Confirmed while grilling this refactor:
- Every one of the 61 `stateColorConfigs.emplace(...)` entries in `ConfigFactory.cpp` today either
  sets **all three** values explicitly, or leaves **both** hover and select as `std::nullopt`. None
  rely on the chain (select falling through to hover). So flattening the fallback to
  "any unset state → base directly" is a behavior no-op for all existing data.
- A grep of every `.getBase()`/`.getHover()`/`.getSelect()` call site (`ButtonTextComponent`,
  `ButtonIconComponent`, `MenuItemComponent`, `MenuDropdownComponent`, `PanelComponent`, etc.)
  confirms only these two states are actually read anywhere today — this refactor seeds the new
  system with exactly `Hover` and `Select`, nothing more (no `KeyboardSelected`, no speculative
  states — those get added later, when whatever needs them is actually built).

**Explicitly out of scope** (resolved during grilling):
- No compositing/priority system — a component still tracks and requests exactly **one** active
  state at a time, same responsibility split as today. If two conditions can be true at once and
  need a distinct look, that combination becomes its own named `State` value later, not a
  composited pair.
- No keyboard-navigation input handling — this plan only gives `StateColorConfig` the capability
  to hold a color for a `KeyboardSelected`-like state *if and when* one is added; it does not add
  that state now, and does not wire any actual focus-tracking into any component. Same posture as
  today's `resizable` flag: capability exists, nothing consumes it yet.
- `scripts/new_file.py`'s colour-role interview and `docs/conventions.md` are updated in **Phase 2**
  below, after Phase 1 is implemented and tested — not simultaneously.

---

## Status

**Last completed (2026-07-04)**: the Appendix (three autonomous research passes, A.1–A.15 and
B.0–B.11) was moved out of this plan into its own overview,
`docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md`, so this plan stays
focused on Phases 1–3. Nothing in that appendix's content changed — it's still left to process
(none of its recommendations have been folded into `plugin-vision.md`/`conventions.md`/new plans
yet, beyond what it already notes as distributed at its own end).

**Phase 1 is now implemented** (1.1: `StateColorConfig.h` rewritten to the `base` +
`std::map<State, ColorManager::Type>` shape; 1.2: `ConfigFactory.cpp`'s constructor migrated —
`using enum StateColorConfig::State;` added, all 49 single-state entries dropped their trailing
`std::nullopt, std::nullopt`, all 12 three-state entries converted to the
`{ {Hover, ...}, {Select, ...} }` map-literal shape). Confirmed only `ConfigFactory.cpp` constructs
`StateColorConfig` anywhere in `src/` — every other call site only calls `getBase()`/`getHover()`/
`getSelect()`/`getStateColorConfig()`, unchanged. **Not yet done**: 1.3 (build + visual comparison
testing) — needs the developer to compile and check, per `CLAUDE.md`'s "don't compile" constraint.

**Phase 2 is now implemented too** (ahead of Phase 1.3's build/visual-comparison testing, per explicit
instruction rather than the plan's default ordering): 2.1 — `scripts/new_file.py`'s colour-role
interview now parses `StateColorConfig::State` from `StateColorConfig.h` itself
(`all_state_color_states()`) and replaces the old binary "Single/3-state" menu with a multi-select
(`ask_multi_select`) over whatever states currently exist; `ColorRole` swapped `three_state`/`hover`/
`select` for a `states: dict[str, str]` map, and the generated `ConfigFactory.cpp` emplace line builds
the `(base, { {State, colour}, ... })` shape, omitting entries for states the role didn't select.
Syntax-checked via `python -m py_compile`, not run end-to-end (needs a real interview session to fully
exercise). 2.2 — `docs/conventions.md` rule 6's parenthetical now describes the open-ended state set,
plus a new "Two different 'state' axes" note disambiguating `ConfigKeys::StateColorType` from
`StateColorConfig::State`; `docs/glossary.md`'s `StateColorConfig` entry updated to match and
cross-reference that note. 2.3 — confirmed moot: the archived scaffolding plan's Known Issue bullet was
already marked "Scoped and planned 2026-07-04" pointing at this exact plan, so no further edit needed.

**Phase 3 is now implemented too** (3.1/3.2/3.3, ahead of Phase 1.3's build/visual-comparison testing,
per explicit instruction): 3.1 — removed `PresetBrowserComponent`'s unused `registry` field/parameter
(header, `.cpp`, and the one real call site in `PluginEditor.cpp:43` that passed
`&p.getParameterRegistry()`); `HeaderComponent.cpp`'s call site already passed no registry, so it
needed no change. 3.2 — `ButtonTextComponent`, `ButtonIconComponent`, `MenuItemComponent`, and
`MenuDropdownComponent` all replaced their cached `current*` colour members with a `pressed`/
`hovering` flag pair, a `currentState()`/`State` enum, and a private `resolveColor()` helper called
fresh from `paint()`; `MenuDropdownComponent::ListHolder`'s own `paint()` was untouched (already
resolved fresh, no gap). 3.3 — `PresetBrowserConfig` gained the `resizable`/`isResizable()` field
mirroring `TuningConfig`'s shape; both `ConfigFactory.cpp` call sites pass `false`, matching
`TuningConfig`'s own unconsumed-groundwork default. All three sub-phases' doc-update steps were also
done: `docs/human documentation/src/Graphics/Units/_module.md` and `PresetBrowserComponent.md` (3.1),
`Components/_module.md` plus the four per-file docs — `ButtonTextComponent.md`,
`ButtonIconComponent.md`, `MenuItemComponent.md` (not explicitly named in 3.2's doc-update step but
sharing the same stale gap, so updated for consistency), `MenuDropdownComponent.md` (3.2) — each
marked the relevant gap resolved rather than open. Verified via grep that no `current(Background|
Outline|Text|Icon)` references remain anywhere in `src/` or the human documentation.

**Not yet done, plugin-wide**: Phase 1.3 — build + visual-comparison testing. This now needs to cover
Phases 1, 2 (scaffolder), and 3 (four widgets' hover/select/press behavior, `PresetBrowserComponent`'s
simplified signature) together, since none of it has been compiled or run yet.

**Next step**: developer builds and visually/behaviorally verifies the full set of changes. No further
plan steps are unimplemented — this is the plan's final restpoint before that verification.

---

## Phase 1 — `StateColorConfig` refactor + `ConfigFactory.cpp` migration

### 1.1 — New `StateColorConfig.h` shape

```cpp
#pragma once

#include <map>

#include "Core/Managers/ColorManager.h"

//==============================================================================

/**
    A named group of colors describing one visual role (e.g. "a button's background") across
    interaction states. base is mandatory and always present; any other state (Hover, Select, ...)
    is optional per role and silently falls back to base when not set for that role — there is no
    fallback chain between non-base states, so getHover() never falls back to getSelect() or
    vice versa, only ever straight to base.

    Adding a new interaction state to the project (a fourth possible value beyond Hover/Select) is
    a two-step, additive change confined to this file: add the enum value to State, then add its
    own get<State>() getter below (each getter is a one-line call to the private resolve()).
    Existing roles are unaffected — a role that never defines the new state simply keeps
    resolving it to base, with no change to its constructor call in ConfigFactory.cpp.

    @param base   Color for the resting/default state. Always present.
    @param states Map of any other states this role defines a color for. States left out of the
                  map resolve to base. Empty by default (single-state role).
*/
class StateColorConfig
{
public:
    enum class State
    {
        Hover,
        Select,
    };

    /**
        @param base   Color for the resting/default state. Always present.
        @param states Map of any other states this role defines a color for. States left out of
                      the map resolve to base. Empty by default (single-state role).
    */
    explicit StateColorConfig(ColorManager::Type base, std::map<State, ColorManager::Type> states = {})
        : base(base), states(std::move(states))
    {
    }

    [[nodiscard]] ColorManager::Type getBase()   const { return base; }
    [[nodiscard]] ColorManager::Type getHover()  const { return resolve(State::Hover); }
    [[nodiscard]] ColorManager::Type getSelect() const { return resolve(State::Select); }

private:
    [[nodiscard]] ColorManager::Type resolve(State state) const
    {
        const auto it = states.find(state);
        return it != states.end() ? it->second : base;
    }

    ColorManager::Type base;
    std::map<State, ColorManager::Type> states;
};
```

Notes:
- `getBase()`/`getHover()`/`getSelect()` keep their exact names and signatures — **every existing
  call site outside `ConfigFactory.cpp` needs zero changes** (confirmed: ~90 call sites across
  `Button*Component`, `MenuItemComponent`, `MenuDropdownComponent`, `PanelComponent`, etc., all
  keep compiling and behaving identically). Only construction (`ConfigFactory.cpp`) changes.
- When a real new state is needed later (e.g. a keyboard-selection system gets built), the change
  is additive: one new `State` enum value + one new one-line getter calling `resolve(...)`. No
  existing role's constructor call needs to change unless it wants to opt into the new state.
- `std::map` chosen over `std::unordered_map` for consistency with every other map in this codebase
  (`ConfigFactory`'s own maps) and because the key set is tiny (2 today, unlikely to ever exceed
  ~15 per the grilling session) — no need for hashing.

### 1.2 — Migrate `ConfigFactory.cpp`'s constructor

Add `using enum StateColorConfig::State;` near the top of `ConfigFactory::ConfigFactory()`,
alongside the existing `using namespace ConfigKeys;`, so entries can write bare `Hover`/`Select`.

**Single-state entries** (49 of the 61 — every one currently written as
`StateColorConfig(colour, std::nullopt, std::nullopt)`): drop the two `std::nullopt` args entirely.

```cpp
// Before
stateColorConfigs.emplace(ControlBoxSliderHorizontal_Background,
    StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));

// After
stateColorConfigs.emplace(ControlBoxSliderHorizontal_Background,
    StateColorConfig(ColorManager::Background_2));
```

This mechanical drop applies to all single-state entries: every `ControlBoxSliderHorizontal_*`,
`HarmonicBorderPanel_*`, `HarmonicBoxSliderVertical_*`, `HarmonicContentPanel_*`, `MainPanel_*`,
`ModulationHeader_*`, `ModulationPanel_*`, `OscillatorHeader_*`, `OscillatorPanel_*`,
`PresetBrowserMenuDropdown_*`, `TabPanel_*`, `TuningComponent_Outline`, `TuningTextLabelDraggable_*`,
`TuningTextLabelStatic_Text`.

**3-state entries** (the other 12 — `HeaderButton_Background/Outline/Text`,
`PresetBrowserButtonIcon_Background/Outline/Icon`, `PresetBrowserMenu_Background/Outline/Text`,
`TabButton_Background/Outline/Text`): wrap hover/select into the new map literal.

```cpp
// Before
stateColorConfigs.emplace(HeaderButton_Background,
    StateColorConfig(ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1));

// After
stateColorConfigs.emplace(HeaderButton_Background,
    StateColorConfig(ColorManager::Text_header, { {Hover, ColorManager::Foreground_2}, {Select, ColorManager::Color_1} }));
```

Apply the same shape to the other 11 three-state entries, using each one's existing
`(base, hover, select)` triple as the three values slotted into `(base, { {Hover, hover}, {Select, select} })`.

### 1.3 — Testing

Per the grilling session: this is small enough to convert in one pass and test as a whole,
no per-component incremental verification needed. Build, launch the standalone
(`python scripts/launch_standalone_debug.py`), and visually compare every panel/button/menu against
its pre-refactor appearance — should be pixel-identical, since Phase 1 changes no actual color
values, only how they're stored and constructed.

---

## Phase 2 — tooling & documentation (after Phase 1 is implemented and tested)

### 2.1 — `scripts/new_file.py`

The color-role interview's Part A step 5 currently asks a binary "Single (base only) / 3-state
(base/hover/select)" menu per role. Replace with a **multi-select** prompt listing every
`StateColorConfig::State` enum value (currently just `Hover`, `Select` — parse the enum the same
way `all_color_manager_types()` parses `ColorManager::Type` today) plus an implicit "base only, no
extra states" option when nothing is selected. The generated `ConfigFactory.cpp` emplace line
(Part C3.2 in the scaffolding plan) changes from always passing 3 positional args to building the
same `(base, { {State, colour}, ... } )` shape this plan introduces — only include entries for
states the role actually selected, mirroring 1.2 above.

### 2.2 — `docs/conventions.md`

- Rule 6 ("A `ConfigKeys::StateColorType` key names one color role... It resolves to a single
  `StateColorConfig` (base/hover/select) for exactly one visual role") needs its parenthetical
  updated to describe the open-ended state set instead of the fixed triple.
- Add a short note distinguishing `ConfigKeys::StateColorType` (picks *which role's* `StateColorConfig`
  to use — unchanged by this refactor) from the new `StateColorConfig::State` (picks *which
  interaction moment* within that one role's config — what this refactor introduces). Both have
  "state" in the name but name different axes; worth a one-line disambiguation in the glossary too
  (`docs/glossary.md`).

### 2.3 — `docs_old/plans/2026-07-04_new-file-config-scaffolding.md`

This plan has since been archived to `docs_old/` (superseded — see `CLAUDE.md`'s note on
`docs_old/` before opening it). If its "StateColorConfig shape itself may get a small revisit"
Known Issue bullet is still worth tracking once archived, mark it resolved pointing at this plan;
otherwise this step can be skipped as moot.

---

## Phase 3 — Graphics human-documentation grill: flagged fixes (independent of Phases 1–2)

Two more concrete, ready-to-implement items surfaced while writing the
`docs/human documentation/src/Graphics/` design-reasoning docs (grilled 2026-07-04, same day as
this plan but a separate session). Both have a decision already made in the human documentation
itself — this phase just spells out the mechanical steps. Unlike Phases 1–2, these don't touch
`StateColorConfig`'s shape and can be implemented in any order relative to it. Every other item
flagged during that documentation session needs a design decision first, or is explicitly deferred
on purpose — those are recorded in `docs/overviews/2026-07-04_future-architecture-snapshot.md`
instead of here.

### 3.1 — Remove `PresetBrowserComponent`'s unused `registry` field

**Source**: `docs/human documentation/src/Graphics/Units/_module.md`, Open questions.

`PresetBrowserComponent` takes `ParameterRegistry* registry = nullptr`, stores it, and never reads
it. Investigating why turned up that it was speculative groundwork for a future randomization
system that hasn't been designed yet — now captured as its own "Randomization (OPEN)" subsection in
`docs/plugin-vision.md` §7. The decision made during grilling: delete the unused field/parameter
now, re-add it once randomization is actually designed (same posture the project already takes
elsewhere — e.g. `resizable` flags that exist before their consuming logic does — but here the
groundwork has no consuming logic anywhere yet and no near-term design, so it's not worth keeping).

**`PresetBrowserComponent.h`** — remove the `#include "Core/Parameters/ParameterRegistry.h"`, the
`registry` constructor parameter, and the `registry` field:

```cpp
// Before
PresetBrowserComponent(ConfigKeys::PresetType type, ParameterRegistry* registry = nullptr);
...
private:
    const PresetBrowserConfig& config;
    ParameterRegistry* registry;   // may be null (see ctor) — unused beyond this pass, groundwork
                                    // for the future preset system.

// After
explicit PresetBrowserComponent(ConfigKeys::PresetType type);
...
private:
    const PresetBrowserConfig& config;
```

Also drop the header comment above the ctor declaration ("`registry` is optional: a header-hosted
`PresetBrowserComponent`...") — it only exists to explain the now-removed parameter.

**`PresetBrowserComponent.cpp`**:

```cpp
// Before
PresetBrowserComponent::PresetBrowserComponent(ConfigKeys::PresetType type, ParameterRegistry* registry)
    : config(ConfigFactory::getInstance().getPresetBrowserConfig(type)), registry(registry)

// After
PresetBrowserComponent::PresetBrowserComponent(ConfigKeys::PresetType type)
    : config(ConfigFactory::getInstance().getPresetBrowserConfig(type))
```

**Call sites**: grep every `PresetBrowserComponent(` construction (expected in
`HeaderComponent.cpp` and wherever a `TuningComponent`-style owner builds one directly) and drop
the trailing `nullptr`/registry argument. None of today's call sites pass a real registry pointer
(confirmed during grilling — the field was never actually consumed), so this is a pure signature
simplification, not a behavior change.

**Doc update**: once implemented, update `docs/human documentation/src/Graphics/Units/_module.md`'s
Open questions entry and `docs/human documentation/src/Graphics/Units/PresetBrowserComponent.md`'s
Reference section to drop the now-removed parameter (per `CLAUDE.md`'s documentation-maintenance
rule).

### 3.2 — Fix the hover/select color-caching gap on four widgets

**Source**: `docs/human documentation/src/Graphics/Components/_module.md`, Open questions
(the "Hover-stateful widgets cache resolved colors on mouse events, not in `paint()`" entry), plus
the per-file Open questions entries on `ButtonTextComponent.md`, `ButtonIconComponent.md`, and
`MenuDropdownComponent.md` that each point back to it.

**Affected files**: `ButtonTextComponent`, `ButtonIconComponent`, `MenuDropdownComponent`,
`MenuItemComponent` (all four `.h`/`.cpp` pairs).

**Problem**: all four widgets follow the identical shape today: `mouseEnter`/`mouseExit`/
`mouseDown`/`mouseUp` each re-resolve `StateColorConfig` → `ColorManager::Type` → `juce::Colour` for
every color role (background/outline/text-or-icon) and cache the result in `current*` member
fields. `paint()` only ever reads those cached members — it never resolves anything itself. So if a
color value changes via a future `config.Xxx = ...` + `repaint()` command (Plugin-vision §9/§10)
while the mouse isn't actively hovering/pressing the widget, `repaint()` redraws with the stale
cached color until the next mouse event. Confirmed during grilling: not a performance concern
(these are low-frequency mouse events, a live map lookup per event is negligible) — the actual gap
is that `paint()` never performs the lookup at all.

`TextLabelStaticComponent` (written later, once the config system had matured) doesn't have this
gap: it re-resolves its `StateColorConfig` fresh inside `paint()` every call, simply because it has
no hover/select state to cache. This fix brings the four older, hover-stateful widgets up to that
same standard, rather than inventing a new pattern.

**Fix shape**: replace the cached `current*` members with a `pressed`/`hovering` pair of flags plus
a private color-resolving helper called from `paint()` itself. Same mechanical shape in all four
files — illustrated on `ButtonTextComponent`; `ButtonIconComponent` has `Background`/`Outline`/
`Icon` roles instead of `Background`/`Outline`/`Text`; `MenuDropdownComponent` and
`MenuItemComponent` keep `Background`/`Outline`/`Text`.

**`ButtonTextComponent.h`** — replace the three `current*` members and `hovering` with:

```cpp
private:
    const ButtonTextConfig& config;
    std::string label;

    bool hovering = false;
    bool pressed = false;

    enum class State { Base, Hover, Select };
    [[nodiscard]] State currentState() const { return pressed ? State::Select : (hovering ? State::Hover : State::Base); }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;
```

**`ButtonTextComponent.cpp`** — add the helper:

```cpp
juce::Colour ButtonTextComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    const auto& stateColors = ConfigFactory::getInstance().getStateColorConfig(key);
    switch (currentState())
    {
        case State::Select: return ColorManager::getInstance().get(stateColors.getSelect());
        case State::Hover:  return ColorManager::getInstance().get(stateColors.getHover());
        default:            return ColorManager::getInstance().get(stateColors.getBase());
    }
}
```

Collapse the constructor's pre-resolution block down to just the cursor/click-interception setup
(no more `currentBackground`/`currentOutline`/`currentText` initialization needed):

```cpp
ButtonTextComponent::ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)
    : config(ConfigFactory::getInstance().getButtonTextConfig(key)), label(label)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
}
```

Collapse every mouse handler down to just flag-setting + `repaint()`:

```cpp
void ButtonTextComponent::mouseDown(const juce::MouseEvent&) { pressed = true; repaint(); }

void ButtonTextComponent::mouseUp(const juce::MouseEvent&)
{
    pressed = false;
    if (onClick) onClick();
    repaint();
}

void ButtonTextComponent::mouseEnter(const juce::MouseEvent&) { hovering = true; repaint(); }
void ButtonTextComponent::mouseExit(const juce::MouseEvent&)  { hovering = false; repaint(); }
```

And `paint()` calls the helper instead of reading cached members:

```cpp
void ButtonTextComponent::paint(juce::Graphics& g)
{
    g.fillAll(resolveColor(config.getBackgroundKey()));

    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    g.setColour(resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText(label, getLocalBounds(), juce::Justification::centred, true);
}
```

This both fixes the live-repaint gap (color is now always resolved fresh at paint time, from
whatever `pressed`/`hovering` currently is) and deletes a large amount of duplicated
three-role-times-four-handler code per file.

**Apply the same shape to the other three files**:

- **`ButtonIconComponent`**: same as above, with `resolveColor(config.getIconKey())` replacing the
  text role in `paint()`.
- **`MenuItemComponent`**: identical to `ButtonTextComponent` (same three roles, same shape).
- **`MenuDropdownComponent`**: same mouse-handler collapse, but keep `mouseUp`'s existing
  `toggle()` call (open/close the list) alongside the flag reset — that behavior is unrelated to
  color resolution and doesn't change. Its `paint()` keeps its existing
  `.withTrimmedLeft(config.getTextOffset())` text layout, just swapping the color source to
  `resolveColor(...)`. Note `MenuDropdownComponent::ListHolder::paint()` (the open dropdown list's
  background/outline) is a separate, non-hover-stateful code path — it already resolves colors
  fresh via `ConfigFactory`/`.getBase()` every call, so it has no gap and needs no change.

**Testing**: build and launch the standalone. Visually compare every button/menu-item/
menu-dropdown against its pre-change appearance in each interaction state (idle, hovered, pressed)
— should be pixel-identical, since this changes only *when* colors are resolved, not what they
resolve to.

**Doc update**: once implemented, update the "Hover-stateful widgets cache resolved colors..."
entry in `docs/human documentation/src/Graphics/Components/_module.md` (mark resolved, or remove —
the gap it describes no longer exists) and the per-file Open questions entries on
`ButtonTextComponent.md`, `ButtonIconComponent.md`, and `MenuDropdownComponent.md` that reference
it.

### 3.3 — Add `PresetBrowserConfig`'s missing `resizable` field

**Source**: surfaced while distributing the Fourth Research Pass appendix (grilling session, 2026-07-04)
across `docs/plugin-vision.md`, `docs/overviews/2026-07-04_future-architecture-snapshot.md`, and this
plan — the one point in that pass that touches already-shipped code rather than a not-yet-built widget.

Confirmed directly: `PresetBrowserConfig` (`src/Graphics/Configs/Units/PresetBrowserConfig.h`) has no
`resizable` field/`isResizable()` getter at all — `conventions.md`'s "`resizes` flag" rule says every
config carries this (with `StateColorConfig` the one documented exception), and `TuningConfig`
(`src/Graphics/Configs/Units/TuningConfig.h`, the project's only other `Units/` config) already has it,
confirming this is an isolated omission on `PresetBrowserConfig` specifically, not a systemic gap
affecting every `Units/` config.

**`PresetBrowserConfig.h`** — add the field, mirroring `TuningConfig`'s exact shape (trailing
`bool resizes` ctor param, `resizable` field, `isResizable()` getter):

```cpp
// Before
PresetBrowserConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                     int width, int verticalOffset)
    : buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
      width(width), verticalOffset(verticalOffset)
{
}
...
private:
    ConfigKeys::ButtonIconType   buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    int width;
    int verticalOffset;

// After
PresetBrowserConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                     int width, int verticalOffset, bool resizes)
    : buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
      width(width), verticalOffset(verticalOffset), resizable(resizes)
{
}
...
[[nodiscard]] bool isResizable() const { return resizable; }
...
private:
    ConfigKeys::ButtonIconType   buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    int width;
    int verticalOffset;
    bool resizable;
```

Add the `@param resizes` line to both the class-level and constructor-level Doxygen blocks, matching
`TuningConfig`'s wording ("Whether the unit rescales with its parent (true) or keeps a fixed shape
(false).").

**Call sites**: confirmed exactly two `PresetBrowserConfig(...)` constructions, both in
`ConfigFactory.cpp` (lines 264 and 267) — add a trailing `bool` argument to each. No other
construction sites exist (`PresetBrowserComponent.cpp`/`HeaderComponent.cpp` only ever call
`getPresetBrowserConfig(key)`, never construct one directly).

**Testing**: build only — this is a pure data-shape addition with no behavior change yet (nothing
reads `isResizable()` anywhere, same as every other config's `resizable` flag today). Confirm the
build succeeds with both call sites updated.

---

## Known issues

- **Revisit Phase 3.2 against `StateColorConfig`'s own fallback handling.** `StateColorConfig`
  already guarantees every getter (`getBase()`, `getHover()`, `getSelect()`) always returns a real,
  usable `ColorManager::Type` — a role that never defines `Hover`/`Select` silently resolves to
  `base` *inside* `StateColorConfig` itself (see its `resolve()`), so no caller anywhere needs its
  own fallback/presence-checking logic on top of these getters. Phase 3.2's `resolveColor()` helper
  (added to `ButtonTextComponent`/`ButtonIconComponent`/`MenuItemComponent`/`MenuDropdownComponent`)
  should be re-read with this guarantee explicitly in mind — its `switch (currentState())` is
  selecting *which* getter to call (state selection), not re-implementing any fallback (that's
  already handled below it), but this distinction wasn't spelled out anywhere when Phase 3.2 was
  written, so it's worth a deliberate second look rather than assuming the two concerns were kept
  cleanly separate. `StateColorConfig.h`'s class doc has been clarified with this explicit
  "every getter always returns a color" guarantee (see the class-level Doxygen comment) so this is
  no longer implicit.
  - **Related idea, worth evaluating alongside the above**: `resolveColor()` is byte-for-byte
    identical across all four widgets (same body: resolve `StateColorConfig` from a key via
    `ConfigFactory`, `switch` on the component's own interaction state, wrap the result through
    `ColorManager::getInstance().get(...)`) — the only thing that varies per component is where
    `currentState()` gets its `pressed`/`hovering` flags from, which `resolveColor()` doesn't
    actually touch. This raises the question of whether the whole helper (or the
    `StateColorConfig → ColorManager::Type → juce::Colour` half of it) belongs on `StateColorConfig`
    itself instead of duplicated per component — **conditional on confirming this shape is genuinely
    going to recur widely** (more hover-stateful widgets built the same way) rather than being
    coincidental duplication across just these four. If confirmed, a plausible shape is a
    `StateColorConfig::getColor(std::optional<State> state) const -> juce::Colour` (or similar)
    that folds in the `ColorManager` lookup, leaving each component to supply only its own
    active-state mapping. Needs a real architectural look before deciding — not a mechanical
    extraction, since `StateColorConfig` doesn't currently depend on any per-component interaction
    concept, only on `ColorManager`.

- ~~**Visual regression noticed during Phase 1.3 verification: all static text fields & text buttons
  showed the same font instead of their configured font.**~~ **Resolved 2026-07-04 — a pre-existing
  `ConfigFactory.cpp` data mistake, unrelated to this plan's refactor.** Traced directly: `TabButton`
  (`buttonTextConfigs`), `PresetBrowserMenuItem` (`menuItemConfigs`), and `PresetBrowserMenuDropdown`
  (`menuDropdownConfigs`) were all wrongly configured with `FontManager::Small` instead of
  `FontManager::Main` — confirmed via `git log -p` that these values predate this session entirely
  (none of Phases 1–3's commits touched any `FontManager::` assignment), so this was carried-forward
  bad data, not something Phase 3.2's `paint()`/`resolveColor()` changes introduced. Fixed by
  correcting all three to `FontManager::Main`. `CloseButton`/`MinimizeButton` (both `FontManager::Small`)
  and `TuningTextLabelStatic` (`FontManager::Small`) were left unchanged — not reported as wrong, and
  distinct from the three corrected here.
