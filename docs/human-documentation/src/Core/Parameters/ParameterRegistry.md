# ParameterRegistry

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The IDs, ranges, and defaults it registers: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §16 "Parameter Pre-allocation Strategy" — the future model this class is the current, partial implementation of.
- What each parameter's name, unit, formatting and parsing come from: [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md).
- The tempo it hands to the envelope times: [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md).
- [`docs/glossary.md`](docs/glossary.md) — **automatable vs. modulatable-only** parameter tiers, **domain state**.
- Its two audio-side consumers: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md), and on the UI side [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).

## Role
Wraps the plugin's single `AudioProcessorValueTreeState`, owns the parameter layout, and is the one object both the editor and the engines go through to reach parameters.

## Design reasoning

**It is a wrapper with a stated architectural job, not a convenience.** The 2025 modular-design work (see [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md)) set the rule that the **Editor talks only to the APVTS, never to engines**. This class is that boundary made concrete: [`PluginProcessor`](docs/human-documentation/src/PluginProcessor.md) owns one registry, and everything else — editor components and [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) alike — reaches parameters through it rather than through each other.

**Three access shapes, deliberately different in cost.** `getParameterValue()` does a string lookup and a load, which is fine for one-off reads such as note-on. `getRawParameterPointer()` hands back the underlying `std::atomic<float>*` so a caller can resolve the string **once** and then read it every sample without touching the map again — this is the "cache parameters, don't read the APVTS per sample" rule from the 2025 design, and it is what makes `SampleAccurate` pitch retuning affordable. `getAudioProcessorValueTreeState()` is the escape hatch for callers needing the full JUCE surface (listener registration, `getParameter()` for host gestures), used by [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).

**The layout is built once, in the member-initializer list, and is therefore immutable.** `createParameterLayout()` runs before the APVTS is constructed, so the full parameter set must be known at construction. **That is also why the tempo arrives as an argument rather than being read off a member:** the layout is built before any other member exists, so a `TempoSource` member here could not be reached from it. That is a deliberate constraint rather than an accident — the DAW's parameter list is fixed for the lifetime of the plugin instance, and [`docs/plugin-vision.md`](docs/plugin-vision.md) §16's pre-allocation strategy is built on exactly this.

**The harmonic parameters are plain floats in 0..1; the tuning and envelope groups are not.** The 1024 harmonic parameters use a `NormalisableRange<float>` of `0.0f..1.0f` stepped at `0.0000001f` — the DSP convention for volume and the DAW-automation standard, per the 2025 four-layer value-domain contract. **Since 2026-07-26 that is two range objects, not one**, built from `ParameterConfigs`' separate `harmonicVolume*`/`harmonicPhase*` constants rather than from a single `range0to1` local declared here; both still carry identical numbers, and the split exists so a gain and a fraction of a cycle can diverge later without one being unpicked from the other. Both are still built once outside the harmonic loop, so this is 2 range objects rather than 1024. The five tuning parameters instead use `AudioParameterInt` for octave/semitone/cent/frequencyOffset and `AudioParameterFloat` for coarsePitch, because those are genuinely stepped musical quantities rather than normalized amounts.

**One range factory, and it lives here rather than in `ParameterConfigs`.** The four anchor-envelope times (added 2026-08-23) differ only in their minimum, so `makeEnvelopeTimeRange(minMs)` — a file-local helper in the `.cpp` — builds each one against the shared maximum, interval and skew centre. Four hand-built ranges was the rejected alternative: it is the shape that lets attack and release quietly drift apart. It sits here and not in [`ParameterConfigs`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) because that file's stated position is that it vends *numbers*, not `NormalisableRange` objects — building one from those numbers is this class's job, exactly as it already was for the two harmonic ranges. Sustain and the three tensions do not go through the factory: sustain is a level in decibels on a linear scale, and the tensions share one unitless `0..1` range built once, for the same "same quantity, different consumer" reason the harmonic ranges are built once outside their loop.

**`oscVolume` is built exactly like sustain, and that is the point** (added 2026-08-27). Same range, same skew anchor, same `decibels` factory — because it is the same quantity measured the same way, and two level controls behaving differently under one unit would be a defect rather than a distinction. It reads its numbers from its own constant set rather than sharing sustain's, so one can later move without dragging the other; the duplication is the same deliberate kind as the two harmonic ranges above.

**The envelope group is appended after the tuning group, and position is display order rather than identity.** The in-code comment that parameter ordering reflects function-call ordering still holds: pitch resolves what frequency a note plays at, then amplitude shapes what comes out of it. Worth stating explicitly because the obvious worry — that inserting parameters repoints a DAW's saved automation — **does not apply to this plugin**: JUCE's VST3 wrapper derives each parameter's host-side `Vst::ParamID` by hashing its string ID (`generateVSTParamIDForParam()`), not from its index, unless `JUCE_FORCE_LEGACY_PARAM_IDS` is set, which it is not. So order is free to change; string IDs are not.

