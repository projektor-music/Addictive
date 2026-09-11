# Sweep plan 8 — Parameter scopes, a working Init preset, and Reset interface size

> ✅ **ACTIVE.** Plan **8 of a sequenced set of nine** cut from the 2026-09-06 testing sweep;
> plans 1–7 are finished. Plan 9 is
> [`2026-09-07_sweep-9-testing-dialback.md`](docs/plans/2026-09-07_sweep-9-testing-dialback.md).

Settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D11). Do not re-open them.

---

## Status

**Last completed:** Chapter 7 — the set is closed. **The plan is finished**, except the two
by-hand checks in Chapter 6, which are still owed.
**Next:** nothing in this plan.
**Drift/blockers:** none. Re-validated on 2026-09-11; the main browser's `onInitPreset` is now
`PluginEditor.cpp` L79, not L68. The existing `Init preset` label became `Init Preset` under the
label convention plan 7 settled, since chapter 5 rewrites that node list anyway.

---

## Why the dead menu entry is the small half

`HeaderComponent` optionally owns a `PresetBrowserComponent`, and both the generator's header and the
dock's header declare one. Every such browser builds an **"Init preset"** entry. `onInitPreset` is
wired in exactly one place in the whole tree — `PluginEditor.cpp` L68, for the main header's browser
— and `HeaderComponent` neither exposes nor forwards the callback. So every header-hosted browser's
entry is dead **by construction**.

Wiring it is three lines. Deciding what it should *do* is the plan.
`AddictiveAudioProcessor::resetToDefaultState()` resets the whole plugin, and nothing in the
parameter tier expresses which parameters belong to which component.

**Why not prefix-matching.** The ID space is three conventions deep — `octave`, `osc_scale_key`,
`osc1_chain_order` — so scoping by prefix needs a rename pass first, and APVTS IDs are the
persistence key for presets and host automation lanes. That is a now-or-never change, and hanging a
scoping system on it was declined.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Core/Parameters/ParameterScope.h` | **New** — the enum both tiers share |
| `src/Core/Parameters/DomainStateConfigs.h` | `EntryDeclaration` gains `scope` as its **first** member; all 13 + 5 declarations updated |
| `src/Core/Parameters/DomainStateRegistry.h` / `.cpp` | `resetScopeToDefault()` |
| `src/Core/Parameters/ParameterRegistry.h` / `.cpp` | Scope table; `resetScopeToDefault()`; a `push()` helper at 21 call sites |
| `src/PluginProcessor.h` / `.cpp` | `resetScopeToDefaultState()` |
| `src/Graphics/Components/General/HeaderComponent.h` / `.cpp` | Forwards its browser's `onInitPreset` |
| `src/Graphics/Components/General/PanelComponent.h` / `.cpp` | Forwards its header's `onInitPreset` |
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | Menu rebuilt on open; `onResetInterfaceSize` |
| `src/PluginEditor.cpp` | Wires three init callbacks and the size reset |
| `src/Tests/UnitTests/InitPresetTests.cpp` | Scope partition and per-scope reset |
| `src/Tests/UnitTests/PresetBrowserMenuTests.cpp` | **New** — the menu’s entry set |
| `src/Tests/UnitTests/ParameterRegistryTests.cpp`, `DomainStateRegistryTests.cpp` | Scope lookups |
| `docs/structure.md` | One new file |
| `docs/human-documentation/src/Core/Parameters/ParameterScope.md` | **New** |

---

## Chapter 1 — `ParameterScope`

One enum, shared by both tiers, in its own header so neither `ParameterConfigs.h` nor
`DomainStateConfigs.h` has to include the other.

```cpp
//==============================================================================
/**
    Which part of the plugin a parameter or a domain-state entry belongs to.

    Exists so that "reset this component" is answerable at all. Before 2026-09-06 the only reset was
    the whole plugin, and the Init preset entry on the generator's and the modulation dock's own
    headers did nothing -- there was no way to say which parameters were theirs.

    **Declared at the parameter, not in a list somewhere else.** A separate list of IDs per component
    was the alternative and it loses silently: adding a parameter and forgetting to list it makes the
    init button quietly stop resetting it, with nothing to report. Stating the scope where the
    parameter is declared makes omitting it a compile error instead.

    **The same concept the local preset system will need.** Saving "the generator's preset" is the
    same question as resetting it -- which values are the generator's -- so this is a foundation
    rather than a fix for one menu entry.

    Extends to the eight oscillator slots by adding enumerators. Nothing derives an index from the
    enum's value; the reset walk compares for equality, so the order is free to change.
*/
enum class ParameterScope
{
    /**
        Belongs to the plugin as a whole rather than to any one component.

        Currently EMPTY, and deliberately declared anyway: master output, global tuning reference and
        the interface's own settings all land here as soon as they exist, and an enumerator added
        later would need every declaration revisited to decide whether it moved. The exhaustiveness
        test in InitPresetTests covers it whether or not anything uses it.
    */
    Global,

