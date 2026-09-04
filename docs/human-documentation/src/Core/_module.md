# Core — module doc

## Related docs
- [`docs/conventions.md`](docs/conventions.md) → "General engineering conventions" → "Single owning collection per object type (the Manager/Factory pattern)" — the pattern three of this folder's four Managers instantiate.
- [`docs/conventions.md`](docs/conventions.md) → "A Manager owns, vends, and loads/saves its own file format" — the rule that came out of this folder's own split→consolidate reversal (see [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md)).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §12 "Serialization", §16 "Parameter Pre-allocation Strategy", §8 "Global Scale System" — the three future systems this folder's current residents are the first, partial implementations of.
- [`docs/glossary.md`](docs/glossary.md) — **Manager**, **Config**, **domain state** terms.
- Sibling module doc: [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) — the other half of the pre-Generator codebase, and the folder several of Core's residents were extracted *from*.
- Child module doc: [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).

## Role
`src/Core/` holds the plugin's **general systems** — the ones any plugin could plausibly need — that handle neither audio generation nor the interface.

## Design reasoning

**Core is defined by what it is *not*, plus one positive through-line.** Not audio (that is `src/Generate/`), not interface (that is `src/Graphics/`). What is left is general infrastructure — and the developer's own through-line for it is that **most of Core handles "paths to the outside"**: how the plugin deals with files, input streams, and DAW interactions. Named future residents make that concrete: **MIDI handling** (routing incoming MIDI where it is needed, and giving other parts a place to interact with MIDI), **MIDI CC**, **MPE**, and **keyboard input**.

**It is a bag of independent systems, not one architecture — and the word "plumbing" was explicitly rejected.** Plumbing reads as *one connected thing*, the way a building's plumbing is a single network. Core is not that. It is **many separated small systems**, each with **connections outward** into the rest of `src/`, but **few interactions with each other**. The practical consequence for anyone reading or changing this folder: **low intra-Core coupling is the expected state**, not an accident. Two files in different Core subsystems having nothing to do with each other is normal; a new dependency *between* Core subsystems is worth a second look.

**The folder structure is needs-driven and demonstrably still moving.** Its shape follows "what I have needed so far, as the design progressed" — the developer is explicit that "it did not start like this, and might not end like this either." The code agrees: `Core/Importers/` and `Core/Settings/` both existed and were later dissolved, and `Core/FileHandling/` was *added* at the 2026-07-12 manager merge. So the six subfolders here (`FileHandling/`, `Managers/`, `Parameters/`, `Serialization/`, `Timing/`, `Util/`) are a snapshot, not a taxonomy — `Timing/` is the newest, created 2026-08-24 for a single file, on the expectation that tempo-derived state will collect there rather than beside `Constants.h`.

**Everything here is provisional-pending-demo**, in the same sense as the rest of the codebase — see [`docs/plugin-vision.md`](docs/plugin-vision.md) §1's go-and-fix-later posture. One specific instance is called out in the per-file docs: the singleton choice for the Managers. (A second — whether [`Cordic`](docs/human-documentation/src/Core/Util/Cordic.md) survived at all — was settled by deleting it at `2276614`, 2026-08-08.)

## History & evolution

