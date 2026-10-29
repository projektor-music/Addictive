# PluginProcessor

## Related docs
- The entry point that constructs it: [`docs/human-documentation/src/PluginEntry.md`](docs/human-documentation/src/PluginEntry.md). Its UI counterpart: [`docs/human-documentation/src/PluginEditor.md`](docs/human-documentation/src/PluginEditor.md).
- What it owns: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md), [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- How it persists state: [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md).
- The second registry it owns, holding what the host cannot automate: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §3 "Signal Chain", §7 "Voice Model", §12 "Serialization".
- Architecture context: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md) — the 2025 modular-design decision this class is the centre of.

## Role
The plugin itself: owns the parameter registry, the domain-state registry and the audio engine, and is the host's single point of contact for audio, MIDI and state.

## Design reasoning

**`domainState` is declared above `overtoneEngine`, and that stopped being arbitrary on 2026-08-27.** It sat last among the members, with a comment saying its position carried no meaning, for as long as nothing held a reference to it at construction. The engine now resolves two domain-state handles in its own constructor, so the registry has to be fully built before the engine is — and nothing but declaration order enforces that. It is the same rule `TempoSource` sits above `registry` for, and the comment now says so rather than saying the opposite.


**It is a conductor, not a worker — and that was a deliberate 2025 decision, not a JUCE default.** The old
repository's design notes worked the architecture out explicitly: `PluginProcessor` delegates to *engines*
rather than doing DSP itself, and the **Editor talks only to the APVTS, never to engines**. Both halves are
visible here — `processBlock()` clears unused channels and then hands everything to
[`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md), and the only thing the editor is given
access to is `getParameterRegistry()`. The class stays small by design; if it grows, something has been put
in the wrong place.

**It owns four members, and the ownership order matters twice over — for three of them.** `registry` is declared before
`overtoneEngine` and constructed first, because the engine's constructor resolves and caches its parameter
pointers from the registry — a reversed declaration order would read from an unconstructed object. Since
2026-08-24 `tempoSource` sits above both for the same kind of reason: the registry hands a reference to it
to every envelope-time parameter, so it has to outlive the registry. This is the kind of coupling that
member-declaration order silently enforces and nothing else checks — no compiler error, no test failure,
just a dangling reference the day someone tidies the member list. `domainState`, added 2026-08-26, is the
exception that proves the rule: it holds no reference to anything and nothing holds one to it at
construction, so its position in the list carries no meaning at all. It is last only because it was
added last, and that is stated at the declaration so nobody reads significance into it.

**`processBlock()` is the only place the playhead may legally be read**, so it is where the tempo is
cached. JUCE's own `AudioPlayHead::getPosition()` documentation is categorical that calling it elsewhere
is undefined behaviour, and note-value input is parsed on the message thread — so the value has to be
published across the boundary rather than fetched where it is wanted. See [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md).

**`prepareToPlay` is where DSP state is sized, not the constructor.** Sample rate and voice count are only
known once the host says so, and `prepareToPlay` may be called repeatedly with different values. This is the
JUCE contract, and the 2025 notes called it out specifically.

**`processBlock` does the minimum a host-facing method must.** `ScopedNoDenormals`, clearing output channels
that have no corresponding input, then delegation. No allocation, no locks, no UI calls — the audio-thread
discipline the same 2025 notes set out.

**State persistence is delegated whole.** `getStateInformation`/`setStateInformation` forward to
[`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md)'s packed-binary path. The host's
session save/reload and the plugin's own preset format are therefore *the same code path* by construction,
rather than two implementations that could drift.

**They stopped being one line each on 2026-08-26**, when the saved state stopped being exactly one APVTS's.
Both functions now join two sources into one tree, and each gained a rule worth knowing:

- **Save copies the tree before augmenting it.** A host may call `getStateInformation` from a thread that is
  neither the audio nor the message thread — which is exactly why `copyState()` exists — so attaching the
  domain-state node by mutating `apvts.state` in place would be a data race against whatever the message
  thread is doing to the same tree. Copy first, augment the copy, pack the copy.
- **Load restores domain state before parameters, and abandons a corrupt tree before touching either.**
  `replaceState()` sends parameter changes onward immediately, so doing it first would leave anything
  listening seeing the new parameters against the old domain state for the length of that call. The parse
  step returns an invalid tree rather than throwing, which is what makes "abandon before touching either"
  expressible at all.

**Bus layout accepts mono or stereo output.** Since the engine generates a mono signal written to every
channel, stereo is currently two identical channels — which matches
[`docs/plugin-vision.md`](docs/plugin-vision.md) §5's standing lean that oscillators stay mono until the
mixer output stage.

**Program support is stubbed deliberately.** `getNumPrograms()` returns 1 and the rest are empty: this
plugin's preset system is its own ([`docs/plugin-vision.md`](docs/plugin-vision.md) §11), not the host's
program list. The stubs exist because `juce::AudioProcessor` requires them.