    /** The overtone generator: its pitch, its harmonics, its chain, its output. */
    Oscillator1,

    /** The modulation dock: today the global AHDSR's eight parameters. */
    Modulation
};
```

- [x] Create `src/Core/Parameters/ParameterScope.h` via
      `python scripts/new_file.py --name ParameterScope --type header --dest src/Core/Parameters`.
- [x] Update `docs/structure.md`.
- [x] Commit.

---

## Chapter 2 — The domain-state tier

`EntryDeclaration` is aggregate-initialised at 13 sites in `createEntryDeclarations()`, plus five
more in the per-block curve loop.

**`scope` goes FIRST, and that placement is the enforcement.** Aggregate initialisation lets trailing
members be omitted, so a `scope` added at the end would silently default and nothing would catch a
missed declaration. As the first member, omitting it makes the initialiser's first element a
`juce::String` where a `ParameterScope` is expected — a compile error, at the exact line.

```cpp
struct EntryDeclaration
{
    /**
        Which component this entry belongs to. FIRST on purpose.

        Aggregate initialisation allows trailing members to be omitted, so a scope at the end of this
        struct would silently default on any declaration that forgot it -- and a forgotten scope is
        invisible: the entry simply stops being reset by its own component's Init. First, omitting it
        is a type error at the declaration's own line.
    */
    ParameterScope scope;

    juce::String id;
    Kind kind = Kind::Float;
    int elementCount = 1;
    int stride = 1;
    float rangeMin = 0.0f;
    float rangeMax = 1.0f;
    DefaultGenerator defaultGenerator;
    int defaultActiveCount = -1;
};
```

Every existing declaration gains a leading scope. All of them are `Oscillator1` — the domain-state
tier holds the harmonic arrays, the scale entries, the chain topology and the curves, and every one
of those is the generator's.

`DomainStateRegistry` gains:

```cpp
/**
    Restores every entry in `scope` to its declared defaults, leaving every other entry untouched.

    The per-component counterpart of resetAllToDefault(), and it restores exactly what that would --
    values AND active counts -- for the entries it covers. That second half is not a detail: an
    entry's default active count is separate from its values (the remap curve declares 16 elements
    and 2 live points), and a reset that restored only the values would leave a curve with sixteen
    live points where a fresh one has two.

    Message thread only, like every other write here.

    @param scope which component's entries to restore.
*/
void resetScopeToDefault(ParameterScope scope);
```

- [x] **Test first**, in `src/Tests/UnitTests/DomainStateRegistryTests.cpp`:
    - [x] `resetting a scope leaves other scopes untouched` — write a non-default value into an entry
          in each scope, reset one, and assert only that one moved. Neuter with a value that
          **differs from the default** — the 2026-09-05 lesson is that a "nothing wrote here" check
          comparing values cannot see a write of the value already present.
    - [x] `resetting a scope restores active counts` — set the remap curve to 16 live points, reset,
          and assert 2. This is the case the 2026-09-06 `defaultActiveCount` fix exists for and it
          must survive being narrowed to a scope.
    - [x] `resetting every scope in turn equals resetAllToDefault` — the exhaustiveness check. It
          proves the partition is complete without naming a single entry, so it keeps working as
          entries are added.
- [x] Watch them fail.
- [x] Add `scope` to `EntryDeclaration`, update all 18 declaration sites, implement
      `resetScopeToDefault()`.
- [x] Run `python scripts/run_unit_tests.py --filter "DomainStateRegistry"`.
- [x] Commit.

---

## Chapter 3 — The APVTS tier

A scope cannot live on a `juce::RangedAudioParameter`, so `ParameterRegistry` keeps its own table,
populated as the layout is built.

`createParameterLayout()` already routes every parameter through a `makeParameter<>()` helper whose
stated reason is *"so the publish cannot be forgotten"* — the same shape of problem, one step
earlier. A second helper wraps the `push_back`:

```cpp
// Every parameter goes through this rather than parameters.push_back() directly, so a scope cannot
// be forgotten -- the same reason makeParameter() exists one call inward. The id is read back off
// the constructed parameter rather than passed again, so the table cannot name a different parameter
// than the one it scopes.
const auto push = [&parameters, &scopes](const ParameterScope scope,
                                          std::unique_ptr<juce::RangedAudioParameter> parameter)
{
    scopes.emplace_back(parameter->paramID, scope);
    parameters.push_back(std::move(parameter));
};

