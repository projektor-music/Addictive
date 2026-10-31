# ParameterScope

## Related docs
- [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md)
- [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)
- [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md)
- [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md)
- [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md)
- [`docs/conventions.md`](docs/conventions.md)
- [`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)

## Role
One enum naming which part of the plugin a parameter or a domain-state entry belongs to, so that
"reset this component" is a question either tier can answer.

## Design reasoning

**The scope is declared at the parameter, not in a list somewhere else.** The alternative — a table of
IDs per component, kept beside the reset — loses silently: adding a parameter and forgetting to list
it makes that component's Init button quietly stop resetting it, with nothing to report and nothing
to see. Stating the scope where the parameter is declared turns that omission into a compile error.

**It is the first member of `EntryDeclaration` for that reason and no other.** Aggregate
initialisation permits trailing members to be omitted, so a `scope` added at the end of that struct
would silently default on any declaration that forgot it — enforcing nothing. First, the omission
makes the initialiser's first element a `juce::String` where a `ParameterScope` is expected, which
fails at the declaration's own line. The APVTS tier has no aggregate to put it in, so it gets the
same guarantee from a `push()` helper that takes the scope as an argument, one call outward from the
`makeParameter()` helper that exists for the same shape of reason.

**Prefix-matching on IDs was refused.** Scoping by ID prefix is the obvious cheap answer and it does
not survive contact with the ID space, which is three conventions deep — `octave`, `osc_scale_key`,
`osc1_chain_order`. Making it work needs a rename pass first, and APVTS IDs are the persistence key
for presets and for a host's automation lanes, so renaming them is a now-or-never change that
invalidates every saved preset and every automation lane pointing at one. Hanging a scoping system on
that change was declined.

**`Global` is declared empty on purpose.** Master output, a global tuning reference and the
interface's own settings all land there as soon as they exist; an enumerator added later would mean
revisiting every declaration to decide whether it had moved. The exhaustiveness tests treat the
scopes as a partition of the whole plugin, so the empty one costs nothing to carry and the tests
cover it whether or not anything uses it.

**It is the same concept the local preset system will need.** Saving "the generator's preset" asks
exactly the question resetting it asks — which values are the generator's — so this is a foundation
rather than a fix for one dead menu entry.

**Its own header rather than a member of either config file.** Both tiers tag their declarations with
it and neither
[`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h) nor
[`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h) may include
the other, so a shared header is the only placement that leaves the include direction one-way.

**Nothing derives an index from the enumerator's value.** The reset walk compares for equality, so
the declaration order is free to change and adding the eight oscillator slots is adding enumerators
and nothing else.

## History & evolution

**2026-09-11 — created.** Until this point the only reset in the plugin was
`AddictiveAudioProcessor::resetToDefaultState()`, which returns everything, and nothing anywhere
expressed which parameters belonged to which component. That gap was visible as dead wiring:
[`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
optionally owns a
[`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h), both
the generator's header and the modulation dock's declare one, every such browser built an **Init
preset** entry, and `onInitPreset` was wired in exactly one place in the tree — the editor's own
browser. Every header-hosted entry was dead by construction, and wiring one was three lines. Deciding
what it should *do* was the work.

The requirement was settled by the developer on 2026-09-06 as D11 of the testing sweep
([`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)):
every parameter and every entry states its scope where it is declared, in a form that does not
compile without one, and both registries gain `resetScopeToDefault(scope)`. The split was unambiguous
on the day it was written and still is — everything belongs to the generator except the eight
`ampEnv*` parameters, which are the dock's global AHDSR.

The rejected alternatives are recorded under Design reasoning above rather than here, because neither
was ever implemented: prefix-matching was declined at the decision, and the per-component ID list was
declined at the same point.

## Open questions / friction with Plugin-vision
None. The vision's per-oscillator-slot future is what the enum is shaped for: eight more enumerators
and nothing else changes, since no index is derived from an enumerator's value.

## Reference

The file declares one enum and nothing else.

- `ParameterScope` — scoped enum, three enumerators.
  - `Global` — belongs to the plugin as a whole rather than to any one component. Currently holds
    nothing.
  - `Oscillator1` — the overtone generator: its pitch, its harmonics, its chain, its output. Every
    domain-state entry declared today, and every APVTS parameter but the amp envelope's eight.
  - `Modulation` — the modulation dock: today the global AHDSR's five stages and three tensions.

## Source files

**Documents this file:**
- [`src/Core/Parameters/ParameterScope.h`](src/Core/Parameters/ParameterScope.h)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/DomainStateRegistry.cpp`](src/Core/Parameters/DomainStateRegistry.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Tests/UnitTests/InitPresetTests.cpp`](src/Tests/UnitTests/InitPresetTests.cpp)

**2026-10-31:** Oscillator2 to Oscillator8 exist so each generator resets and saves on its own.