**`Core/` did not exist before this repository.** It was created at the Projucer→CMake migration (`d01275f`, 2026-06-26 — this repo's first commit). In the old repo there was no `Core/` at all: `ColourManager`/[`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)/`GraphicsImporter` lived in `Source/Graphics/`, [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) sat at `Source/` root, and `Cordic`/`ScopedTimer` were in `Source/Util/`. The migration regrouped these into `Core/Managers/`, `Core/Importers/`, `Core/Parameters/`, and `Core/Util/`. So **`Core/` is an organizational structure introduced *with* this repo** — a grouping applied to code that already existed, not a design that code was written into.

**Two of its files predate the repo but not the folder.** `ParameterConfigs.h` and `Constants.h` first enter git here, though their headers date them 2026-05-03 — gap-period files, created after the old repo's last commit and only tracked once the CMake repo began. See [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md) and [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).

**`ScopedTimer` was dropped in the move.** It had been added in the old repo in the *same commit* as the recurrence-relation generator (`d726e8c`, 2025-12-29), alongside inline high-resolution-tick instrumentation logging per-block render time — i.e. it existed **to measure that work**, against the CORDIC implementation it replaced. It did not survive to this repo. _(The developer's own read: retired for good. Whether timing instrumentation is wanted back is not a live question today.)_

### The 2025 modular-engine design — binding in principle, not in interface

**A documented 2025 design decision shaped this folder before it existed.** The old repo's Obsidian vault contains `ChatGPT Summary on modular PluginProcessor design.md`, which lays out the architecture:

- [`PluginProcessor`](docs/human-documentation/src/PluginProcessor.md) as a **"conductor"** delegating to engines.
- The Editor talking **only** to the APVTS, never to engines.
- **Caching parameters once per block, not per sample** — with an explicit cost concern about 512 parameters.
- No allocations, locks, or UI calls on the audio thread.
- `prepareToPlay`, not the constructor, for DSP state.
- Isolating CORDIC in its own file so "[`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) never cares *how* sine is computed."

Those are the stated origin of Core's shape: [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) as the APVTS wrapper both Editor and engines go through, [`Cordic`](docs/human-documentation/src/Core/Util/Cordic.md) as a standalone utility, and the per-block parameter caching that later became cached atomic pointers.

**That file is a transcript, not an authored specification.** It is a paste of one conversation ("Modular audio engine design", **2025-12-10**); the developer's closing message in the thread is *"Is there a way i can get all your responses and paste them into an obsidian note?"*. It reads like a spec, which is exactly why its status is worth stating.

**He was validating a decision he had already made.** His opening message states the modular split as settled — *"I have a class where I want to implement my audio related code… I want to use the OvertoneEngine files for handling its respective part of the audio engine"* — and only then asks *"Is it a good idea to make modular audio engines like this?"*. He also challenged the assistant's evidence directly, asking *"did you verify their use of this architecture prior to listing them?"* of its list of comparable synths. **So this is a source he reasoned against, not a spec he copied.**

**Measured against `OvertoneEngine.h` as it stands, two of six proposed functions survived by name, both with changed signatures:**

| Proposed 2025-12-10 | Today | Verdict |
|---|---|---|
| `prepareToPlay(sampleRate, blockSize)` | `prepareToPlay(sampleRate, samplesPerBlock, maxNotes)` | adopted, **extended** for polyphony |
| `reset()` | `clear()` | adopted, **renamed** |
| `processBlock(buffer, startSample, numSamples)` | `processBlock(buffer, midiMessages)` | **signature rejected** — the engine owns MIDI and voices |
| `updateParameters(const APVTS&)` | *absent* | **rejected** — `ParameterRegistry&` injected once, cached atomics instead |
| `setNoteFrequency(midiNote, freq)` | `noteOn()`/`noteOff()` + `ActiveNote` pool | **replaced** by his own voice model |
| `applySmoothing()` | *absent* | **never adopted** |

**The principles, by contrast, are all still visible in the code**: conductor/engine split, Editor→APVTS only, per-block (not per-sample) parameter caching, nothing allocated on the audio thread, CORDIC isolated behind its own file.

**One provenance note worth carrying:** the word **"conductor"** — load-bearing in [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md) — comes from the assistant's reply in this thread (*"Think of the PluginProcessor as the 'conductor'"*), not from the developer. It is a borrowed metaphor with a date.

_(Full triage: `docs/extra/2026-07-25_chatgpt-export-triage.md` — volatile scratch; this section is the durable record.)_

## Open questions / friction with Plugin-vision

- **The voicing system may belong here.** Today `OvertoneEngine` owns its own voice pool, allocation, and oldest-note stealing. The developer's own forward note: voice handling "might be one of the parts of the plugin that later needs to be part of the core files, **as a separated system**, rather than having each oscillator doing voice handling itself." That would fit Core's stated identity exactly — a general system any generator could use. Touches [`docs/plugin-vision.md`](docs/plugin-vision.md) §7.
- **The singleton posture across the Managers is unsettled** — see [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).
- **`Core/` has no `_module`-level owner of the "paths to the outside" idea yet.** `FileHandling/` is the closest thing, but it currently holds one stateless helper. If MIDI/MPE/keyboard handling arrives as described, this folder's shape will need revisiting rather than extending.

## Reference

Subsystems, one line each (per-file detail lives in the linked docs):

- [`docs/human-documentation/src/Core/Analysis/_module.md`](docs/human-documentation/src/Core/Analysis/_module.md) — how audio reaches the interface: the taps that carry samples off the audio thread so something can draw them.
- [`docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md) — shared file-reading boilerplate; today a single stateless JSON helper.
- [`docs/human-documentation/src/Core/MusicalScale/_module.md`](docs/human-documentation/src/Core/MusicalScale/_module.md) — the pitch arithmetic every scale consumer shares: which pitches a key, collection and rotation admit, and which of them a played note is pulled to.
- [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md) — the four singleton owners of cross-cutting state (colors, fonts, editor scale, user preferences).
- [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) — the APVTS wrapper: builds the layout and vends values/raw pointers by ID.
- [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) — where the parameter ID/range/default definitions actually live, plus the engine's pitch-update strategy switches.
- [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md) — how a parameter turns into text and back: its unit, its printed precision, and the grammar typed input has to survive.
- [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md) — the host tempo, cached on the audio thread so the message thread can read it.
- [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md) — APVTS state ↔ packed binary XML (real persistence) and plain-text XML (test fixtures).
- [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md) — project-wide constants.
- [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md) — the sine/cosine implementation that was **deleted at `2276614` (2026-08-08)**. The doc is kept for the design history it evidences; it is the one entry here with no source behind it.

## Source files

**Related — source for files this doc refers to:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
