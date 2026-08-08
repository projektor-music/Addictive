# ParameterRegistry

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The IDs, ranges, and defaults it registers: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §16 "Parameter Pre-allocation Strategy" — the future model this class is the current, partial implementation of.
- [`docs/glossary.md`](docs/glossary.md) — **automatable vs. modulatable-only** parameter tiers, **domain state**.
- Its two audio-side consumers: [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md), and on the UI side [`docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md).

## Role
Wraps the plugin's single `AudioProcessorValueTreeState`, owns the parameter layout, and is the one object both the editor and the engines go through to reach parameters.

## Design reasoning

**It is a wrapper with a stated architectural job, not a convenience.** The 2025 modular-design work (see [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md)) set the rule that the **Editor talks only to the APVTS, never to engines**. This class is that boundary made concrete: [`PluginProcessor`](docs/human-documentation/src/PluginProcessor.md) owns one registry, and everything else — editor components and [`OvertoneEngine`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md) alike — reaches parameters through it rather than through each other.

**Three access shapes, deliberately different in cost.** `getParameterValue()` does a string lookup and a load, which is fine for one-off reads such as note-on. `getRawParameterPointer()` hands back the underlying `std::atomic<float>*` so a caller can resolve the string **once** and then read it every sample without touching the map again — this is the "cache parameters, don't read the APVTS per sample" rule from the 2025 design, and it is what makes `SampleAccurate` pitch retuning affordable. `getAudioProcessorValueTreeState()` is the escape hatch for callers needing the full JUCE surface (listener registration, `getParameter()` for host gestures), used by [`HarmonicEditor`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md).

**The layout is built once, in the member-initializer list, and is therefore immutable.** `createParameterLayout()` runs before the APVTS is constructed, so the full parameter set must be known at construction. That is a deliberate constraint rather than an accident — the DAW's parameter list is fixed for the lifetime of the plugin instance, and [`docs/plugin-vision.md`](docs/plugin-vision.md) §16's pre-allocation strategy is built on exactly this.

**Everything is registered as a plain float in 0..1 except the tuning fields.** The 1024 harmonic parameters use a `NormalisableRange<float>` of `0.0f..1.0f` stepped at `0.0000001f` — the DSP convention for volume and the DAW-automation standard, per the 2025 four-layer value-domain contract. **Since 2026-07-26 that is two range objects, not one**, built from `ParameterConfigs`' separate `harmonicVolume*`/`harmonicPhase*` constants rather than from a single `range0to1` local declared here; both still carry identical numbers, and the split exists so a gain and a fraction of a cycle can diverge later without one being unpicked from the other. Both are still built once outside the harmonic loop, so this is 2 range objects rather than 1024. The five tuning parameters instead use `AudioParameterInt` for octave/semitone/cent/frequencyOffset and `AudioParameterFloat` for coarsePitch, because those are genuinely stepped musical quantities rather than normalized amounts.

**Two constructors: with and without an `UndoManager`.** The undo-capable one is **deliberate groundwork**, not an accident of API mirroring — [`docs/plugin-vision.md`](docs/plugin-vision.md)'s "global undo spans domain state" needs the APVTS to be participating in an undo transaction from the start, and retrofitting that later would mean changing every construction site.

## History & evolution

**It was born to solve a specific problem, not as generic infrastructure — and that is the key fact about it.** It first appears in the old repository at `a423a14` (2025-11-29), "Started slider slope implementation fix **by altering where conversions take place**, added registry wrapper for parameters." The registry and the slope-conversion-location fix arrive in the **same commit**. So the class exists *because* of the conversion-layering problem documented in the old vault's `Harmonic slider scaling issue.md` — the question of which layer holds which representation of a value — rather than because a wrapper seemed tidy. That origin is worth keeping: it explains why the class is a *boundary* rather than a *utility*.

**Moved to `Core/Parameters/` at the CMake migration** (`d01275f`, 2026-06-26). The migration also removed empty stub files left at `src/` root after the contents moved.

**The tuning parameters were registered later** (`00dbac6`, 2026-06-27): `AudioParameterInt` for octave/semitone/cent/frequencyOffset and `AudioParameterFloat` for coarsePitch, added together with [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) and the draggable-label interaction. So the harmonic parameters predate the tuning ones by a year.

**`getRawParameterPointer()` is the newest addition and has a measured motivation** (`ddd39da`, 2026-07-13). `OvertoneEngine` had been doing a **string-keyed lookup on every read** of the five tuning parameters; the pointer accessor let it resolve them once in its constructor and read through cached atomics afterwards. This is a direct, traceable application of the 2025 ChatGPT-doc rule about not reading the APVTS per sample — the first time that principle showed up as an actual optimization rather than as a design note.

**A detail whose lineage is suggestive but unconfirmed** (the value now lives in `ParameterConfigs.h` as `harmonicVolumeStep`/`harmonicPhaseStep`, but its origin is unchanged)**:** the harmonic range's step is `0.0000001f`, and the 2025 issue doc records the developer trying exactly `setRange(0.0, 1.0, 0.0000001f)` **on the sliders** as an attempted fix for the slope-snapping problem (which did not work, and was solved differently — see [`HarmonicEditor`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md)). The same magnitude now lives on the *parameter* instead. Whether that is the same value carried over or an independent choice is **not recorded** — noted as an observation, not a causal claim.

## Open questions / friction with Plugin-vision

- **The `UndoManager` constructor is never used.** `PluginProcessor` constructs the registry with the single-argument form, so the undo path is groundwork with no current caller. Harmless, but it means the undo behaviour has never been exercised.
- **1029 parameters are registered unconditionally** (512 volume + 512 phase + 5 tuning), for a single hardcoded oscillator. [`docs/plugin-vision.md`](docs/plugin-vision.md) §16's pre-allocation strategy and §17's per-target parameter budget both assume a **section-namespaced** ID scheme; today's IDs are flat (`harmonic_0_volume`, `octave`) with no section prefix. Adding a second generator lane would collide immediately, so the ID scheme has to change before the lane system arrives.
- **No parameter versioning.** §11/§12 require presets to carry a version stamp and newer-version presets to be refused. Nothing here records a layout version, so a preset saved against a different parameter set is indistinguishable from a current one.
- ~~**`~ParameterRegistry()` is an empty user-declared destructor**~~ **Resolved 2026-08-08 — removed, along with the other 16 on leaf classes.** The analysis below stands and is kept because it is the reasoning behind the removal, not a live question. It was redundant, since an implicit one does exactly the same. **Its original rationale was wrong and was corrected 2026-07-26:** it did *not* cost the implicit move operations. `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` already declares a deleted copy constructor (`juce_PlatformDefs.h:250`), and declaring a copy constructor is itself what suppresses the implicit move constructor and move assignment — so the moves were gone before the destructor was written, and removing it recovered nothing. It was noise, not a cost.
  - **It was not one instance but 22**, across nearly every class in `src/`.
  - **They were not blanket-deleted.** For a polymorphic base, an out-of-line destructor definition deliberately anchors the vtable to one translation unit instead of emitting it in every one — so the bases were a separate judgement from the leaf classes, and the developer's ruling was to **leave every base alone and remove only the leaves**. Five bases kept theirs (the four `Base*Component`s plus `PanelComponent`); 17 leaves lost theirs. See [`docs/conventions.md`](docs/conventions.md) → "Empty destructors".

## Reference

- `ParameterRegistry(juce::AudioProcessor&)` — constructs the APVTS with no undo manager.
- `ParameterRegistry(juce::AudioProcessor&, juce::UndoManager*)` — same, with undo participation; **currently unused**.
- `float getParameterValue(const juce::String&) const` — string lookup plus atomic load; for one-off reads.
- `std::atomic<float>* getRawParameterPointer(const juce::String&) const` — the underlying atomic, so callers can resolve once and read per-sample.
- `juce::AudioProcessorValueTreeState& getAudioProcessorValueTreeState()` — full APVTS access, for listener registration and host gestures.
- `juce::AudioProcessorValueTreeState apvts` *(private)* — the single owned state tree, id `ParameterConfigs::parameterTreeID` (`"PARAMETERS"`; was a literal in both constructors until 2026-07-26).
- `juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()` *(private)* — registers, in this order: for each of `Constants::harmonicAmount` harmonics a volume then a phase `AudioParameterFloat` over their respective 0..1 ranges; then octave, semitone, cent (`AudioParameterInt`), coarsePitch (`AudioParameterFloat`, built from an explicit `NormalisableRange` so its `0.01` step is authored rather than inherited from the 3-argument constructor), frequencyOffset (`AudioParameterInt`). The in-code comment notes that parameter ordering reflects function-call ordering.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)

**Related — source for files this doc refers to:**
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.h`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.h)
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.h`](src/Generators/OvertoneGenerator/OvertoneEngine.h)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.cpp`](src/Generators/OvertoneGenerator/OvertoneEngine.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