**`resetToDefaultState()` is the init preset, and it lives here because this is the only class that knows the plugin has two halves (2026-09-03).** Both registries already restore their own declared defaults; what neither can know is that a reset means *both*, nor which order they go back in. It is domain state first, parameters second — the same order `setStateInformation()` uses and for the same reason, since a parameter write is sent onward immediately and anything listening would otherwise see new parameters against old domain state.

**It changes nothing about persistence, and that is the point.** The developer's finding read as a persistence complaint: *"whatever you are using to maintain state is too agressive, even after restarting my PC it reopens the same state as the plugin last closed with."* Nothing in this project's code does that. `getStateInformation`/`setStateInformation` do only what a host asks, which is why the DAW behaviour was already correct; the standalone restore is **JUCE's own `StandalonePluginHolder`**, which writes the plugin's state into an `ApplicationProperties` settings file and reloads it on launch — a file on disk, which is why it survives a reboot.

**The developer chose to keep that restore, for its debugging value (answered fork, 2026-09-03).** So this is a *reset*, not a change to what is saved. **Do not "fix" the standalone auto-restore** on the strength of the `TODO.txt` finding: disabling it was the rejected option, not the deferred one.

**`resetToDefaultState()` is the init preset, and it lives here because this is the only class that knows the plugin has two halves (2026-09-03).** Both registries already restore their own declared defaults; what neither can know is that a reset means *both*, nor which order they go back in. It is domain state first, parameters second — the same order `setStateInformation()` uses and for the same reason, since a parameter write is sent onward immediately and anything listening would otherwise see new parameters against old domain state.

**It changes nothing about persistence, and that is the point.** The developer's finding read as a persistence complaint: *"whatever you are using to maintain state is too agressive, even after restarting my PC it reopens the same state as the plugin last closed with."* Nothing in this project's code does that. `getStateInformation`/`setStateInformation` do only what a host asks, which is why the DAW behaviour was already correct; the standalone restore is **JUCE's own `StandalonePluginHolder`**, which writes the plugin's state into an `ApplicationProperties` settings file and reloads it on launch — a file on disk, which is why it survives a reboot.

**The developer chose to keep that restore, for its debugging value (answered fork, 2026-09-03).** So this is a *reset*, not a change to what is saved. **Do not "fix" the standalone auto-restore** on the strength of the `TODO.txt` finding: disabling it was the rejected option, not the deferred one.

- **The processor owns the log:** `LogHistory` is the first member so it outlives everything that might log, and it holds the console's command history so both survive the editor being rebuilt (2026-09-30).
- **A non-finite block is silenced whole:** any NaN or Inf in the output clears the block so none reaches the host, and a run of such blocks logs one Error (2026-09-30).

## History & evolution

**It has existed since the project began**, and its shape is largely the JUCE plugin template's — which is
why its header still carries the generic *"This file contains the basic framework code for a JUCE plugin
processor"* comment rather than a description of this plugin.

**The 2025 modular-design work is the reason the class stayed thin.** Working through the conductor/engine
split before much code existed is what kept DSP out of this file — [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) was created as a separate
class from the start (its own `.h`/`.cpp` pair, stamped 2025-11-01 and committed empty at `0b13e01` the
next day), rather than being extracted later from a processor that had grown too big. *(This file itself
carries no `Created:` stamp — it is the untouched JUCE template header, and predates `OvertoneEngine` by
a week.)* See [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).

**"Conductor" is a borrowed word, and it has a date — 2025-12-10.** Recovered from the ChatGPT export
2026-07-25: the term comes from the assistant's reply in the "Modular audio engine design" thread
(*"Think of the PluginProcessor as the 'conductor'"*), the same conversation the old vault's
`ChatGPT Summary on modular PluginProcessor design.md` is a paste of. Worth knowing because the metaphor
is load-bearing in these docs and reads like settled project vocabulary; it is an adopted framing, not one
the developer coined. **What he did coin is the decision itself** — he had already split
`OvertoneEngine` out on 2025-11-01, more than a month *before* that conversation, and went into it asking
whether the split was a good idea rather than what the architecture should be. The interface the thread
proposed was then largely rejected in practice (see
[`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md) for the
six-function comparison); the *principle* is what survived.

**`getStateInformation`/`setStateInformation` were empty stubs until 2026-07-05.** The plugin genuinely did
not persist anything before [`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md) was built
(`b547ea6`) — closing them was that commit's stated purpose.

**`maxNotes` arrived with the voice-pool fix** (`e2cb1cb`, 2026-07-13). Before it, the engine grew its voice
vector unboundedly via `push_back` and reallocated on the audio thread; bounding the pool required the
processor to state a ceiling, so the constant landed here.

### 2026-09-11 — A reset can be narrowed to one component

`resetToDefaultState()` returns the whole plugin, which is what the bar at the top of the window
offers. `resetScopeToDefaultState(scope)` is its narrowed form, reached from the Init entry on a
component's own header, and it makes the same two calls in the same order — domain state first,
parameters second — because what only this class knows is that the plugin has two halves and which
order they go back in.

Which parameters are a component's is answered by the registries themselves; why that question is
answerable at all is in [`docs/human-documentation/src/Core/Parameters/ParameterScope.md`](docs/human-documentation/src/Core/Parameters/ParameterScope.md).

## Open questions / friction with Plugin-vision

- **`maxNotes` was two conformance gaps against a locked chapter; one is closed.** ~~It is in the wrong
  file~~ — **resolved 2026-07-26**: it is now `Constants::maxVoices`, renamed to match
  [`docs/plugin-vision.md`](docs/plugin-vision.md)'s own "voices" vocabulary, and this class no longer
  holds a field for it. **Still open:** §7 (LOCKED) requires voice count to be **user-selectable 1–32
  with a default of 8**, and today `maxVoices` remains both the ceiling and the fixed pool size with no
  user setting. Note the field's own comment had asserted the opposite of the locked decision — that the
  value was hardcoded here deliberately "rather than being a shared constant or a user setting" — which is
  why the move required rewriting the reasoning, not relocating a number.
- **One generator, hardcoded.** The processor owns a single `OvertoneEngine` member. §3's eight-lane model
  with swappable oscillator types has no representation — adding a second generator means changing this
  class's structure, and the flat parameter IDs would collide (see
  [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)).