push(ParameterScope::Oscillator1,
     makeParameter<juce::AudioParameterInt>(octaveSelfRef, juce::ParameterID(octaveName), "Octave", ...));
```

All 21 call sites change mechanically. The assignment:

| Parameters | Scope |
|---|---|
| `octave`, `semitone`, `cent`, `coarsePitch`, `frequencyOffset` | `Oscillator1` |
| `oscVolume` | `Oscillator1` |
| `osc1_basics_phase`, `_randomize`, `_count` | `Oscillator1` |
| the 5 blocks × (3 depths + 5 params) | `Oscillator1` |
| `ampEnv*` (5 stages + 3 tensions) | `Modulation` |

`ParameterRegistry`'s interface:

```cpp
/**
    Restores every parameter in `scope` to its default, leaving every other parameter untouched.

    Uses setValueNotifyingHost(), exactly as resetAllToDefault() does, so a host's automation lanes
    and any attached UI learn about the change through the normal path.

    @param scope which component's parameters to restore.
*/
void resetScopeToDefault(ParameterScope scope);

/**
    Which component `parameterName` belongs to, or std::nullopt for an unknown ID.

    Exposed for the exhaustiveness test rather than for production use: nothing in the plugin needs
    to ask a parameter what it belongs to, but a test asserting that EVERY declared parameter has a
    scope needs a way to ask.
*/
[[nodiscard]] std::optional<ParameterScope> getScope(const juce::String& parameterName) const;

private:
/**
    Every parameter's scope, in declaration order.

    A vector of pairs rather than a map: there are 21 entries, it is walked whole on a reset and
    looked up once per test, and juce::String has no std::hash specialisation -- so a map would cost
    a custom hasher to buy nothing at this size.

    Declared BEFORE apvts so it is populated by createParameterLayout() during the member-init list,
    the same ordering constraint tempoSource already has.
*/
std::vector<std::pair<juce::String, ParameterScope>> parameterScopes;
```

- [x] **Test first**, in `src/Tests/UnitTests/ParameterRegistryTests.cpp`:
    - [x] `every registered parameter has a scope` — walk the processor's parameters and assert
          `getScope()` returns a value for each. This is what catches a `push_back` that bypassed the
          helper.
    - [x] `resetting a scope leaves other scopes untouched` — again neutered with a value that
          differs from the default.
    - [x] `resetting every scope in turn equals resetAllToDefault`.
    - [x] `the amp envelope is Modulation and everything else is Oscillator1` — the split stated as
          literals, so a later re-assignment is a deliberate edit rather than a silent drift.
- [x] Watch them fail.
- [x] Add `ParameterScope.h` includes, the table, the `push` helper, the 21 call-site changes, and
      the two new methods.
- [x] Run `python scripts/run_unit_tests.py --filter "ParameterRegistry"`.
- [x] Commit.

---

## Chapter 4 — The processor's scoped reset

```cpp
/**
    Restores one component's parameters and domain-state entries to their defaults.

    Same ordering as resetToDefaultState() and setStateInformation(), and for the same reason:
    domain state first, parameters second. What only this class knows is that the plugin has two
    halves and which order they go back in.

    @param scope which component to reset.
*/
void resetScopeToDefaultState(ParameterScope scope);
```

- [x] **Test first**, in `src/Tests/UnitTests/InitPresetTests.cpp`:
    - [x] `resetting the generator leaves the envelope alone` — move an `ampEnv` parameter and a
          generator parameter, reset `Oscillator1`, assert only the generator's moved.
    - [x] `resetting the modulation dock leaves the generator alone` — the mirror.
    - [x] `resetting both scopes equals resetting the plugin` — across both tiers at once. The
          strongest of the exhaustiveness checks, because it spans the split this class owns.
    - [x] `a scoped reset survives a render` — reset while a note is sounding and render a block, to
          confirm the engine picks the new values up through its ordinary dirty check rather than
          needing a special path.
- [x] Watch them fail.
- [x] Implement and run.
- [x] Commit.

---

## Chapter 5 — Reaching the dead menu entries

The callback has to travel browser → header → panel → editor. Two forwards, each following the shape
already used for `onClose` and `onMinimize`: the owner wires unconditionally, and a callback for an
absent child simply never fires.

```cpp
// HeaderComponent
/**
    Fired when this header's preset browser selects Init preset.

    Never fired if the config declares no preset browser -- the header only wires what it built, the
    same way onClose and onMinimize are wired unconditionally and simply never fire without their
    buttons.
*/
std::function<void()> onInitPreset;
```

```cpp
// PanelComponent
/**
    Fired when this panel's header's preset browser selects Init preset.

    Forwarded rather than exposed through getHeader(), which is protected: a panel's owner has no
    access to its header and should not need one to wire a callback its own menu raises.
*/
std::function<void()> onInitPreset;
```

`PresetBrowserComponent` builds its menu **when it opens** rather than once in its constructor, so
the entries can follow what the owner has wired:

```cpp
/**
    Fired when Reset interface size is selected.

    The entry appears only when this is wired, which is what keeps it off the generator's and the
    modulation dock's own menus -- an interface-wide action does not belong on a component-scoped
    one. That is why the node list is rebuilt on open rather than built once in the constructor.
*/
std::function<void()> onResetInterfaceSize;
```

`PluginEditor` wires three things:

```cpp
presetBrowser->onInitPreset = [this]() { audioProcessor.resetToDefaultState(); };