**It owns every parameter's display name and unit assignment, because it is the only place that knows every parameter.** Names were settled here rather than at call sites for that reason, and because 1024 harmonic names have to be generated somewhere regardless. Two choices in them are deliberate and look like mistakes: harmonic names **count partials from one where the IDs count from zero** (`harmonic_6_volume` is `Harmonic 7 Volume`), because a user counting partials starts at the fundamental as number 1 and the string is only ever read by a person; and the three tensions are named **Curve**, because tension is what the code calls the number while curve is what a user watches it do to a stage's shape. A display name is what a DAW stores in its automation UI, so these are worth getting right once — and they are safe to change later only in the sense that presets are not affected, since APVTS persists by **ID**.

**Printed decimals are derived from each parameter's step, not restated.** `decimalsForStep()` is what turns [`docs/conventions.md`](docs/conventions.md)'s "a parameter's step matches the decimal places its field prints" from a relationship two files happened to honour into one number with one home. **It uses a logarithm rather than multiplying by ten until the step reaches 1**, and that is not a style preference: `0.01f` is stored a hair *below* a hundredth, so the counting form takes three multiplications to get there and reports three places where it means two — while `0.001f` is stored a hair *above* a thousandth and reports three correctly, making the bug invisible on half the inputs. It shipped into a first draft and was caught only by `ParameterRegistryTests` asserting exact printed text.

**The harmonics are the one stated exception to that derivation, and the developer chose it.** Their `0.0000001f` step derives to seven places. `conventions.md` already named that value as the *deliberately kept rejected alternative* to the step-matches-decimals rule, so there was nothing meaningful to derive from; harmonic volume and phase state 3 places outright. Rejected: capping the derivation at 3 (a second authored number dressed up as a rule) and changing the step to `0.001f` (which changes what the engine reads and moves every null-test baseline).

**`makeParameter()` exists so a publish step cannot be forgotten.** Every construction goes through it, and it fills that parameter's [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md) `SelfRef` cell the instant the object exists. An empty cell is a parser with no current value to fall back to, and nothing — not the compiler, not a test of the parameter itself — would catch one.

**Two constructors: with and without an `UndoManager`.** The undo-capable one is **deliberate groundwork**, not an accident of API mirroring — [`docs/plugin-vision.md`](docs/plugin-vision.md)'s "global undo spans domain state" needs the APVTS to be participating in an undo transaction from the start, and retrofitting that later would mean changing every construction site.

**`resetAllToDefault()` walks the processor's own parameter list, not a list of IDs (2026-09-03).** The alternative was naming every `ParameterConfigs` ID and resetting each, which reads more explicitly and is wrong for one reason that outweighs that: a parameter added later would silently not be reset, and an init preset that misses one parameter is exactly the kind of bug nothing surfaces — the UI reads default, one control does not, and no test that was not extended alongside the new parameter would notice. Walking `apvts.processor.getParameters()` includes whatever is registered, by construction.

It writes through `setValueNotifyingHost()` rather than into the tree, so a host sees the reset as ordinary automation writes and any attached UI updates through the path it already listens on. Its counterpart is [`DomainStateRegistry::resetAllToDefault()`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), which already existed and is named the same deliberately — the two halves of a reset should not read as different operations. Only [`AddictiveAudioProcessor::resetToDefaultState()`](docs/human-documentation/src/PluginProcessor.md) calls both, since it is the only class that knows the plugin has two halves.

**`resetAllToDefault()` walks the processor's own parameter list, not a list of IDs (2026-09-03).** The alternative was naming every `ParameterConfigs` ID and resetting each, which reads more explicitly and is wrong for one reason that outweighs that: a parameter added later would silently not be reset, and an init preset that misses one parameter is exactly the kind of bug nothing surfaces — the UI reads default, one control does not, and no test that was not extended alongside the new parameter would notice. Walking `apvts.processor.getParameters()` includes whatever is registered, by construction.

It writes through `setValueNotifyingHost()` rather than into the tree, so a host sees the reset as ordinary automation writes and any attached UI updates through the path it already listens on. Its counterpart is [`DomainStateRegistry::resetAllToDefault()`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), which already existed and is named the same deliberately — the two halves of a reset should not read as different operations. Only [`AddictiveAudioProcessor::resetToDefaultState()`](docs/human-documentation/src/PluginProcessor.md) calls both, since it is the only class that knows the plugin has two halves.

## History & evolution