- **No envelope, so `getTailLengthSeconds()` is honest but temporary.** Once the planned AHDSR exists, a
  release tail must be reported here or hosts will cut the plugin off early.
- **`releaseResources()` is empty.** Harmless while the engine allocates only in `prepareToPlay`, but it is
  the hook a future oversampler or FFT buffer would need.
- **No parameter-layout version.** §11/§12 require presets to be version-stamped and newer ones refused;
  nothing here records or checks a version, so a preset from a different parameter set loads silently.

## Reference

Every member of `AddictiveAudioProcessor`, one line each, grouped by role.

**Lifecycle and audio**
- `AddictiveAudioProcessor()` — constructs the bus layout, then `tempoSource`, `registry` and `overtoneEngine` in that
  order. There is no user-declared destructor: the implicit one destroys those members in reverse, which
  is all the removed empty destructor ever did (2026-08-08).
- `void prepareToPlay(double sampleRate, int samplesPerBlock) override` — forwards to
  `overtoneEngine.prepareToPlay(sampleRate, samplesPerBlock, Constants::maxVoices)`.
- `void releaseResources() override` — empty.
- `bool isBusesLayoutSupported(const BusesLayout&) const override` — accepts mono or stereo main output
  (guarded by `JucePlugin_PreferredChannelConfigurations`).
- `void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override` — `ScopedNoDenormals`, caches the
  host tempo via `tempoSource.setFromPlayHead(getPlayHead())`, clears output channels beyond the input count,
  then delegates to the engine.

**Editor and parameters**
- `juce::AudioProcessorEditor* createEditor() override` / `bool hasEditor() const override` — constructs
  `AddictiveAudioProcessorEditor`; always has one.
- `ParameterRegistry& getParameterRegistry()` — the editor's only route to parameters.

**State persistence**
- `void resetToDefaultState()` — the init preset: every domain-state entry and every parameter back to its declared default, domain state first. Message thread only. Not a JUCE override and not part of any host protocol; nothing about session persistence changes.
- `void resetToDefaultState()` — the init preset: every domain-state entry and every parameter back to its declared default, domain state first. Message thread only. Not a JUCE override and not part of any host protocol; nothing about session persistence changes.
- `void getStateInformation(juce::MemoryBlock&) override` — copies the APVTS state, has `domainState`
  write its node into the copy, and packs the result. The copy is what keeps it safe on a non-message thread.
- `void setStateInformation(const void*, int) override` — parses the tree, returns immediately if it is
  invalid, then restores domain state and replaces the parameter state, in that order.

**Host metadata and stubs**
- `const juce::String getName() const override`, `acceptsMidi()`, `producesMidi()`, `isMidiEffect()`,
  `getTailLengthSeconds()` — host metadata.
- `getNumPrograms()`, `getCurrentProgram()`, `setCurrentProgram(int)`, `getProgramName(int)`,
  `changeProgramName(int, const juce::String&)` — the host program interface, **stubbed** at one program
  with empty implementations; presets go through this project's own system instead.

**Private fields**
- `TempoSource tempoSource` — declared **above the registry**, whose envelope-time parameters hold a reference to it. Written once per `processBlock()` from `getPlayHead()`; read from the message thread.
- `ParameterRegistry registry` — declared **before** the engine, which depends on it, and **after** the tempo source, which it depends on. Constructed with a `const TempoSource&`.
- `OvertoneEngine overtoneEngine`
- `DomainStateRegistry domainState` — declaration order carries no meaning here, unlike the three above. Vended by `getDomainStateRegistry()`; written and read by the two state functions.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

- `resetScopeToDefaultState(scope)` — restores one component's parameters and domain-state entries,
  in the same order `resetToDefaultState()` uses.

## Source files

**Documents this file:**
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/Core/Serialization/PresetSerializer.cpp`](src/Core/Serialization/PresetSerializer.cpp)

**Modulation follows the patch (2026-10-29).** Removing an effect instance removes every assignment and card on its targets, and disconnecting a cable removes those on its four targets, because the developer ruled that a modulation must not outlive what it drives.