// The interface's own size, so it belongs to the interface's own menu and to no component's.
presetBrowser->onResetInterfaceSize = [this]()
{
    // setSize() rather than setBounds(): the host owns where the editor sits, and only its size is
    // ours. A programmatic setSize() bypasses the resize constrainer, which is exactly why the
    // default is clamped on restore in the constructor -- these two literals are inside the limits
    // by construction, being the limits' own midpoint.
    setSize(Constants::width, Constants::height);
};

testGenerator->onInitPreset = [this]()
{
    audioProcessor.resetScopeToDefaultState(ParameterScope::Oscillator1);
};

modulatorPanel->onInitPreset = [this]()
{
    audioProcessor.resetScopeToDefaultState(ParameterScope::Modulation);
};
```

- [x] **Test first**:
    - [x] In `src/Tests/UnitTests/PanelComponentTests.cpp`: `a panel forwards its header's init
          callback` — build a panel whose config declares a preset browser, raise the entry, and
          assert the panel's `onInitPreset` fired. **Drive the selection**, do not call the callback
          directly; the 2026-09-03 lesson is that selecting a leaf crashed the plugin while no test
          ever drove a leaf selection at all.
    - [x] `a panel with no header does not crash` — `onInitPreset` simply never fires.
    - [x] In a browser suite — written as `src/Tests/UnitTests/PresetBrowserMenuTests.cpp`:
          `the interface-size entry appears only when wired` — with and without
          `onResetInterfaceSize` set, assert the node count.
    - [x] `the menu is rebuilt on each open` — wire the callback after the first open and confirm the
          entry appears on the second. This is the behaviour the lazy build exists for.
- [x] Watch them fail.
- [x] Implement the two forwards, the lazy menu build and the `onResetInterfaceSize` entry.
- [x] Wire all four callbacks in `PluginEditor`.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 6 — Manual verification, baselines and documentation

Two things here cannot be tested headlessly and must be checked by hand. Say so rather than skipping
them.

- [ ] **By hand:** open the plugin, move controls in both the generator and the dock, and use each
      of the three Init entries in turn. Confirm each resets its own half and nothing else.
- [ ] **By hand:** resize the window, then use Reset interface size, and confirm it returns to
      1300 × 700 and that the new size is saved to `settings.json` (the editor saves on every
      `resized()`).
- [x] Run `python scripts/run_screenshot_tests.py --details`. Every entry passed and nothing needed
      approving: no baseline renders the menu open, since `showFor()` refuses an unparented anchor.
- [x] Write `docs/human-documentation/src/Core/Parameters/ParameterScope.md`: why scoping is declared
      at the parameter rather than in a per-component list, why `scope` is the first member of
      `EntryDeclaration`, and why prefix-matching on IDs was refused.
- [x] Update the mirrored docs for `PresetBrowserComponent`, `HeaderComponent` and `PanelComponent`,
      plus the three the scope reached: `ParameterRegistry`, `DomainStateRegistry`, `PluginProcessor`.
- [x] Add a `docs/lessons.md` entry: a required field in an aggregate-initialised struct must be
      **first**, because aggregate initialisation permits trailing members to be omitted — a
      "required" field at the end defaults silently and enforces nothing.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both 0.
- [x] Commit.

---

## Chapter 7 — Close the set

- [x] Run all four wrappers clean: `run_unit_tests.py`, `run_screenshot_tests.py`,
      `run_null_tests.py` (both fixture files), `run_pluginval.py`.
- [x] Run `git status` and confirm nothing is left uncommitted.
- [x] Sweep the seven earlier plans' **Known issues** sections into one list and report it. Those are
      the first input to whatever comes next, and they are spread across eight files by then.

### Wrapper results, 2026-09-11

| Wrapper | Result |
|---|---|
| `run_unit_tests.py` | All tests passed. |
| `run_screenshot_tests.py` | All entries passed; nothing needed approving. Run once, in Chapter 6. |
| `run_null_tests.py tests/audio/overtone_tests.json` | All seven cases passed, RMS diff 0.000000. |
| `run_null_tests.py tests/audio/overtone_aliasing_tests.json` | Its one case fails, as its own name says it must — `ParameterConfigs::frequencyOffsetAliasingEnabled` is `false` in the shipped build. |
| `run_pluginval.py` | All checks passed at strictness 5. |

### The seven plans' Known issues, swept

**Still open.**

1. The generator gives up 95 px on its right at every width (`generatorOffsetX` 5,
   `generatorWidthReduction` 100) — the horizontal twin of the band plan 5 removed, left for an
   interface pass.
2. At the minimum window **width** an insert slot is about 46 px, which cannot hold three 28 px
   toggles and two 18 px buttons — a horizontal counterpart to plan 5's `generatorMinHeight` is what
   it needs.
3. `PanelComponent::OscillatorPanel` differs from its baseline by 0.07 % — deterministic, 84 pixels
   in a text band, on a rendering path plan 1 never touched, so pre-existing drift against a stale
   baseline rather than anything the sweep did.
4. `tests/audio/overtone_aliasing_tests.json` cannot pass unattended until
   `frequencyOffsetAliasingEnabled` moves into the configurable-constants system (infrastructure P4).
5. `EffectsStripConfig::pathCornerRadius` now draws nothing, the up-turn having been its only corner,
   and is an authored number with no effect until a branching slot wants it.
6. The generator must be roughly **280 px** tall before an exit arrow is drawn at all, so it is
   absent at the reference window size and not only at the minimum.

**Closed by the work that found them.** Every other entry across the seven plans records a
correction already made in the same commit: a plan step whose two chapters could not be separated
(plans 1 and 2, three times), a "Files to be touched" table missing `ConfigFactoryTests` or
`InsertSlotTests` (four times), a plan claim about existing code that was wrong and was fixed in
place (the tuning panel's outline, `getContentTop()`, `layoutSlots()`, the arrow's floor), a test
that asserted the implementation's own expression and reported nothing, and two null-test presets
that did not pin every value their claim depended on.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments**, three surfaces.
- **A required field goes where omitting it fails to compile** — first in an aggregate, or behind a
  helper that takes it as an argument.
- **Neuter with a value that differs from the default** (2026-09-05 lesson) — a "nothing wrote here"
  check comparing values cannot see a write of the value already present.
- **Drive the gesture** (2026-09-03 lesson) — menu selections are exercised, not simulated by calling
  the handler.
- **Exhaustiveness by construction**: assert that the union of the scopes equals the whole, so the
  check keeps working as parameters are added rather than naming today's members.
- **A new file means `docs/structure.md` and a mirrored doc, in the same session.**

---

## Known issues

*(Append anything found while implementing.)*