**It was born to solve a specific problem, not as generic infrastructure — and that is the key fact about it.** It first appears in the old repository at `a423a14` (2025-11-29), "Started slider slope implementation fix **by altering where conversions take place**, added registry wrapper for parameters." The registry and the slope-conversion-location fix arrive in the **same commit**. So the class exists *because* of the conversion-layering problem documented in the old vault's `Harmonic slider scaling issue.md` — the question of which layer holds which representation of a value — rather than because a wrapper seemed tidy. That origin is worth keeping: it explains why the class is a *boundary* rather than a *utility*.

**Moved to `Core/Parameters/` at the CMake migration** (`d01275f`, 2026-06-26). The migration also removed empty stub files left at `src/` root after the contents moved.

**The tuning parameters were registered later** (`00dbac6`, 2026-06-27): `AudioParameterInt` for octave/semitone/cent/frequencyOffset and `AudioParameterFloat` for coarsePitch, added together with [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) and the draggable-label interaction. So the harmonic parameters predate the tuning ones by a year.

**`getRawParameterPointer()` is the newest addition and has a measured motivation** (`ddd39da`, 2026-07-13). `OvertoneEngine` had been doing a **string-keyed lookup on every read** of the five tuning parameters; the pointer accessor let it resolve them once in its constructor and read through cached atomics afterwards. This is a direct, traceable application of the 2025 ChatGPT-doc rule about not reading the APVTS per sample — the first time that principle showed up as an actual optimization rather than as a design note.

**Every parameter gained a display name, a unit and a parser on 2026-08-24**, and until then the ID was being passed as the display name — so a host's automation list read `harmonic_7_volume` and `ampEnvAttack`. The registry gained a `const TempoSource&` in the same change, forwarded to `createParameterLayout()`, because the four envelope times accept note-value input and need a BPM to resolve it. `AddictiveAudioProcessor` is the only construction site, so nothing else had to move; every other reference to the registry is a reference rather than a construction.

**A detail whose lineage is suggestive but unconfirmed** (the value now lives in `ParameterConfigs.h` as `harmonicVolumeStep`/`harmonicPhaseStep`, but its origin is unchanged)**:** the harmonic range's step is `0.0000001f`, and the 2025 issue doc records the developer trying exactly `setRange(0.0, 1.0, 0.0000001f)` **on the sliders** as an attempted fix for the slope-snapping problem (which did not work, and was solved differently — see [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md)). The same magnitude now lives on the *parameter* instead. Whether that is the same value carried over or an independent choice is **not recorded** — noted as an observation, not a causal claim.

### 2026-09-11 — Every parameter states which component it belongs to

A scope cannot live on a `juce::RangedAudioParameter`, so the registry keeps its own table alongside
the layout, filled by a `push()` helper every parameter now goes through — the same shape of
guarantee `makeParameter()` gives one call inward, and for the same reason: what is easy to forget has
to be impossible to forget. The table is declared **before** `apvts`, which is a correctness
requirement rather than tidiness, since `createParameterLayout()` fills it from `apvts`'s own
initialiser and members are constructed in declaration order.

Why a scope exists at all, and why it is not matched off ID prefixes, is in [`docs/human-documentation/src/Core/Parameters/ParameterScope.md`](docs/human-documentation/src/Core/Parameters/ParameterScope.md).

## Open questions / friction with Plugin-vision

- **The `UndoManager` constructor is never used.** `PluginProcessor` constructs the registry with the single-argument form, so the undo path is groundwork with no current caller. Harmless, but it means the undo behaviour has never been exercised.
- **14 parameters are registered unconditionally** (5 tuning + 8 anchor-envelope + 1 output level), for a single hardcoded oscillator. It was **1038** until 2026-08-28, when both harmonic arrays moved to domain state — 1,024 of them, which is to say 98.7% of everything this registry held. That collapse is the point of the move rather than a side effect; see [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md). **The ID-scheme problem below is now the whole of what is left of this concern**, and it is no longer urgent: [`docs/plugin-vision.md`](docs/plugin-vision.md) §16's pre-allocation strategy and §17's per-target budget both assume **section-namespaced** IDs, and today's are flat (`octave`, `oscVolume`) with no section prefix, so a second generator lane would still collide and the ID scheme has to change before the lane system arrives.
- **No parameter versioning.** §11/§12 require presets to carry a version stamp and newer-version presets to be refused. Nothing here records a layout version, so a preset saved against a different parameter set is indistinguishable from a current one.
- ~~**`~ParameterRegistry()` is an empty user-declared destructor**~~ **Resolved 2026-08-08 — removed, along with the other 16 on leaf classes.** The analysis below stands and is kept because it is the reasoning behind the removal, not a live question. It was redundant, since an implicit one does exactly the same. **Its original rationale was wrong and was corrected 2026-07-26:** it did *not* cost the implicit move operations. `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` already declares a deleted copy constructor (`juce_PlatformDefs.h:250`), and declaring a copy constructor is itself what suppresses the implicit move constructor and move assignment — so the moves were gone before the destructor was written, and removing it recovered nothing. It was noise, not a cost.
  - **It was not one instance but 22**, across nearly every class in `src/`.
  - **They were not blanket-deleted.** For a polymorphic base, an out-of-line destructor definition deliberately anchors the vtable to one translation unit instead of emitting it in every one — so the bases were a separate judgement from the leaf classes, and the developer's ruling was to **leave every base alone and remove only the leaves**. Five bases kept theirs (the four `Base*Component`s plus `PanelComponent`); 17 leaves lost theirs. See [`docs/conventions.md`](docs/conventions.md) → "Empty destructors".

## Reference

- `ParameterRegistry(juce::AudioProcessor&, const TempoSource&)` — constructs the APVTS with no undo manager. The tempo source must outlive the registry: every envelope-time parameter holds a reference to it.
- `ParameterRegistry(juce::AudioProcessor&, const TempoSource&, juce::UndoManager*)` — same, with undo participation; **currently unused**.
- `float getParameterValue(const juce::String&) const` — string lookup plus atomic load; for one-off reads.
- `std::atomic<float>* getRawParameterPointer(const juce::String&) const` — the underlying atomic, so callers can resolve once and read per-sample.
- `juce::AudioProcessorValueTreeState& getAudioProcessorValueTreeState()` — full APVTS access, for listener registration and host gestures.
- `const TempoSource& getTempoSource() const` — the tempo source the envelope times were built against, vended so a UI component resolving a typed note value can reach one without holding a route to the processor. Added 2026-08-25.
- `const TempoSource& tempoSource` *(private)* — declared **before** `apvts`, so it is bound first. `createParameterLayout()` is handed the tempo by argument rather than reading it off the object, since it runs from the member initializer list.
- `juce::AudioProcessorValueTreeState apvts` *(private)* — the single owned state tree, id `ParameterConfigs::parameterTreeID` (`"PARAMETERS"`; was a literal in both constructors until 2026-07-26).
- `juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout(const TempoSource&)` *(private)* — registers, in this order (a volume and a phase `AudioParameterFloat` per harmonic came first until 2026-08-28): octave, semitone, cent (`AudioParameterInt`), coarsePitch (`AudioParameterFloat`, built from an explicit `NormalisableRange` so its `0.01` step is authored rather than inherited from the 3-argument constructor), frequencyOffset (`AudioParameterInt`); then the eight anchor amplitude-envelope parameters (`AudioParameterFloat` throughout) — attack, hold, decay through `makeEnvelopeTimeRange()`, sustain over its own dB range, release through the factory again, then the three tensions over one shared 0..1 range; and finally `oscVolume`, the oscillator's output level, over its own skewed dB range. The in-code comment notes that parameter ordering reflects function-call ordering. Each one also receives its display name and an attribute set from [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md): the four times as `milliseconds` (the only factory taking the tempo), sustain and `oscVolume` as `decibels`, the three tensions as `normalised`, `coarsePitch` as `semitones`, and octave/semitone/cent/frequencyOffset as `integerUnit` in octaves/semitones/cents/hertz.
- `int decimalsForStep(float step)` *(file-local, anonymous namespace)* — `roundToInt(-log10(step))`, clamped to 0..7, with a non-positive step answering 0. Assumes a power-of-ten step, which every parameter here uses.
- `template <typename ParamType, typename... Args> std::unique_ptr<ParamType> makeParameter(const ParameterFormats::SelfRef&, Args&&...)` *(file-local, anonymous namespace)* — constructs a parameter and publishes its address into its own cell in one step. Every one of the 15 construction sites goes through it.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

- `resetScopeToDefault(scope)` — returns every parameter in one scope to its default, through
  `setValueNotifyingHost()` exactly as `resetAllToDefault()` does.
- `getScope(parameterName)` — which component a parameter belongs to, or `std::nullopt`. Exposed for
  the exhaustiveness test; nothing in the plugin asks a parameter what it belongs to.
- `parameterScopes` — private; every parameter's scope in registration order, as a vector of pairs.
  A map would cost a custom hasher (`juce::String` has no `std::hash`) to buy nothing at twenty-one
  entries walked whole.

## Source files

**Documents this file:**
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

## Time fields print adaptively (2026-10-04)

Glide and the four amp envelope times print through `ParameterFormats::adaptiveDecimals` but keep their 0.01 ms step, a stated exception to step-matches-decimals by the developer's call so the fields stay short.

**Insert depths in whole percent (2026-10-29).** The three insert depth parameters display with no decimals so "1000 %" fits the slot's narrower amount fields; their range and 0.1 step are unchanged.
