# Addictive — Project Conventions

Single source of truth for established conventions across the **whole plugin** — not just the
UI/config system covered in most of this file today, but audio-engine, DSP, serialization, and
any other cross-cutting rule, as that code gets built. `CLAUDE.md` covers *how we work together*;
this file covers *the rules once a pattern is settled*, wherever in the codebase it applies.

`docs/plugin-vision.md` is the broader architectural vision/roadmap. A decision recorded there
graduates into this file once it's actually binding on code being written now, not just planned —
most of `plugin-vision.md` is still forward-looking (marked **OPEN** or simply not yet built), but
a few of its **LOCKED** rules already constrain code today; those are captured below.

Claude should update this file automatically whenever a new convention is agreed on in
conversation (see `CLAUDE.md`'s "Documentation maintenance" section) — append it under the
relevant heading below, or add a new heading if it doesn't fit an existing one.

---

## General engineering conventions

Rules from `docs/plugin-vision.md` that are already binding on code being written now, regardless
of which part of the plugin it's in (see that file for the full rationale), plus cross-cutting
patterns identified from the codebase's own established precedent:

- **Cross-platform from day one.** No direct Windows API calls anywhere, even though VST3-on-Windows is the only active development target right now — use JUCE's cross-platform alternatives for all file I/O, dialogs, threading, etc. (`plugin-vision.md` §19).
- **One source of truth for shared limits/constants.** A hardcoded limit or magic number that's meaningful in more than one place belongs in a single named constant, not duplicated across files — so changing it later propagates everywhere instead of requiring a multi-file hunt. `plugin-vision.md` §16 names a future dedicated `Constants.h` for the large pre-allocation limits (8 oscillator slots, 32 modulator slots, 64 effect slots) once that system is built; the underlying principle already applies to any constant today.
- **A scope holding shared functions or shared constants is a class with a deleted constructor, not a namespace (settled 2026-09-05).** `class EnvelopeCurve { public: EnvelopeCurve() = delete; static constexpr float linear = 0.5f; static float apply(float, float); };` — `inline` becomes `static inline`, `constexpr` becomes `static constexpr`, free functions become `static` members, and nested types just nest. Every call site reads identically (`EnvelopeCurve::apply(...)` either way) and a `.cpp` definition written `float EnvelopeCurve::apply(...)` is already correct for both, so the conversion touches only the declaring file. Seven scopes were converted on 2026-09-05 under this rule: `EnvelopeCurve`, `ParameterFormats`, `WaveformTrigger`, `WaveformReconstruction`, `Constants`, `ParameterConfigs`, `DomainStateConfigs`. The deleted constructor is what makes the intent explicit — the type is a named scope, never an object — where a namespace says nothing about whether instantiating it was ever meant to be possible. *Rejected: leaving them as namespaces* — identical at the call site, but the codebase then carries two spellings for one idea and no rule to pick between them for the next one.
  - **`ConfigKeys` is the one documented exemption, and it is permanent until `ConfigFactory.cpp` is split.** That file does `using namespace ConfigKeys;`, which a class cannot support, and it names **218 enumerators unqualified across 456 occurrences** — a class would force a `ConfigKeys::` prefix onto every one of them, in the single 1,216-line file whose readability matters most for authoring a new component. The distinction that makes this principled rather than arbitrary: the seven converted scopes are namespaces used *as classes* (grouped functions, grouped state), which is the thing being normalized away; `ConfigKeys` is a namespace used *as a namespace* — 218 enumerators whose whole purpose is to be pulled in unqualified by the one file that authors them. The exemption is recorded in `ConfigKeys.h`'s own file header too, so a reader of either surface finds it.
  - **A converted file's class comment must describe a class.** Several opened with "This namespace exists so…" and were reworded in the same pass; a type's own doc comment naming the wrong kind of type is a stale claim about the thing it sits on.
- **A parameter's properties are stated explicitly in `ParameterConfigs.h`, never left to a JUCE constructor default.** Flat `inline` constants named `<parameterName><Property>`, declared in the order `ID, Min, Max, Step, Default` — `Min`/`Max`/`Step` are `juce::NormalisableRange`'s three constructor arguments in that order, so the declaration mirrors the construction site, and `Default` stays last because it is a separate argument (and, for the per-index harmonic family, a *function* rather than a constant). No struct, no grouping mechanism: the flat-constant style is the convention. Settled 2026-07-26 (Chapter 4.1 of `docs/plans/2026-07-17_codebase-cleanup.md`).
  - **The step/interval suffix is `Step`, not `Interval`.** JUCE's own field is `NormalisableRange::interval`, so `Interval` would name-match what it feeds — but *interval* already means a pitch distance in this domain, and the parameter that motivated the rule (`coarsePitch`) is measured in semitones, where `coarsePitchInterval` reads as exactly the wrong thing. `StepSize` was also rejected: every other suffix in the file is one short word (`ID`/`Min`/`Max`/`Default`), so a longer one reads as a different category of thing.
  - **Two parameters that happen to share a range still get their own constants.** `harmonicVolume*` and `harmonicPhase*` are both `0..1` today, but a gain and a fraction-of-a-cycle are different quantities that coincide; separate constants let either diverge (a dB range, a skew) by changing a number instead of unpicking a shared one.
  - **A unit suffix is added only where a group mixes units** (settled 2026-08-23, by the anchor amplitude envelope). `ampEnvAttackMinMs` and `ampEnvSustainMinDb` carry `Ms`/`Db` after the property suffix, because that group is the first in the file to put four millisecond values beside one decibel value — an unsuffixed `ampEnvSustainMin` reads as another time. Groups whose members share one unit keep the bare `<parameterName><Property>` form, and unitless members (the envelope's three tensions) never take a suffix. Applying it everywhere was rejected: a suffix that is always present stops carrying information, and the point of this one is that its presence is the warning.
  - **A range's skew is authored as the value its control's midpoint should land on**, not as a skew factor. `ampEnvTimeCentreMs = 400.0f` fed to `juce::NormalisableRange::setSkewForCentre()` states the musical fact — "the middle of the knob is 400 ms" — where the equivalent skew factor (≈0.188) is an arithmetic consequence no reader can sanity-check. The constant is named for what it means, not for the JUCE call it feeds.
  - **A decibel range gets skewed too, and for a different reason than a linear one (settled 2026-08-23, by the envelope's sustain).** Decibels are already the fix for a *linear gain* control spending most of its travel where the ear separates nothing — but they leave every decibel equally wide, and a decibel near 0 matters far more than one near the floor. Unskewed across `-60..0 dB`, the drop from -30 to -40 dB gets five times the travel of the drop from -2 to -4 dB, which is backwards. `ampEnvSustainCentreDb = -6.0f` anchors half the control on **half the perceived volume**. **The general rule: a logarithmic unit is not automatically a well-distributed control — ask separately whether the range is *interesting* uniformly, and skew if it is not.** The accepted cost is always at the far end (here, the last 20 dB occupies a fraction of a percent of the travel); state it rather than discover it.
  - **A parameter's step matches the decimal places its field prints.** Settled as a relationship by `coarsePitchStep` in 2026-07-26 and applied as the deciding rule for a whole group 2026-08-23 (envelope times `0.01` ms, sustain `0.01` dB, tensions `0.001`). A value that snaps finer than it displays makes the shown number stop matching the stored one. The two rejected alternatives are worth knowing, because both are defensible: effectively-continuous steps in the harmonic parameters' `0.0000001f` style make snapping unobservable but give up the relationship; coarser steps give hosts a friendlier `getNumSteps()` count at the price of visible quantization in a field.
  - **Time fields keep three significant digits (settled 2026-10-04).** Glide and the amp envelope's four times print through `ParameterFormats::adaptiveDecimals` while keeping their 0.01 ms step, the developer's stated exception to step-matches-decimals so the fields stay short.
  - **A parameter owns its own presentation — name, unit, formatting, parsing (settled 2026-08-24).** `ParameterRegistry` gives each parameter a display name and an attribute set from `ParameterFormats`, so the typed-entry popup, the draggable label, the host's parameter list and the automation lane all read one source. Two alternatives lost. **The config** (a `decimalPlaces` on `TextLabelDraggableConfig`, the shape that existed before) widens a shared config and every widget using it, and is UI-side only — so the host keeps showing raw numbers. **The widget** gives no shared truth at all. A corollary: presentation is grouped by *kind of quantity* (`ParameterFormats::Unit`), not per parameter, so four times in milliseconds cannot drift apart; and dispatching on `getLabel()` was rejected because it would make the unit string load-bearing logic rather than display text.
  - **The step-matches-decimals relationship has one home, and the harmonics are its one stated exception.** `decimalsForStep()` in `ParameterRegistry.cpp` derives the printed decimals from the parameter's step, so the two can no longer be numbers in two files that happen to agree. `harmonicVolumeStep`/`harmonicPhaseStep` are `0.0000001f` — the deliberately-kept rejected alternative noted above — so they state their decimals (3) explicitly instead. Deriving there would print seven places; changing the step to fit the rule was rejected because it changes what the engine reads and moves every null-test baseline. **Derive it with a logarithm, not by multiplying by ten until the step reaches 1** — `0.01f` is stored a hair below a hundredth, so the counting form takes three multiplications and reports three places where it means two. That bug shipped into a first draft and was caught only by `ParameterRegistryTests`.
  - **A property JUCE hardwires gets prose, not a constant.** `AudioParameterInt` builds its own `NormalisableRange` with `interval = 1.0f` internally and ignores the caller, so an `octaveStep = 1` would look like configuration while changing nothing — the same defect as a filler comment. State the structural value in the header's `/** */` instead, so the next reader stops looking for the constant. The general rule: **a constant nobody can honour is worse than no constant**, because it invites a change that silently does nothing.
- **Single owning collection per object type (the Manager/Factory pattern).** `ColorManager`, `FontManager`, and `ConfigFactory` all follow the same shape: one singleton owns the single canonical collection of every instance of one kind of object, addressable by a key/enum; everywhere else in the codebase holds only a reference or key to an entry in that collection, never its own copy. The point is to stop a category of object from sprawling into an ever-growing set of separately hardcoded instances scattered across many files — instead there is exactly one place that "roots" the whole category, and every consumer becomes a subscriber to one entry in it via a key, the same reference-not-object relationship documented for configs specifically in "Component and config architecture" below. This is treated as a deliberate, general design strategy for the codebase, not something scoped to Graphics/configs — it's expected to keep being applied as new categories of shared, hardcoded-per-site objects are identified (e.g. a proposed future `IconManager` collapsing per-call-site icon glyph literals the same way).
- **A flat inline switch in the relevant `*Configs.h`, not a Manager/registry class, for a small closed set of dev-facing behavior options.** `ParameterConfigs::pitchUpdateStrategy` (an `enum class PitchUpdateStrategy { SampleAccurate, Periodic }` plus a plain `inline` variable) is the pattern: switchable at runtime by editing the variable directly, same spirit as any other `Constants.h`/`*Configs.h` value, no UI or persistence built around it. Settled 2026-07-16 (`docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`, Chapter 5) when the alternative — a `ParameterUpdateStrategyManager` singleton matching the Manager/Factory pattern above — was judged over-engineered for what will likely only ever be a handful of strategies. Reserve the Manager/singleton pattern (previous bullet) for cases that actually need per-key *runtime registration* (a growing/open-ended collection addressed by key); reach for a flat inline switch instead when the option set is small, closed, and only a developer (not the end user, not a file format) needs to flip it.
- **User-scoped persisted files live under `juce::File::userApplicationDataDirectory`, in an `Addictive/` sub-folder** (e.g. `%APPDATA%\Addictive\settings.json` on Windows) — not `userDocumentsDirectory`. Settled 2026-07-12 when `UserSettingsManager` gained its first real save-to-disk call site (`docs/plans/2026-07-06_resizes-implementation.md`, Chapter 6): the vendored `juce_File.h` doc comment for `userApplicationDataDirectory` explicitly describes it as "the folder in which applications store their persistent user-specific settings" and recommends a per-app sub-folder — Documents is user-visible file storage (presets, exports the user intentionally created), not where a hidden preferences file belongs. `UserSettingsManager::save()` itself creates the sub-folder if missing (`file.getParentDirectory().createDirectory()`), so no caller needs to know about first-run bootstrapping. Any future file-backed Manager that persists user-scoped state (as opposed to user-created content like presets) should resolve its file the same way.
- **Files the user creates or may hand-edit live under `Documents/Addictive/<Kind>/` (`UserFolders`), next to the AppData rule for settings (settled 2026-09-30).**
- **The evidence bar for a defect is set by fix-determinacy, not by how the defect was found (settled 2026-08-19).** The tempting rule is "anything found by reading code must be reproduced before it is fixed, anything observed can be fixed directly." That is the wrong axis, because it blocks structural fixes behind demonstrations that may not be producible and waves through behavioural fixes that are really guesses. The rule instead is: **does reading determine the fix?** If reading settles both the defect *and* what to do about it, fix on the reading — a structural claim ("this allocates on the audio thread", verifiable in the JUCE source) needs no reproduction, because a reproduction would add no information. If reading settles the defect but leaves the fix **underdetermined** — several defensible behaviours, no recorded preference — then reproduce first, because **the reproduction is what selects between the candidate fixes**, not a formality performed before starting. Worked example of both halves in `docs/plans/2026-08-19_plan-a-overtone-audio-path.md`: the audio-thread allocation was fixed on the reading, while the note-off semantics had three defensible answers and had to be pinned down before any code was written. A corollary that came out of the same session: **a defect your DAW cannot produce is not a low-priority defect, it is a defect only an automated test can ever guard** — Ableton never sends a second note-on without an intervening note-off, so no amount of manual play would have caught that bug or would catch its regression.
- **A Manager owns, vends, and loads/saves its own file format.** A singleton Manager's own class (`ColorManager`, `FontManager`, `UserSettingsManager`) is a get/set store that also knows how to populate itself from — and, where implemented, persist itself to — its own external file format (skin JSON, user-settings JSON, ...), via instance methods (`load(file)`, `loadFromString(text)` where applicable, `save(file)`) directly on the Manager. The generic "read → parse → validate it's a JSON object" boilerplate is shared via the stateless `Core/FileHandling/JsonFileLoader` helper (`loadObject(file)`/`parseObject(text)`, both returning `std::optional<juce::var>`) — each Manager calls it, then does its own field-populating logic and its own failure-message wording (the helper itself never logs). This reverses the Manager/Importer split the 2026-07-05 component-manager-pattern-consolidation session had established (`docs_old/plans/2026-07-05_component-manager-pattern-consolidation.md`) — reverted 2026-07-10 (`docs/plans/2026-07-06_resizes-implementation.md`, Chapter 5) once a fourth planned file (a `UserSettingsExporter`) would have made the split's real cost — one more file touched per new setting/colour/font key, for a consistency win nobody was relying on — outweigh its benefit. `FontManager` needed no change: it already loaded its own embedded `BinaryData` typefaces directly, with no separate Importer to begin with, so it was already this chapter's target shape. This is the current rule for any *future* file-backed Manager too (e.g. a future `VoiceManager`/`ModulationRouter` that persists its own state) — there is no Importer/Exporter class family to spawn per Manager anymore.
- **Text a user reads as code — the console's log and command field — uses `FontManager::Mono`.**

---

## Build system / CMake

- **`juce_generate_juce_header(<target>)` only works on a target created by `juce_add_plugin`/
  `juce_add_console_app`/`juce_add_gui_app`** — it hard-errors on a plain `add_library` target,
  since those don't get the `JUCE_GENERATED_SOURCES_DIRECTORY` property it requires. Consequence:
  there's no way to introduce a plain intermediate "core library" target that multiple `juce_add_*`
  targets link, if any of its own sources need `#include <JuceHeader.h>` — a second `juce_add_*`
  target must link the *existing* `juce_add_plugin`-created shared-code target directly instead
  (see `Addictive_Tests` linking `Addictive` in `CMakeLists.txt`, and the discovery process in
  `docs/plans/2026-07-04_testing-system.md` §10).
- **A `juce_add_plugin` target's own dependencies (`target_link_libraries`) should be `PUBLIC`, not
  `PRIVATE`, whenever another `juce_add_*` target links it directly** (as opposed to only being
  consumed by JUCE's own auto-generated per-format wrapper executables) — **specifically for their
  `INTERFACE_INCLUDE_DIRECTORIES`.** `juce_add_plugin` already re-exports its own effective compile
  *definitions* as an `INTERFACE` property regardless of how a dependency was linked (so e.g.
  `JUCE_TARGET_HAS_BINARY_DATA=1` reaches a second target either way) — but plain include
  directories get no equivalent re-export, so a `PRIVATE`-linked dependency's generated headers
  (e.g. `BinaryData`'s generated `BinaryData.h`) won't resolve for that second target even though
  the matching `#if JUCE_TARGET_HAS_BINARY_DATA` guard around the `#include` evaluates true. Bit
  us in practice: `BinaryData` stayed `PRIVATE` on `Addictive` when the rest of its module list was
  flipped to `PUBLIC`, and `Addictive_Tests` failed with "Cannot open include file: 'BinaryData.h'"
  despite the guard macro being correctly defined. This makes no difference to the actual
  plugin-format link step either way, since CMake always forwards a static library's link
  dependencies transitively regardless of visibility — only compilation of a *second* target that
  links the shared-code target is affected.
- **Any new folder under `src/` that shouldn't ship inside the actual plugin binary** (e.g.
  `src/Tests/`, holding the `Addictive_Tests` console app's own sources) **must be explicitly
  excluded from `Addictive`'s source glob** in `CMakeLists.txt` (`list(FILTER ... EXCLUDE REGEX ...)`)
  — the glob-everything-under-`src/` convention otherwise pulls it straight into the shipping VST3/
  Standalone binary. `Addictive_Tests`'s own `target_sources` glob (`src/Tests/*.cpp`/`*.h`) must be
  kept in sync with this exclusion whenever either one changes.
- **`HarmonicKernelsAvx2.cpp` and `HarmonicKernels.h` are the only files that do not include `<JuceHeader.h>` (settled 2026-10-06)** — an inline function compiled under `/arch:AVX2` can be linked into every other file and crash a CPU without AVX2.

## Testing (`src/Tests/`)

**What gets a test at all, settled 2026-09-12.** The suite was 70 unit-test files and 34 screenshot
folders, most of them asserting numbers read off the implementation, and half of it was deleted; these
six rules are what stops it growing back.

1. A unit test exists only for logic with a right answer independent of the implementation: DSP and
   tuning math, serialization round-trips, registry and config lookups, state-machine transitions,
   and a bug that was actually reported.
2. Nothing whose expected value is read off the implementation gets a test — positions, sizes,
   insets, spacing, fonts, colours, hover, drag feel — because that is verified by eye.
3. The screenshot suite is three keys, one per top-level screen; a fourth needs the developer's
   explicit approval. A fourth key, `EffectsCanvas`, was approved by the developer on 2026-10-16 for the Effects tab, and a fifth, `MixTab`, on 2026-10-31 for the Mix tab.
4. The screenshot suite runs at most once per plan, at the end, never per checkbox.
5. The unit-test suite may not exceed its cap without the developer saying so, and adding one means
   naming which category in rule 1 it falls under. The cap was 39 and was raised to 50 on 2026-09-30 for
   the command window, because the developer lets it grow slowly as complexity jumps, provided every
   test follows rule 1 and is written before the code it verifies. It was raised to 51 on 2026-10-03 for the keyboard strip's `KeyboardInputTests`. It was raised to 52 on 2026-10-04 for the keyboard-navigation controller's `NavigationTests`. It was raised to 53 on 2026-10-04 for the manual system's `ManualCoverageTests`. It was raised to 54 on 2026-10-06 for the engine's `HarmonicKernelsTests`. It was raised to 55 on 2026-10-16 for the effects set's `EffectsPatchTests`. It was raised to 56 on 2026-10-16 for the effects set's `EffectsDspTests`. It was raised to 57 on 2026-10-16 for the effects set's `EffectsEngineTests`. It was raised to 58 on 2026-10-23 for the preset set's `PresetLibraryTests`. It was raised to 59 on 2026-10-27 for `LayoutLintTests`, under 'a bug that was actually reported'. It was raised to 61 on 2026-10-31 for the generators and mixer set's `GeneratorBankTests` and `MixerEngineTests`.
6. A plan states "not testable" once per chapter, never per checkbox.

- **One `juce::UnitTest` subclass per system under test**, under `src/Tests/UnitTests/`, named
  `<SystemName>Tests` and self-registering via a `static <SystemName>Tests <camelCaseName>;` at
  file scope — no manual test registry to maintain. `UnitTest`'s constructor takes a category
  string as its second argument; established so far: `"Core"` for non-graphical engine logic,
  `"Graphics"` for UI-adjacent config/style logic. Keep new test files consistent with whichever
  category the system under test itself belongs to.
- **A cross-cutting *property* may be organised as its own test class instead (settled 2026-08-20).** The rule above is per-system; a property like "running the same cycle again leaves the same state and accumulates nothing" belongs to no one class, so splitting it across per-system files means writing the same reasoning several times and silently not covering the next stateful component someone adds. Use this shape only when the property genuinely spans systems; a test that happens to touch two classes is still a per-system test of the one it is about.
- **A test touching a process-wide singleton (`ColorManager`, `ConfigFactory`,
  `UserSettingsManager`, ...) must restore the original value before returning** — these singletons
  persist for the lifetime of the `Addictive_Tests` process, so a value left mutated by one test
  leaks into every test (or real usage) that runs after it in the same process.
- **"Agent invokable" does not mean a wrapper script calls `claude --print` itself.** Each testing
  system's Python wrapper (`run_pluginval.py`, `run_screenshot_tests.py`, `run_null_tests.py`, ...)
  stays raw-tier only: build, run the real tool, print its output, exit with its exit code. An
  agent satisfies "agent invokable" by running that script directly in a normal session and reading
  the output itself — no separate Claude-triage layer needed on top (settled 2026-07-05, closing
  `docs_old/plans/2026-07-04_testing-system.md`). `check_warnings.py`'s embedded `claude --print`
  call is a deliberate exception, not the pattern to copy — clang-tidy output needs turning into a
  written fix-plan file as its own deliverable, which the four testing-system wrappers don't.
- **A CMake target built via `cmake --build <dir> --target <name>` against the Visual Studio
  generator invokes that target's `.vcxproj` directly, bypassing the `.sln`'s `ZERO_CHECK`
  dependency** — so a newly added `.cpp`/`.h` under a `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)`
  folder (e.g. `src/Tests/`) silently isn't picked up until an explicit reconfigure runs first.
  Wrapper scripts building `Addictive_Tests` this way (`scripts/build_debug_tests.py`) always
  reconfigure before building rather than trying to detect whether one is needed.
- **A screenshot entry's `keyName` is its own namespace, and must be unique across the whole suite (settled 2026-08-19).** The instinct is to name an entry after the `ConfigKeys` enumerator it is built from, but **two component types sharing one config key is normal** — it is exactly what the co-location rule encourages — so that instinct produces duplicate `keyName`s. Baseline *files* survive it (they sit in per-component-type folders), which is what makes it dangerous: the only symptom is `--approve`/`--key` silently acting on whichever entry it finds first. The rule is therefore that `keyName` is **allowed and expected to diverge** from the enumerator when it must, and on a collision you rename **the screenshot entry, not the config key**. Uniqueness is enforced by a validation pass that fails the run naming both offending entries — not a `jassert`, which compiles out of Release and reads as a developer trap. **Implemented 2026-08-20** (`ScreenshotTestRunner::duplicateKeyNameError()`), together with the other half of the same rule: `--key`/`--approve` accept the qualified `ComponentType::keyName`, and a bare name that matches more than one entry is an error listing the candidates rather than a silent first match.
- **Assert on a countable property, not on elapsed time (settled 2026-08-19).** the unit tests
  build **Debug** (`tests/bin/Debug/`), so a wall-clock figure it produces is unoptimised fiction that
  drifts with the machine — assert the deterministic quantity underneath the performance claim instead:
  allocation count, object count, call count. The one wall-clock figure is `run_benchmark.py`, which builds Release and only reports.
- **Run `python scripts/run_benchmark.py --compare` after any change to audio code (settled 2026-10-06)** — it reports and never fails, because desktop timing noise makes a threshold cry wolf and there is no CI.

- **A harness that fails silent needs a self-check case alongside the real one (settled 2026-08-19).**
  Where a harness's broken state and its success state look identical — an allocation counter whose
  `operator new` replacement stopped taking effect reports the same zero a passing case does — add a
  case asserting the harness can still observe the thing it is looking for.

---

## Component and config architecture

**This is the project-wide pattern for all custom graphical elements.** Every widget under `src/Graphics/` — and every plugin-specific UI built on them (e.g. under `src/Generate/`) — that is *awarded* a config (see the next rule) is driven by that config object. As the plugin grows we are deliberately building a reusable graphics library on top of JUCE. Do **not** add ad-hoc style/layout arguments to a component's constructor; that data belongs in its config.

**Every config class declares `bool operator==(const X&) const = default;` (settled 2026-08-20).** New config classes include it from the start. **Why:** it lets a whole config be compared in one expression, which is what makes a round-trip assertion survive the config gaining a field. Comparing getter-by-getter does not: `ConfigFactoryTests` named each field it checked, and when the box-model rollout appended margin/padding keys after the last field those assertions knew about, eight of the sixteen families silently stopped verifying what they claimed. Equality means **same stored fields**, not "renders the same". **The one exception is `StateColorConfig`**, whose `==` compares resolved colours instead, because a state absent from its map and one set explicitly to `base` are the same role by that class's contract — and its map is private, so a caller holding only the getters could never build a structurally equal object.

**Every config declares `describeFields()`, one entry per data member in declaration order, so a new field is live-editable and skinnable the moment it exists (settled 2026-09-30).**

**A config is awarded, not automatic — only components that actually require live editing get one.** Settled 2026-07-26. The criterion is *"will a user ever want to edit this component's appearance through the live UI-editing system?"* — not *"is this a component?"*. **Why:** giving every component a config makes the whole thing too busy, and it would bloat the future live-editing system (`plugin-vision.md` §14) with config parameters that will never be edited. The config system exists to expose what is worth exposing; every field added to it is a field that surface has to present and the user has to look past. **Rejected alternative: a config for every component**, which is the locally-simplest rule (no judgement call per component, perfect uniformity) — it loses because uniformity here has a running cost paid by every future editing surface, not a one-time cost paid at implementation.

- **Insignificant / structural util components do not get a config.** The test case that settled it: `TuningPanelComponent` is a default panel whose entire job is grouping two real unit components. Nobody will style it independently of the panel it already is. Contrast `OvertoneComponent`, which *does* get one — it is a generator's main surface, and its interior proportions are exactly the kind of thing worth live-editing.
- **No config means values stay hardcoded — but lifted, not left as bare literals.** A component without a config puts its layout/style numbers in **named `inline`/`constexpr` constants in its own header**, not as literals inside `paint()`/`resized()`. A single-consumer util component's own header is the right home; there is no need to promote them to `Constants.h`, which is for facts shared across the plugin.
- **This is the same "deserves it" filter** that governs which values graduate to config fields at all and which controls earn permanent screen space — applied one level up, to whole components.

**A layout number is NOT authored when authoring it would duplicate a relationship two components have to share (settled 2026-09-05).** `MusicalScaleConfig` deliberately carries no row height: its component's three rows are equal thirds of its own padded content, which is exactly how `TuningComponent` divides its left column — so the two units, stacked and the same authored height, land on one row pitch **by construction**. Authoring a `rowHeight` on either config would create a second source of truth for the thing that has to match: the numbers would agree the day they were written and drift the first time one was retuned alone. **The test is whether the number is a fact or a consequence** — a fact about one component (a knob's row height, a descriptor column's width) is authored; a number that is only correct because another component holds the same one is expressed as the division that produces it. The exception is narrow and everything else stays authored: the scale unit's `labelWidth`, its fixed size and its padding all live in its config as usual. Its unit test asserts the relationship rather than the number, comparing its row height against `TuningComponent`'s own rather than against 20 — a case pinned to the pixel would pass while the two drifted apart. *Rejected: authoring the row height on both configs and adding a test that they are equal* — it detects the drift but still lets it happen, and it makes the relationship something a reader has to be told about rather than something the code performs.

**Where a config file lives: with its component, not with the registry, when the component is plugin-specific.** Settled 2026-07-26 with `HarmonicEditorConfig`, which sits in `src/Generate/Overtone/Units/` rather than `src/Graphics/Configs/Units/`. **Why:** `src/Graphics/` is deliberately a *reusable* component library, so a config describing one generator's surface does not belong inside it. Configs for `Graphics/` widgets and `Graphics/Units/` composites still live in `Graphics/Configs/`. The exception costs one `Generators/`-rooted `#include` in `ConfigFactory.h` — mark it in place so it reads as deliberate. **Rejected alternative: all configs in `Graphics/Configs/`**, which had the stronger local case (perfect uniformity, no cross-root include, and generator-specific *keys* already live in `ConfigKeys.h`); it lost because keeping the library free of plugin-specific data is worth more than one folder's uniformity. **Keys are the exception to the exception** — every key stays in `ConfigKeys.h` regardless of where its config file lives, since the whole point of that header is one place to look.

**What a config is.** A config is a value object carrying all visual style and layout data for one component. Each component is constructed from a single **key** (a `ConfigKeys::XxxType` enumerator); in its constructor it resolves its config from the `ConfigFactory` (`config(ConfigFactory::getInstance().getXxxConfig(key))`) and holds that `const XxxConfig&` reference for its lifetime. Per-instance content (a label string, a bound `parameter&`) stays a separate ctor argument. This keeps every construction site to a key plus any content, and lets new style fields be added later without breaking callers.

**Config data vs. component state.** A config is immutable, shared data: one instance is held by reference (eventually by every component built from the same key), so a config value is identical for all of them. A component may still hold its own fields — but *only* for **runtime state that changes independently of the config**, i.e. values the user or program can flip per instance after construction. `PanelComponent::floating` is the canonical example: whether a panel floats depends on the user choosing to float *that* window, not on a plugin-wide style value, so it lives on the component, not in `PanelConfig`. `minimized` is the same. Rule of thumb: if two components sharing one config reference must be able to differ in a value, it is state and belongs on the component; if they always share it, it is style and belongs in the config. When such state needs to be rendered by a child component, the owning component is the single source of truth and **pushes it down via a setter** (`PanelComponent::setFloating` → `HeaderComponent::setFloating`) rather than duplicating it in the child's config. A header's own top edge is the exception: it is an unconditional visual (always drawn in `HeaderComponent::paint()`), not state pushed down from the panel — the panel's outline and the header's top edge are independent, so there is no `setOutline` to keep in sync.

**Ownership — `ConfigFactory`.** Configs are constructed once and vended by the `ConfigFactory` singleton (same `getInstance()` pattern as `ColorManager`/`FontManager`), retrieved by a descriptive style key. Exactly one instance of each config lives in memory; every component that needs it holds that same instance by reference. Editing a config's values in place and calling `repaint()` on the editor restyles the whole UI live — this is the foundation for the future skin system.

**Hierarchy — child configs via keys.** A config holds its children's **keys**, not embedded config objects — this is what lets editing one config in place restyle the whole tree (an embedded copy would go stale). `PanelConfig` holds an `std::optional<ConfigKeys::HeaderType>`: presence means "render this sub-component", `std::nullopt` means "don't". The data itself encodes the intent, so there is no separate `bool hasHeader` flag. The parent component reads the key (`config.getHeaderKey()`) and passes it straight to the child's constructor, which resolves its own config. **A component that *derives* another component holds its base's key the same way** (settled 2026-07-26): `OvertoneConfig` holds a `ConfigKeys::PanelType`, and `OvertoneComponent` passes `config.getPanelKey()` up to `PanelComponent` rather than taking two constructor arguments — so "one key plus per-instance content" holds even when a component needs two configs. **Why not grow the base's config instead:** an `OvertoneComponent`-specific field on `PanelConfig` would attach that generator's proportions to every panel in the plugin. **Implementation note:** the base is constructed before any member, so the base-initializer must do its own `ConfigFactory` lookup rather than reading the derived class's `config` reference, which does not exist yet. Keys live in `ConfigKeys.h` (not `ConfigFactory.h`) so configs can reference key types without a circular include against the factory.

**Parent/child data flow.** A parent may need its child's style as input to its own layout. `PanelComponent` reads the header's `getTextOffset()` + `getTextHeight()` to compute its header strip height before the `HeaderComponent` draws itself. Since the panel holds only the header *key*, it resolves the `HeaderConfig` from the factory (`ConfigFactory::getInstance().getHeaderConfig(config.getHeaderKey())`) — see `PanelComponent::headerStripHeight()`. Guard every such access with `hasHeader()` before calling `getHeaderKey()`; the latter dereferences the optional and is undefined behavior when empty.

**Bool convention.** Field is the bare noun (`floating`, `outline`, `close`); getter is `is/has{Name}()` (`isFloating()`, `hasOutline()`, `hasClose()`). This keeps members and member functions visually distinct — see `docs/lessons.md`.

**Lifetime rule.** A component holds `const XxxConfig&`, so the config must outlive it. The `ConfigFactory` singleton owns every vended config and outlives all components, so anything resolved from a key is safe — and because every component now resolves its own config from a key, no component (nor `PluginEditor`, nor `HarmonicEditor`) holds a config by value any more. A component needing a panel/slider/etc. that used to be a local config simply gets its own `ConfigKeys` entry and `ConfigFactory` map row (e.g. `HarmonicBorderPanel`, `HarmonicContentPanel`).

**Folder layout.** `ConfigFactory` lives in the `src/Graphics/Configs/` root. Every other config lives in a subfolder mirroring the element it styles: `Configs/Components/` for `Graphics/Components/` widgets, `Configs/Units/` for `Graphics/Units/` composites. A config's include path is therefore e.g. `"Graphics/Configs/Components/PanelConfig.h"`. `Configs/Shared/` holds configs that don't belong to one component — `StateColorConfig` and `EdgeConfig`, both referenced by key from many unrelated configs — so it doesn't mirror a `Graphics/Components/` or `Graphics/Units/` folder the way the other two subfolders do.

**This describes the *shared-widget* configs only.** Section-specific configs live under their owning section folder instead (`OvertoneConfig` and `HarmonicEditorConfig` under `src/Generate/Overtone/`), per the plugin-specific-config rule above and the section-folder convention below. Their **keys** still live in `ConfigKeys.h` and they are still vended by `ConfigFactory` like every other config, so the split is visible only as a `Generate/`-rooted `#include` in `ConfigFactory.h`.

**The box model: margin outside the border, padding inside it.** Settled 2026-07-26, implemented 2026-07-30. A component's bounds are read in three bands, matching CSS: *bounds → subtract margin → draw the border → subtract padding → draw the internals*. `BaseComponent::getBorderBounds()` gives the first, `getContentBounds()` the second; both resolve against **current** bounds every call, never cached. Both bands are `EdgeConfig` values reached by an `std::optional<ConfigKeys::EdgeType>` key on the owning config, so "no inset" is `std::nullopt` rather than a zero to remember to author. **These two names were transposed in the original description and corrected during the design session — do not "restore" the other order.** The reason it mattered enough to fix: this vocabulary goes onto every config, and a convention that fights universal muscle memory gets misapplied silently, since no compiler and no test catches an inset put in the wrong band.

- **A margin lives INSIDE the component's own bounds.** The component is handed a slot and declines to paint in the outer band; it does not overflow its bounds the way `juce::FlexItem::withMargin()` does. So a parent sizing a slot must add `getTotalMarginWidth()`/`getTotalMarginHeight()` to the size it wants the child to actually render at — handing it exactly that size renders it *minus* the margin, shrinking the child instead of spacing it.
- **`paint()` must not call `fillAll()` on a component with a margin.** `fillAll()` floods the whole component including the margin band, which silently defeats the entire model. Use `g.fillRect(getBorderBounds())`.
- **Two component families sit outside the box model entirely, and it is structural rather than an oversight** (established 2026-08-07). `BaseInteractiveSliderComponent` derives `juce::Slider` and `BaseViewportComponent` derives `juce::Viewport`, so neither can derive `BaseComponent` — and neither re-declares any of the box-model API. **They cannot carry a margin or padding at all today.** So both `BoxSlider`s, and `MenuDropdownComponent::ListHolder` (a plain `juce::Component`), keep `fillAll()` legitimately: the rule above is conditional on *having* a margin, and they have no mechanism to acquire one. Giving them the box model means re-declaring the contract on those bases first — a real piece of work, not a sweep. Until then, treat "does this derive `BaseComponent`?" as the eligibility test before planning any box-model change.
- **`EdgeConfig`'s two-argument form is horizontal-then-vertical**, deliberately inverting CSS's vertical-then-horizontal. JUCE's own width-then-height convention wins: `juce::Rectangle(x, y, w, h)` and this codebase's `fixedWidth`/`fixedHeight` both read horizontal first, and internal consistency beats external familiarity. The four-argument form does *not* diverge — it stays clockwise from the top, as CSS has it.
- **Edges scale with the global step only when the component is not already transformed.** A component `layoutRow()` gave a fixed axis carries an `AffineTransform::scale(step)` that already cascades to everything painted inside it, so scaling the edges too would square it. The condition is read via `isTransformed()` rather than re-derived from the fixed-axis branch, so it stays correct whoever applied the transform.
- **Insets clamp to an empty rectangle, never a negative one.** Outgrowing the box is a layout outcome at a low step, not a programming error, so it does not assert.

**What counts as a box-model number, settled 2026-08-07.** A number is margin or padding **only if a human chose it to create empty space**. Two classes look like insets and are not, and both must stay as they are:

- **Stroke-derived insets must keep tracking `outlineWidth`, not be authored beside it.** Both `BoxSlider`s do `getLocalBounds().reduced(outline)` because the value fill has to sit *inside* its own stroke. Re-authoring that as an `EdgeConfig` turns one number into two that merely happen to agree — the exact bug standardizing `outlineWidth` existed to kill, and `BoxSliderVerticalComponent.cpp` already carries a comment saying so. Same for `HarmonicEditor`'s `.reduced(1)` against a panel's outline.
- **Structure and size are not spacing.** A ratio says how a thing *divides* (`middleRatio`, `controlWidth = width / 4`); a size says how big something *is* (`controlBarHeight`, `labelHeight`). Neither is a distance between things. These stay as local constants, which is why `TuningComponent` kept `middleRatio`/`middleGap` after converting everything else.

A third test catches the remaining near-miss: **if no component's bounds contain the space, no margin can hold it.** `HeaderComponent::rightReservedWidth()` adds 2px per element, but `resized()` places those buttons flush — the 2px is reserved clearance beside a region, belonging to no component, so it is not a margin however much it looks like one.

**And a number can pass every test above and still stay out, when it sits behind a deliberate boundary.** `HarmonicEditor`'s `Layout::controlGap` *is* authored spacing between two components by the criterion — but `Layout`'s own comment states that geometry lives there **because** it is not worth editing live, where `HarmonicEditorConfig` holds what is. That boundary predates the box model and is a decision in its own right, so the whole struct was left alone rather than converted piecemeal. **The rule: satisfying the criterion makes a number *eligible*, not obligatory** — an existing, documented decision about where a value lives outranks a later system's appetite for it. Say which boundary applied, so the exclusion does not read as an oversight.

**What the box model covers, as of 2026-08-07.** Every `BaseComponent` descendant that had authored spacing: the preset browser and its children, the tuning unit and its children, `PanelComponent`, `MenuItemComponent`, `MenuDropdownComponent`, `ButtonTextComponent`, `ButtonIconComponent`. **Three things are deliberately outside it** — `HarmonicEditor` (the boundary above), `HeaderConfig` and the header's own spacing (reserved for a separate decision), and the slider/viewport families (structurally unable to derive `BaseComponent`; see the eligibility note above).

**`textOffset` became a padding key on `MenuItemConfig` and `MenuDropdownConfig` (2026-08-07), and `HeaderConfig` deliberately kept its own.** The first two used it identically — `withTrimmedLeft(textOffset)` before drawing a label — so both became a left-edge `EdgeConfig` read through `getContentBounds()`, changed in one pass per the standardized-field rule above. **`HeaderConfig`'s is not the same concept wearing the same name:** there the number is *both* a rectangle's X position *and* a term in a width sum (`textWidth + getTextOffset()`), so converting it is a rework rather than a substitution. It stays, along with the rest of the header's spacing, pending its own decision — and this is the case that shows why the standardized-field rule needs the judgement call kept in: identical names do not always mean identical concepts, and the test is what the number is *used for*, not what it is called.

**Spacing is always an `EdgeConfig`, even for a single edge.** A one-edge value like `MenuItemConfig`'s old left `textOffset` becomes `EdgeConfig(0, 0, 0, 6)` rather than staying a plain int. **Why:** three unused zeros are cheap, and they buy "where is this component's spacing?" having exactly one answer everywhere, plus a second edge later being a value edit instead of a refactor. **Rejected alternative: `EdgeConfig` only when two or more edges are involved** — lighter per case, but spacing then lives in two shapes, the judgement has to be re-made every time, and the answer *changes* the day someone adds a second edge.

**Margins add; they never collapse.** Settled 2026-07-30, after being held provisional through the design session. Two adjacent siblings each contributing a margin produce the **sum** of the two, so **an authored edge is half the nominal gap it creates**. **Why:** FlexBox adds adjacent margins natively and hand-written `removeFromLeft()` chains add them too, so collapsing would have to be special-cased into both paths. **Rejected alternative: CSS-style collapsing** (adjacent margins overlap, the larger wins), which reads more naturally but pays for it with a max-of-adjacent-margins rule written into every layout path in the codebase.

**A *path-stroked* outline eats into the margin, because JUCE centres the stroke on the path.** Found 2026-07-30 during the first conversion, and *not* anticipated by the design. `drawRoundedRectangle` centres the stroke on the border box's edge, so half the outline width bleeds back outward into the margin band on each side. The **visible** gap between two adjacent siblings is therefore:

```
visible gap = (2 × authored edge) − outlineWidth
```

At the preset browser's `2.0f` outline that makes an authored `1` render as *touching* widgets, `2` reproduce a 2px gap, and `3` a 4px gap. **Author against the visible result, not the nominal one** — and re-derive it whenever a component's `outlineWidth` differs, since the same authored edge produces a different gap at a different stroke width. This is the single most surprising thing about the system in practice; the two numbers being different is why the constructor call in `ConfigFactory.cpp` carries the formula in a comment beside it.

**`drawRect` does NOT bleed — it contains its stroke inside the rectangle.** Verified 2026-08-07 in the pinned submodule, correcting this section's original wording, which named `drawRect` alongside `drawRoundedRectangle` and was wrong about it. `LowLevelGraphicsContext::drawRect`'s default builds its four edge bands with `removeFromTop/Bottom/Left/Right`, entirely *within* the rectangle, and the Direct2D override carries an explicit comment that it reduces by half the stroke width precisely to match that. So **which drawing call a component uses decides whether the bleed term applies at all**:

| Call | Stroke position | Visible gap between two siblings |
|---|---|---|
| `drawRoundedRectangle` (path-stroked) | centred on the edge | `(2 × edge) − outlineWidth` |
| `drawRect` (filled bands) | fully inside | `2 × edge` |

Check the call before deriving a value. `ButtonIconComponent`/`MenuDropdownComponent` stroke paths and bleed; `TextLabelDraggableComponent` uses `drawRect` and does not.

**The bleed is compensated for at authoring time, deliberately — not by the system.** Settled 2026-08-07, after the developer was asked directly whether an authored edge should instead mean the real per-side *visible* inset (i.e. the system silently adding `outlineWidth / 2` so the two numbers above collapse into one). It should not. **Why:** compensating would make the stored value and the applied value differ, and `EdgeConfig` — deliberately a dumb four-int container that knows nothing about what its numbers mean — would need a route to the owning config's `outlineWidth` to do it. Keeping the stroke out of the model keeps authored values honest and keeps the type reusable for a future per-edge `borderWidth`. **Rejected alternative: auto-compensation in `BaseComponent`'s inset resolution**, which does have a route to the config; it buys a more intuitive authored number at the cost of a number you can no longer read off the factory and trust.

**A consequence of both rules together:** an odd *nominal* gap cannot be expressed symmetrically in integer pixels, since it would need a half-pixel per side. **Symmetric sibling gaps are therefore always even** — with a path-stroked outline that is `(2 × edge) − outlineWidth` landing on even numbers at a 2px stroke, and with `drawRect` or no outline it is `2 × edge`, even by construction. An existing odd gap cannot survive conversion unchanged; it moves to the nearest even value, which is a deliberate visual change needing a re-approve. An *outer* inset is not affected — it is one margin, not a sum, so it can be any integer.

**Config key & naming conventions.** These keep the `ConfigFactory` enums/maps/keys consistent (the canonical copy is mirrored as a comment above the first enum in `ConfigKeys.h`; reference it whenever touching the system). `ConfigFactory.cpp` carries only the *ordering* half of rule 1 above its first `emplace`, not the full rule list — verified 2026-07-30, correcting a longstanding claim here and in the mirrored docs that it holds a second full copy:

1. **Enums (and their maps) are declared in alphabetical order**, mirroring the alphabetical file order of the components in `Graphics/Components`.
2. **Component classes/filenames end in `Component`, named primary-function-first then lesser**, so relatives group together: `TextLabelStaticComponent`, `TextLabelDraggableComponent`, `BoxSliderVerticalComponent`, `BoxSliderHorizontalComponent`, `ViewportHorizontalComponent`. **Rationale (the deeper principle, not just a naming scheme):** the project deliberately prefers **many small single-main-function components over few complex multi-purpose ones** — "to guard [against] having too many complex components that do many many things" (developer, 2026-07-23). *Directionality counts as a functional axis to split on*: horizontal vs. vertical is two components, not one configurable one (`BoxSliderHorizontal`/`BoxSliderVertical`, and a future `ViewportVertical` rather than a 2-axis viewport). This is the same single decision behind `Button`→`ButtonText`/`ButtonIcon`, `TextLabel`→`TextLabelStatic`/`TextLabelDraggable`, and `BoxSlider`/`Viewport`→per-direction — split by *what the widget is*; share provably-identical *behavior* via a base class (see "Component family / base-class structure"), not by making one widget configurable across conceptually-distinct roles.
3. **A component's related objects share its name** — the config is the component name with `Config` in place of `Component` (`TextLabelStaticConfig`), and so is its map in `ConfigFactory`.
   - **A component owned by one generator does not have to restate that generator's domain in its name (settled 2026-09-05).** `EffectsStripComponent` rather than `HarmonicEffectsStripComponent`, in the developer's own words: *"we already know it will act on harmonics from the fact it is part of the OvertoneGenerator."* Containment is already the qualifier, and a name that repeats it spends its length on the half a reader can see from the folder. The rule is permissive, not mandatory — a prefix earns its place when the bare noun would collide with a plugin-wide sense of the same word, which is why the sibling `HarmonicGlobalsComponent` keeps its prefix where "globals" alone would read as plugin-wide the way the global scale and the global AHDSR do. *(The developer chose both names in one answer and gave the reasoning only for the strip; the reason the prefix survives on the other is inferred from the collision, not stated.)*
4. **Keys are grouped by the element they configure**, the group sorted alphabetically within its map and kept together, the **general key first and more specific keys after**. An **underscore** marks a key for one specific parameter/element, e.g. `TuningTextLabelDraggable`, `TuningTextLabelDraggable_CoarsePitch`, `TuningTextLabelDraggable_Octave`.
5. **When one general config isn't enough** and a component needs several for different targets, append the distinguishing style to the name (no underscore), e.g. `TuningTextLabelDraggableBold`, `TuningTextLabelDraggableItalic`.
6. **A `ConfigKeys::StateColorType` key names one color role, not one component.** It resolves to a single `StateColorConfig` (base plus whichever `StateColorConfig::State` values that role defines — today `Hover`/`Select`, open-ended) for exactly one visual role — background, outline, text, etc. A component's config (e.g. `ButtonTextConfig`) holds several such keys instead of raw `ColorManager::Type` fields.
7. **A `StateColorType` key may be shared across separate owning keys only when those owners are permanently co-located by design** — same parent, fixed relationship, no scenario where they would ever diverge — never merely because their current color values happen to match. Sharing collapses at the color-role level only: the owning config keys themselves stay separate (e.g. `CloseButton`/`MinimizeButton` remain two distinct `ButtonTextType` entries), so unrelated fields on those configs — font, sizing — can still diverge later.
8. **Naming a shared `StateColorType` prefix**: concatenate the owner responsible for the grouping with the component family being grouped, as one unbroken token, then exactly one underscore before the role — `HeaderButton_Background` (`Header` owns close+minimize; both are `ButtonTextComponent`s), `PresetBrowserMenu_Background` (`PresetBrowser` owns the dropdown and the rows it builds; both are `Menu*Component`s). A field unique to only one of the merged owners keeps that owner's own key name instead, e.g. `PresetBrowserMenuDropdown_ListBackground` (no equivalent field exists on `MenuItemConfig`).
9. **For a rule-4 general-key/variant family** (one owning enum, several underscore-suffixed variants, e.g. `TuningTextLabelDraggable` / `_CoarsePitch` / `_Octave`), check the actual color value per role before naming its `StateColorType` key. If a role's color is identical across the general key and all its variants, drop the variant suffix and share one key off the general name (`TuningTextLabelDraggable_Background` covers all three). If a variant genuinely needs its own distinct color for that role, keep its full name and add the role suffix (`TuningTextLabelDraggable_CoarsePitch_Background`) — the resulting second underscore is then a real signal that this variant tracks its own `StateColorConfig`, not an accident of chaining.
10. **An `EdgeType` key names one box-model band** — margin or padding — **for one owner, never a whole component's spacing.** It resolves to a single `EdgeConfig` carrying that band's four edges, so a component wanting both bands holds two separate keys. Names follow rule 8's concatenation unchanged (`PresetBrowserButtonIcon_Margin`), and rules 7 and 9 apply as written: two owners share one edge key only when they are permanently co-located by design, not because their spacing happens to match today. Edge keys are named after their **owner**, never after an abstract spacing role — a preset palette of shared role names (`WidgetGap`, `PanelInset`) was explicitly rejected 2026-07-26, because a shared role name hides which component a number actually belongs to.

**Two different "state" axes share the word but not the meaning.** `ConfigKeys::StateColorType` picks *which role's* `StateColorConfig` to use (e.g. `HeaderButton_Background` vs. `HeaderButton_Text`) — unrelated to interaction. `StateColorConfig::State` picks *which interaction moment* within that one role's config (`Hover`, `Select`, ...) — unrelated to which role it is. Both live on the color system and both have "state" in the name, but they name orthogonal axes of the same lookup (`Config → StateColorType key → StateColorConfig → State → ColorManager::Type key → ColorManager → juce::Colour`); don't conflate them when reading or writing either enum. See also `docs/glossary.md`.

**Blank-line grouping differs between the two files that list `StateColorType` groups.** `ConfigKeys.h`'s `enum StateColorType { ... }` body has **no** blank lines between owner-prefix groups — groups are distinguishable only by prefix contiguity and alphabetical order. `ConfigFactory.cpp`'s `stateColorConfigs.emplace(...)` list, by contrast, **does** put one blank line between each group. Keep each file's own style when hand-editing either one; `new_file.py`'s scaffolder already matches this per-file.

**Known exception to rule 1.** `ConfigFactory.cpp`'s constructor has one out-of-alphabetical-order pair: `menuItemConfigs.emplace(...)` is written before `menuDropdownConfigs.emplace(...)`, even though `MenuDropdownType` sorts before `MenuItemType` everywhere else (`ConfigKeys.h`, `ConfigFactory.h`) — likely because `MenuDropdownConfig`'s constructor references a `MenuItemType` key. `.emplace()` call order has no effect on runtime behavior (map insertion order doesn't matter), so this is harmless; `new_file.py`'s scaffolder treats a non-alphabetical run there as a warning, not an abort.

**Documentation style (so it surfaces in CLion).** Document every config with Doxygen `/** */` blocks, and place the full `@param` list in **two** spots:

1. On the **constructor** — drives CLion's parameter-info popup (Ctrl+P) while filling in arguments.
2. On the **class** (the file-level block above `class XxxConfig`) — drives the Quick Documentation popup (Ctrl+Q / hover) at *construction sites*. When a `HeaderConfig(...)` is built inline inside `PluginEditor`, CLion shows the **class** doc there, not the constructor doc, so duplicating the `@param` list onto the class is what makes the field guide visible exactly where configs are written.

Keep the class block's prose brief (what the config is for) above the duplicated `@param` list. The `@param` descriptions are the priority — they are the field-by-field guide consulted when authoring a new config.

**Coverage.** Every Graphics component and Unit is config-driven: `PanelConfig`, `HeaderConfig`, `ButtonTextConfig`, `ButtonIconConfig`, `MenuItemConfig`, `MenuDropdownConfig`, `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig`, `TextLabelDraggableConfig`, `TextLabelStaticConfig`, `ViewportHorizontalConfig` (Components) and `PresetBrowserConfig`, `TuningConfig` (Units). Each component type has its own config type — a strict 1-to-1 match (e.g. the box slider is split into vertical/horizontal components, each with its own config, even though they share fields). New components ship with a matching `<Name>Config` and a `ConfigFactory` map plus a key enum in `ConfigKeys.h` and a getter. `scripts/new_file.py --type component` scaffolds all of this automatically via an interactive interview (see `docs_old/plans/2026-07-04_new-file-config-scaffolding.md`, the plan that built this interview, since archived) — the new component/config files are staged, but `ConfigKeys.h`/`ConfigFactory.h`/`ConfigFactory.cpp` are left unstaged for a `git diff` review before committing.

**Content vs. style — keep config count low.** Configs hold only *shared style*. Per-instance content stays a constructor argument so one config serves many instances: e.g. `ButtonTextComponent`'s `label`, and `TextLabelDraggableComponent`'s bound `parameter&`. A single `TabButton` key drives all four tab buttons; one `TuningTextLabelDraggable` key styles the whole-number tuning fields. (Otherwise ten same-styled buttons would need ten configs.) Live `juce` references (a bound parameter) can *never* go in a value config and are always ctor args.

**Per-axis fixed size (settled 2026-07-10, resizes plan §4.2 — replaces the earlier `resizes` bool).** Every config carries two `std::optional<int>` fields, `fixedWidth`/`fixedHeight`, with matching `getFixedWidth()`/`getFixedHeight()` getters — `std::nullopt` (the default) means that axis flexes with its parent; a value means the element keeps exactly that many pixels on that axis, authored against the 1300×700 default (100%) reference, never derived from the window's actual size at runtime. This replaces the old single `bool resizable`/`isResizable()` pair: a component is no longer either "fully fixed" or "fully resizable" — a `PanelConfig` entry can, for instance, fix its width while its height flexes (`TuningPanel`'s own entry is exactly this). The config classes themselves carry **no** `isResizable()` of their own any more — it was a derived convenience, and the two optionals are the actual single source of truth; a caller that needs a yes/no answer computes it from them directly (`BaseComponent::isResizable()` below does this once, for every `BaseComponent`-hierarchy class; the two sibling bases outside that hierarchy — see "Component family" below — each duplicate the same one-line derivation locally). Fields are **duplicated per config** rather than held in a base class — configs stay flat, independent value objects; revisit a base config only if genuinely-universal fields multiply. **Exception:** `StateColorConfig` has no fixed-size fields — it isn't a rendered element with its own bounds, just a color lookup, so the concept doesn't apply. Two configs (`HeaderConfig::height`, `MenuItemConfig::rowHeight`) keep their own separate, bespoke fixed-height field alongside the new pair — deliberately left unmerged in this pass (a future unification candidate, not a bug).

**Standardized behavioral config fields.** When a behavioral concept applies to more than one component/config, it gets the same field name, getter shape, and semantics on every config it applies to — not reinvented per file. Per-axis fixed size above is the reference example: threaded identically through every rendered-element config, with `StateColorConfig` the one documented exception (and exceptions are expected to stay explicit and called out, not silent). This is *not* a claim that a standardized field must be literally universal forever — it may eventually pick up its own exceptions beyond `StateColorConfig` as the plugin grows. `textHeight`-style fields (driving the actual rendered font size used in a text-size calculation, not just a layout box) were the second concept treated this way, **mostly resolved 2026-07-26**: `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig` and `TextLabelDraggableConfig` each gained an `int textHeight` directly after `font`, matching `MenuItemConfig`/`TextLabelStaticConfig`, which already did this correctly and were the reference examples generalized outward from. **The method is the point, and it is the rule for the next such concept too: all four configs changed in one pass, not one file at a time** — fixing them individually is precisely what produces the divergence this convention exists to prevent. **`outlineWidth` was the third concept, standardized the same day.** `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig`, `PanelConfig` and `TextLabelDraggableConfig` each gained a `float outlineWidth`, matching the `ButtonTextConfig`/`ButtonIconConfig`/`MenuDropdownConfig`/`MenuItemConfig` four that already had it — same name, same `float` type, same getter shape, all authored at `1.0f`, the literal each component previously hardcoded. Consumers that need an `int` cast at the call site, following `MenuDropdownComponent`'s existing precedent, rather than the field's type varying per config. **The box sliders showed why one field matters more than it looks:** each reads it *twice* — once as the box stroke, once as the value fill's inset — which as two bare `1`s was two independent numbers that merely happened to agree. **`marginKey` was the fourth concept, completed 2026-09-05** — every widget config carried one except `ButtonTextConfig`, which was simply missed; the omission was invisible because a config that cannot carry a value looks exactly like one whose value is zero, and it had already produced a registered-but-unread `OutputToggleButton_Margin`. Added with a `std::nullopt` default so no existing button moved, which is the right shape for completing a standardized field late: **finish the set, then author values one at a time**, rather than letting the fill-in change rendering as a side effect.

**`HeaderConfig` was ruled on separately the same day, and the result is the more interesting half.** It already *had* `textHeight` but sized its title font from `getHeaderHeight()`, so adding a field could not fix it. Rather than picking one of the two values, the field became a **ratio** — `textHeightRatio`, a `float` multiplying the header's own height, where `1.0` reproduces the derived calculation and `0.5` renders at half size. **The rule this establishes: when a component's font is derived from a dimension its config already owns, the authored value is the fraction, not the pixel count** — that keeps the two proportional instead of needing them kept in sync by hand. It carries a **different name on purpose**: this convention is about one concept keeping one name and one meaning, so a ratio sharing the name `textHeight` with four pixel fields would break exactly the standard it appears to join. Same-name-same-semantics cuts both ways.

**`textHeight` is a MAXIMUM, not a fixed size (settled 2026-08-07).** The authored value is what the text renders at whenever the component's *content box* can hold it; a box too short caps it instead of letting the text overflow. `BaseComponent::resolveTextHeight()` is the single implementation — a component passes its config's `textHeight` and sets the font from what comes back, rather than using the authored number directly. **Why:** the old meaning made a component correct only at the size it was authored against. `TextLabelDraggableComponent` authored `18` and was laid out into an 11px row, so the value simply rendered outside its own box — the font was derived from neither the box's width nor its height, but from nothing at all.

**It is constrained by height only — never by the measured width of the string.** **Rejected alternative: fitting to width as well**, which the original ruling asked for and which does guarantee nothing ever overflows. It was dropped once the consequence was concrete: two components sharing one config would render at different sizes as soon as their values differed in length, and a single field would visibly resize *mid-drag* as its value crossed 9 to 10 or gained a minus sign. Text too wide for its box still overflows horizontally, and that is accepted — it is a width-allocation problem, not a font-sizing one, and needs a measured-text minimum width wherever it actually bites.

**Consequence worth knowing before authoring any `EdgeConfig`: once `textHeight` is capped by the content box, a *vertical* margin pixel is spent directly out of a font size, while a *horizontal* one only narrows a box.** The two axes stop being interchangeable, which is why an asymmetric `EdgeConfig(horizontal, vertical)` is often the right answer rather than a uniform single value. `TuningTextLabelDraggable_Margin`/`TuningTextLabelStatic_Margin` are the worked example at `EdgeConfig(2, 1)`: four elements stacked in a 60px unit make vertical pixels scarce and horizontal ones plentiful. This is also the lever to reach for when a box needs more text room — dropping a vertical margin by 1 gives 2px of content height to *every* child sharing that key, without moving any layout boundary.

✅ **Applied to all six configs (completed 2026-08-07).** `TextLabelDraggableConfig` and `TextLabelStaticConfig` got the new meaning first, since only their components read a content box at the time; `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig` and `MenuItemConfig` followed in one pass, each component swapping its direct `config.getTextHeight()` for `resolveTextHeight(config.getTextHeight())`. **Verified visually inert at 26/26 screenshots 0.00%** — which is itself the useful result: it proves none of the four was rendering text taller than its own box, so the cap changes nothing today and exists to stop it happening as those components are resized. `HeaderConfig` is deliberately **not** in this set: its `textHeightRatio` is a different concept under a different name (see below).

**Shared widget shape, not independent near-duplicates.** When two or more areas of the plugin
independently need the same interaction/rendering shape — a live meter, a curve plot, a bipolar drag
control — default to one shared `Component`/`Unit` with config-driven variants (the
`BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent` split is the existing precedent: same
behavior, axis is the variant) rather than building a near-identical widget per consuming area. This
keeps the component/config count from growing one-for-one with every feature that happens to want a
similar-looking control. The bar for "same shape" is genuine behavioral equivalence, not superficial
resemblance: `TextLabelStaticComponent` and `TextLabelDraggableComponent` look similar (both render
text) but are correctly separate components because one is a read-only display and the other is an
interactive drag gesture — a real behavioral difference, not a config variant. Axis
(vertical/horizontal), spring-return-to-center, or which color roles are populated are variants;
read-only vs. interactive, or fundamentally different input gestures, are not. Confirmed 2026-07-04
while grilling the granular interface-component inventory (`docs/overviews/2026-07-04_future-architecture-snapshot.md`
§1) — three independent findings in that pass (a shared curve-display primitive, a shared live-meter
primitive, a shared bipolar-slider primitive) each resolved this same way, and `BoxSliderVertical`/
`BoxSliderHorizontal` themselves were flagged as a candidate the *existing* codebase may not yet fully
follow (see that doc's own note). Expect ambiguous cases at the boundary between "variant" and
"genuinely different behavior" — judge each on its own, the same way the `TextLabelStatic`/
`TextLabelDraggable` split already had to be judged.

**Subclassing `PanelComponent`.** A subclass that overrides `resized()` must (1) lay its own children out starting at `getContentTop()` (header height + lower offset — the same threshold `updateChildVisibility()` uses), and (2) call `PanelComponent::resized()` **last**, after its children are positioned, so the base header layout + visibility pass see real bounds. Minimize/restore is authoritative over content visibility (`updateChildVisibility(true)`); routine resizes are passive and leave externally-hidden children alone — **but only genuinely** externally-hidden children (settled 2026-07-10, resizes plan §4.1): `PanelComponent` tracks which children *it itself* hid, in `childrenHiddenBySelf`, and always re-evaluates those regardless of the routine-resize guard, so a child transiently starved out of view (e.g. a fixed-size row shrinking below its content) comes back once its bounds are valid again instead of being permanently swallowed. `OvertoneComponent` is the reference example.

**Component family / base-class structure (settled 2026-07-05, rolling out via `docs/plans/2026-07-05_component-manager-pattern-consolidation.md`).** Every `Graphics/Components/` class shares a common ancestor, `BaseComponent : public juce::Component` — chosen deliberately over the alternative (composition-only reuse) once it became clear several cross-cutting concerns (per-instance keyboard-focus/accessibility identification, a uniform `isResizable()` query, and — for `Units/` — default-size-from-config) need exactly one place to live, not one per component. Below `BaseComponent`, the codebase branches by **family** — a set of components sharing real implementation, not just a naming resemblance:

- **Naming**: `Base<Distinction><Type>`. `Base` marks "this is shared-implementation scaffolding, not a concrete widget." `<Distinction>` names *why* this branch is separate — either which JUCE class it derives from instead of plain `Component` (`BaseInteractiveSliderComponent` derives `juce::Slider`), or, when the branch still derives from `BaseComponent` itself, a behavioral family name instead (`BaseInteractiveComponent` — "interactive" isn't a JUCE-inheritance distinction, it's *why* this family of components exists). `<Type>` is the element category (`Component`, `Unit`).
- **Known branches so far**: `BaseInteractiveComponent : public BaseComponent` (hover/press tracking, `onClick`, `currentState()`, `resolveColor()` — for components whose interaction state is driven entirely through `juce::Component`'s own mouse events: buttons, menu items/dropdown, drag-value labels). `BaseInteractiveSliderComponent : public juce::Slider` (same conceptual family — hover/press-driven color resolution — but for components that need real `juce::Slider` API, e.g. `onValueChange`/`onDragStart`/`onDragEnd`/`getValue()`/`setValue()`). `BaseViewportComponent : public juce::Viewport` (no behavior of its own — a standalone sibling purely because of the inheritance constraint below, not a behavioral family the way the interactive branches are). `BaseTextEditorComponent : public juce::TextEditor` (added 2026-08-25, the **fourth** sibling; also no behavior of its own — deriving `juce::TextEditor` is the whole point, since caret placement, selection, clipboard, IME, Home/End and in-field undo are deep and already solved there). These **cannot** share one inheritance branch with `BaseComponent` — see `docs/lessons.md`'s 2026-07-05 entry on why a class can't cleanly multiple-inherit from two different `Component`-rooted JUCE branches (confirmed to apply identically to `juce::Viewport`, not just `juce::Slider`, when `ViewportHorizontalComponent` hit the same issue in Chapter 3 of the consolidation plan) — so each duplicates a small amount of hover/press bookkeeping but calls the same shared logic (below) where there is any to share. **The layout contract is no longer among what they duplicate** — see the `LayoutParticipant` bullet immediately below.
- **Prefer a shared value-object method over a shared base class when two families can't share one.** `StateColorConfig::getColor(std::optional<State>)` (folding in the `ColorManager` lookup + base/hover/select fallback) is called identically by both `BaseInteractiveComponent` and `BaseInteractiveSliderComponent` — the *real* reusable logic lives on a value object neither branch needs to inherit from, so a JUCE-inheritance split between two families doesn't force duplicating the logic that actually matters, only a few lines of bookkeeping around it.
- **`ParameterEditable` is the second not-a-`juce::Component` contract, and the pattern is now general (settled 2026-08-25).** `LayoutParticipant` established the shape: a contract carrying behaviour, deriving no `juce::Component`, reached through a virtual `asComponent()`-style accessor, that families rooted in different JUCE classes opt into independently. `ParameterEditable` is the same shape for "I edit a parameter, and it can be typed into" — `KnobComponent` (a `juce::Slider`), `TextLabelDraggableComponent` (a `juce::Component`) and the harmonic bars (a `juce::Slider` with no parameter of its own) all implement it. **Neither takes a `Base` prefix**: `Base` marks shared scaffolding *under* `BaseComponent`, and these are contracts rather than scaffolding. Like `LayoutParticipant`, it is an abstract base rather than a pure interface — its two raise helpers are concrete, because helpers built on the getters belong in one place or each family reimplements them and they drift. Two rejected alternatives are recorded in its own doc: a per-widget callback the owner answers, and each widget wiring the popup itself.
  - **A contract holding a `unique_ptr` to a forward-declared type must define *both* its constructor and its destructor out of line.** The destructor alone is not enough — the implicit constructor needs the deleter too, for the path where an exception unwinds a partly-built object, and defaulting it in the header instantiates that deleter in every translation unit that derives the class. This cost one build failure whose error text names only the destructor.
- **Right-click on a parameter control is taken by the parameter popup (settled 2026-08-25).** It raises the per-parameter popup — the plugin's typed-value surface — on every control that implements `ParameterEditable`. Three alternatives lost: **Alt+click**, which reads straight off the "Alt = alternative action" rule below and would have left right-click free, but costs a modifier the user has to discover; **right-click into a small menu with a "Type value…" entry**, more extensible but two clicks on the plugin's most common precision action; and **Shift+click**, which the vision was leaning toward but which collides with Shift being reserved plugin-wide for modulation interactions on a parameter control. **The standing consequence:** a later per-control context menu (reset, MIDI learn, the modulator list) has to live *inside* that popup rather than replacing it, and the popup's layout is built so a second section can be added below the value row without moving the value row.
- **Typed fields commit on Enter, cancel on Escape, and commit on click-away (settled 2026-08-25).** That is how text fields behave everywhere else, and matching an established convention needs no reason where deviating does. Two rejected: **click-away cancels**, safer against accidents but "I typed it, clicked back on the control, and nothing happened" is the more confusing failure; and **live commit per keystroke**, where typing `500` passes audibly through 5 and 50 and hands the host a gesture per keystroke. Three rules go with it:
  - **A commit is one complete host gesture** — `beginChangeGesture()`, `setValueNotifyingHost()`, `endChangeGesture()` — so a DAW writing automation sees one event.
  - **Out of range clamps; unparseable refuses.** Clamping matches what dragging already does, so typed and dragged input behave alike. A refusal does **not** commit and does **not** dismiss, and leaves the text exactly as typed — blanking or reverting it removes the only evidence the user has that the input did not land.
  - **A note value converts once, at commit.** `1/8` at 120 BPM writes 250 ms and the parameter stays an ordinary free-running time; a later tempo change does not move it. Rejected: switching the parameter into a live tempo-synced mode (a real system of its own — per-parameter sync state, its serialization, the audio thread reading tempo per block, the label printing `1/8` instead of ms, and a defined way back), and keeping the note string on display while the value stays fixed ms (display state that must be invalidated on drag, preset load, automation and tempo change, with nothing enforcing it stays truthful).
- **Where a widget's displayed value is a transform of its parameter, typed entry operates in *parameter* space (settled 2026-08-25, by the harmonic bank).** `HarmonicEditor`'s slope control is a **display transform, not a parameter** — at slope 1 the bars read relative to the standard series, so a correct sawtooth is a flat row of half-height bars. The parameter popup always shows and accepts the true parameter value, never the transformed one. **Why:** one typed number should always mean one thing, regardless of where an unrelated control sits. **Rejected:** *display space*, where the number would match the bar but the same typed value would mean different things depending on the slope, and the popup would have to announce which space it was in to be honest; and *editing only at slope 0*, which removes the ambiguity by making the gesture silently stop working as you move a nearby control. **The accepted cost is real and worth stating:** at slope 1 the popup's number will not match the bar's height — which is precisely when the popup is most useful, since that is when the true value is hardest to read off the screen.
  - **The rule is enforced by the popup never touching the widget**, not by a conversion being applied correctly somewhere. That is why `BoxSliderVerticalComponent`'s parameter pointer is entry-only, offers nothing that reads or writes a value through it, and registers no listener on it — the owner already subscribes, and a second subscription would fight the transform.
  - **It needs a regression test, not only a manual check.** The failure is invisible at the default: at slope 0 the two spaces coincide, so a change that routed typed entry through the widget would look correct and be wrong everywhere else. The load-bearing assertion is that the transform is **not** the identity at the far end of its range.
- **A pure function expressing a domain relationship goes public so it can be asserted (settled 2026-08-25).** `AhdsrGraphComponent::msPerPixelFor`/`fitVisibleMs` established it and `HarmonicEditor::calculateSlopedSliderValue`/`calculateInverseSlopedSliderValue` follow it. The line is not "static means public": genuinely internal helpers (`colour`, `boundaryX`, `levelToY`) stay private. It is whether the function states a *relationship the rest of the system depends on* — those are worth a test, and being static and pure is what makes testing one possible without a UI event.
- **Keyboard focus is per-component, and DAW support for it is best-effort (settled 2026-08-25, by the first component that wanted focus).** A component that needs keys calls `setWantsKeyboardFocus(true)` and takes focus itself — there is no editor-level key listener routing keystrokes to whoever should have them, and that shape was rejected: it fights the framework, and it breaks the "whoever has focus handles keys" rule the planned keyboard-navigation system is built on, at the very first field. Two consequences worth stating plainly rather than discovering:
  - **Key capture inside a DAW is not guaranteed.** Some hosts swallow keystrokes for their own shortcuts before the plugin sees them. This is a real, user-visible failure mode, not a note about the future, and no amount of correctness in the component fixes it.
  - **Focus is taken when a component starts *showing*, never when it merely becomes visible (settled 2026-08-25, after the popup shipped unfocused).** `grabKeyboardFocus()` silently does nothing unless the component is visible *and* every ancestor is visible *and* there is a real window — and JUCE reports the failure only through an assertion that fires under a debugger. The ordinary ownership shape defeats the visible-only test every time: an owner builds its child, `addAndMakeVisible`s it in its own constructor, and is parented afterwards, so visibility comes first and the grab lands on an orphan. **Being parented is the other half of the same event**, so a component that wants focus on appearing routes both `visibilityChanged()` and `parentHierarchyChanged()` to one grab guarded on `isShowing()`, and **latches it** so a later unrelated reparenting cannot snatch focus back from wherever the user has since put it. `TextEntryComponent` is the reference implementation. The failure this prevents is not just an unfocused field: dismissal wired through `onEscapeKey`/`onFocusLost` is dead too, because a component that never had focus cannot lose it.
  - **Focus is returned by *hiding*, not by destruction.** `TextEntryComponent` captures whatever held focus at the moment it took focus, and hands it back when it becomes invisible. It deliberately does not do this from its destructor: reaching for another component while it may be that component's own parent being torn down is the more dangerous of the two behaviours. An owner that destroys a focusable component without hiding it first leaves focus where it was — JUCE's `removeChildComponent` then gives focus to the departing child's former parent, which is why the parameter popup gets away with it.
  - **The keyboard route to a component is the navigation grammar**: selection is focus, and the editor hands the controller only keys the focused component declined.
- **A base class exposes a query; it doesn't silently act on its own.** `LayoutParticipant::isResizable()` (non-virtual, derived from `getFixedWidth()`/`getFixedHeight()` — see below) never rewrites the widget's own bounds. The parent doing layout is the one that consults it (or the two per-axis getters directly) and decides what to do with that answer itself. This keeps exactly one source of truth for a component's bounds (its parent's `resized()`), matching how layout already works everywhere in this codebase. The same shape is expected to apply to `floating` once that system is designed.
- **The box-model/layout contract lives on `LayoutParticipant`, not on any one family's base (settled 2026-08-19, implemented 2026-08-20).** `LayoutParticipant` is an abstract base that carries the four getters (`getFixedWidth()`/`getFixedHeight()`, `getMarginKey()`/`getPaddingKey()`), the derived non-virtual `isResizable()`, and the box maths built on them (`getBorderBounds()`/`getContentBounds()`, `getTotalMarginWidth()`/`getTotalMarginHeight()`, `resolveTextHeight()`). **It does not derive `juce::Component`** — it reaches the two `Component` methods the maths needs (`getLocalBounds()`, `isTransformed()`) through a pure-virtual `asComponent()` that every implementer answers with `return *this;`. That is what lets it sit under `juce::Component`, `juce::Slider` **and** `juce::Viewport` alike, with no diamond and no virtual inheritance anywhere. All three base classes implement it, so there is exactly **one** definition of the box model rather than one per family.
  - **It is an abstract base, not a pure interface, on purpose.** Six concrete helpers are built on the four getters; an interface carrying only the getters would have left that maths to be reimplemented per family — three copies of the CSS band order and three places for the double-scaling rule to drift. Rejected alternatives, with reasons, are in `docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`.
  - **`isResizable()` is derived and non-virtual everywhere**, so no subclass anywhere can answer it inconsistently with the two getters it comes from. The pure-virtual re-declarations the slider and viewport bases used to carry are gone; they were dead API, called by nothing.
  - **A `juce::Viewport` subclass must add `using LayoutParticipant::getContentBounds;`.** `juce::Viewport` declares a private `getContentBounds()` of its own, and C++ resolves ambiguity at name-lookup time *before* checking access, so without the using-declaration the name is a compile error in every subclass. `BaseViewportComponent` carries it.
  - **Check the JUCE class for name collisions before adding a sibling, and record the answer either way (settled 2026-08-25).** The `using` above is not a rule that every sibling needs one — it is the outcome of one specific collision. `juce::TextEditor` has none: its `getTextHeight()`, `getBorder()` and `setBorder()` collide with nothing on `LayoutParticipant`, whose font helper is `resolveTextHeight()` and whose box helpers are `getBorderBounds()`/`getContentBounds()`. **Write down that the check was made and came back clean**, so the next reader does not have to redo it to find out whether it was skipped.
  - **A JUCE base that insets its own content must be fed margin *and* padding together (settled 2026-08-25).** `juce::TextEditor::setBorder()` insets from the component's **full bounds**, not from the border box, so it is the only inset in play — handing it padding alone puts the text inside the margin band the parent's layout reserved. `TextEntryComponent` derives it as `getLocalBounds()` minus `getContentBounds()`, which keeps the global-scale rule in `LayoutParticipant` rather than reimplementing it. **Guard the write**: `setBorder()` calls `resized()`, so setting the border from `resized()` is mutually recursive unless it is conditional on the value actually changing.
  - **A JUCE LookAndFeel that paints the full bounds must be suppressed, not configured (settled 2026-08-25).** `LookAndFeel_V4` fills and outlines a `TextEditor` over `getWidth() x getHeight()` at a stroke width of its own choosing — both of which the box model owns. `TextEntryComponent` points `outlineColourId` and `focusedOutlineColourId` at a transparent colour and draws its own background and outline on the border box instead. This is the same defect `fillAll()` had in `TextLabelDraggableComponent`, arriving through the LookAndFeel rather than through the component's own code.
  - **A widget only benefits from a margin or padding key if its own `paint()`/`resized()` reads the box model.** `BoxSliderHorizontalComponent` paints into `getBorderBounds()`; `BoxSliderVerticalComponent` and `ViewportHorizontalComponent` do **not** yet, so authoring a key on those two currently does nothing at all. Wiring the config field is not the same as honouring it — check the paint path before authoring an `EdgeConfig`.
  - **A config's text height is a maximum capped by the content box (settled 2026-09-30).** `resolveTextHeight()` takes the smaller of the two, so a label's band must be at least its authored height plus its vertical margin or the authored number is silently not what renders.
- **`BaseComponent::layoutRow()` (settled 2026-07-06, Chapter 6 of the consolidation plan; reworked per-axis 2026-07-10, resizes plan §4.2)** is the shared space-distribution mechanism a parent's own `resized()` calls when it wants to arrange a row/column of `LayoutParticipant*` children (widened from `BaseComponent*` 2026-08-20) with a mix of fixed and flexible siblings — the "who consumes the fixed-size query" half of the story the bullet above deliberately left open. It's a thin wrapper around `juce::FlexBox`, decided **per axis**, not per child:

    | main axis | cross axis | behavior |
    |---|---|---|
    | flex | flex | even split among every main-axis-flexible sibling; cross axis stretches (FlexBox's own default) |
    | fixed | flex | frozen at its `getFixedWidth()`/`getFixedHeight()` on the main axis; cross axis still stretches |
    | flex | fixed | shares main-axis space like any flex sibling; cross axis frozen and aligned via `fixedChildAlignment` |
    | fixed | fixed | frozen on both axes; cross axis aligned via `fixedChildAlignment` (old behavior, updated below) |

  `fixedChildAlignment` is a trailing `juce::FlexItem::AlignSelf` parameter (default `flexStart` — top in a row, left in a column), applied only when the cross axis is fixed; a flexible cross axis always stretches regardless, so the parameter is meaningless for it. The default changed from the old `center` specifically because centering could push a fixed-cross-axis child up into a header zone when its container shrank below the child's fixed size (`docs/plans/2026-07-06_resizes-implementation.md` Chapter 4, symptom 1) — `flexStart` means starvation can only clip the far edge, never drift the near edge into another zone. It's a `virtual` method with a default implementation, not a free function, specifically so a component that needs a different distribution strategy (e.g. weighted growth instead of the even split every flexible sibling gets by default) can override it — reconciling "the base class does the work" with the query/consumption split above, since a parent still explicitly calls it from its own `resized()` rather than `BaseComponent` silently hijacking `resized()` itself.
  - **`getFixedWidth()`/`getFixedHeight()`** are `virtual std::optional<int>` (not `int`): `std::nullopt` means that axis flexes, a value means it's frozen at that many pixels — the same type end-to-end as the config field it forwards, so "fixed but no size" is unrepresentable. Default implementation (on `LayoutParticipant`) returns `std::nullopt` on both axes (fully resizable). The earlier memoizing-first-observed-size default (and the `applyFixedSizeFromConfig()` helper's original rationale) is gone as of this rework — a component with a real config-declared fixed size just overrides one or both getters to forward it (e.g. `PanelComponent`: `return config.getFixedWidth();`), and `isResizable()` (`LayoutParticipant`, non-virtual) derives to `!getFixedWidth().has_value() && !getFixedHeight().has_value()`. `applyFixedSizeFromConfig()` still exists, now per-axis (`setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()))`), and still **must be called from the end of each concrete class's own constructor body** — never from a base constructor, where virtual dispatch would resolve to the base implementations instead of the derived overrides.
  - **First production consumer: `OvertoneComponent`'s `[tuningPanel, harmonicEditor]` row** (resizes plan Chapters 3–4). `TuningPanel`'s own `PanelConfig` entry is the concrete case the per-axis rework exists for: `fixedWidth = 200`, `fixedHeight = std::nullopt` — fixed width, flexible height, so the panel stretches to fill its row's cross axis instead of centering or starving. The mechanism is also proven directly by `src/Tests/UnitTests/BaseComponentLayoutRowTests.cpp` against synthetic children covering all four table rows above.
  - **Out of scope for now, by design**: per-child weighting — every flexible sibling gets an equal share on its own axis, and there is no proportional-share config field yet. (Extending this to the slider and viewport families *was* on this list until 2026-08-20; it is done, see the `LayoutParticipant` bullet above.)
  - **Global (editor-wide) downscale step (settled 2026-07-10 as a local allotted-space check, simplified to global-only 2026-07-12).** Every fixed-axis component (`layoutRow()`'s own children, and `TuningPanelComponent::resized()`'s hand-written internal split) is rendered at a single, editor-wide step: `Core/Managers/GlobalScaleManager` (singleton, matching `ColorManager`/`FontManager`/`UserSettingsManager`'s shape) computes `min(editorWidth / Constants::width, editorHeight / Constants::height)`, snapped down to the largest rung of the authored, downscale-only `Constants::componentScaleSteps` ladder (`{0.5, 0.6, 0.7, 0.8, 0.9, 1.0}`) that's `<=` that ratio (or the ladder floor if even `0.5` doesn't fit). `AddictiveAudioProcessorEditor::resized()` calls `updateFromEditorSize(getWidth(), getHeight())` at the very top, before any child layout, since every fixed component's own rendering reads `GlobalScaleManager::getInstance().getScale()` as part of this pass. In `layoutRow()`: every child with *any* fixed axis renders at this single step; a child with no fixed axis at all is untouched regardless (returns effectively `1.0` — it's meant to flex and fill whatever space it's given, not shrink uniformly the way an authored-constant-sized component does). A step `< 1.0` is applied via a uniform `juce::AffineTransform::scale(step)`, with the component's own logical bounds (fed to `setBounds()`) computed so the *transformed* footprint lands exactly on the slot the layout intended: fixed axes resolve to their authored constant unchanged (`footprint / step == fixed`, since `footprint == fixed × step`); a flexing axis is compensated to `footprint / step` so its transformed size still fills the footprint. This exploits `setTransform()`'s documented semantics — it warps a component's position *and* size together, relative to its parent's origin, so both must be pre-divided by `step` to land the transform back on the intended on-screen rectangle. A step of `1.0` always clears any previous transform; recomputed statelessly on every layout pass, no hysteresis. Ladder is downscale-only by design: a possible future *user-facing* global-zoom feature (values above `1.0`) would need its own separate list that this ladder's steps would apply *on top of* as a base scale — auto-upscaling under an allotted-space rule is circular (flex siblings would shrink to feed fixed ones), and that's a materially different (opt-in, user-controlled) mechanism from this automatic one, not to be conflated with it if it's ever built.
  - **There is deliberately no *local* (per-row/per-panel allotted-space) starvation check anymore.** An earlier version of this mechanism (`BaseComponent::selectScaleStep()`, settled 2026-07-10 as resizes plan §4.3, with a 2026-07-12 follow-up fix for multiple fixed siblings sharing one row) computed a step per component from its own immediate allotted rectangle, then composed it with the global step via `effectiveScaleStep()` (whichever was smaller won). Removed entirely, same day, once it surfaced a real bug: `TuningPanelComponent` propagated its own *local* step outward through `getFixedWidth()` so its row siblings could reclaim freed space — but `OvertoneComponent`'s own `layoutRow()` call then treated that *already-shrunk* value as an ordinary authored fixed size and applied *its own* step on top, compounding two multiplicative factors (e.g. two ~0.7 steps compounding to ~0.5, or worse once the local multi-sibling-accounting layer was also in the mix) into a far smaller final scale than any single constraint alone justified. The global-only model removes the whole class of bug by construction: there is exactly one transform application point per component (whatever `layoutRow()` call it's a direct child of), so nothing can ever compound. `TuningPanelComponent` no longer overrides `getFixedWidth()`/`getFixedHeight()` at all (falls back to `PanelComponent`'s plain `config.getFixedWidth()`/`getFixedHeight()` passthrough), and its `resized()` is a plain, unconditional `bounds.removeFromTop(*tuningComponent->getFixedHeight())` with no step logic of its own — whatever global step its own parent's `layoutRow()` call applies to the whole panel cascades down to `TuningComponent` automatically, since a JUCE component's transform affects everything painted inside it. If a genuinely *local* starvation need resurfaces later (a component whose own row is tight independent of the editor's overall size), it should be redesigned from scratch against this lesson, not resurrected verbatim — the git history for `src/Graphics/Components/BaseComponent.cpp`/`.h` around 2026-07-12 has the removed implementation and its tests if a reference is ever needed.
- **Folder structure mirrors inheritance structure, within `Components/` only.** Base classes live directly in `src/Graphics/Components/`; each base class's concrete descendants live in a matching subfolder named after the family: `Components/General/` (plain `BaseComponent` descendants — `PanelComponent`, `HeaderComponent`, `TextLabelStaticComponent`), `Components/Interactive/`, `Components/InteractiveSlider/`, `Components/Viewport/` (`BaseViewportComponent` descendants — currently just `ViewportHorizontalComponent`; a family of one still gets its own folder, same as any other branch), `Components/Window/` (`juce::DocumentWindow` descendants — `OsWindowComponent`). **Exception: `Units/` stays a separate, parallel top-level folder**, not folded into this scheme — composite-vs-leaf-widget is a different kind of grouping than "which class do I inherit." `Units/` classes derive `BaseComponent` directly and keep the `Component` suffix; there is deliberately **no** `BaseUnit` intermediate class (settled during the resizes-implementation grilling, 2026-07-06 — it would add nothing beyond what `BaseComponent` already provides).

### Hover must not replace a state indication (settled 2026-09-03)

**A control that carries a resting state of its own renders hover as a modifier over that state's
colour, not as a colour that replaces it.** Ranking two colours into one slot means one of them is
always missing, and the missing one is the state indication -- so a hovered latched button reads as
unlatched for exactly as long as the pointer is on it, which is what the developer hit on the mute
and invert toggles.

Concretely, for such a control: `currentState()` reports its own state and **never `Hover`**, and
`paint()` dims what that resolves to. `ButtonTextComponent::hoverAdjusted()` is the implementation,
`Constants::buttonHoverDim` the amount.

**This is scoped to controls that actually have the conflict, and today that is
`ButtonTextComponent` alone.** Knobs, sliders, menu rows and icon buttons keep the skin's `Hover`
colours, because none of them carries a latch for hover to contradict. Two hover conventions coexist
in the plugin as a result; that is accepted, and widening the dim to the interactive base was
explicitly rejected. **Do not widen it without asking.**

Two consequences worth stating:

- **A skin's `Hover` entry for such a control is dead data.** Existing ones are left in place rather
  than stripped, but new skin work should not add one.
- **The base's "an overrider consults this implementation first" rule now has a named exception**, and
  `BaseInteractiveComponent::currentState()`'s own doc comment names it. A contract with an
  undocumented exception is worse than one with a documented one.

### A floating element sizes itself from its content, never from its anchor (settled 2026-09-03)

**A menu, popup or tooltip that opens against something takes its size from what it contains, and
treats the anchor's size only as a floor.** An anchor is whatever the caller happened to open
against — it can be a full-width dropdown trigger or an 18px icon button, and only the caller knows
which. Sizing from it means every caller can get it wrong the same way, and the failure is silent:
`drawText(..., true)` ellipsizes rather than overflowing, so a menu sized to 16px renders as neat
columns of "..." with nothing failing anywhere.

The floor is what makes it work for both callers at once. A dropdown's list must line up with the
visible trigger, and its trigger flexes, so no config constant can stand in for that width — but a
list must never come out *narrower* than the thing it hangs from either. Content sizing that can only
ever widen the anchor's own width satisfies both.

Three things this implies in practice:

- **Bound content sizing with authored min/max in the config, and make them required arguments.**
  Defaulted bounds get inherited without anyone deciding, which is the same failure one level up.
- **Measure everything the row reserves, not just the text** — a folder row's caret square is part of
  what its label competes with for width.
- **Measure once, when the content is set, not on every open.** Laying out glyphs allocates, and an
  open/close cycle is held to zero allocations by `RepeatedCycleTests`.

**The placement half of the same rule (added 2026-09-04).** Content sizing makes a floating element
wider than its anchor, which turns "where does it go" into the same silent failure: the main menu's
list opened rightward from an 18px button at the window's right edge, and most of it was simply never
drawn. Four rules, and the element itself owns all four — never the caller:

- **Align to an anchor *edge*, and flip edges rather than overflowing.** Left edge on the anchor's left
  by default; right edge on the anchor's right when the first would run past the window. An edge-aligned
  element still reads as belonging to the thing that opened it.
- **Move before you shrink, on *both* axes.** An element that has been slid is still whole; one that has
  been shortened has lost content behind a scrollbar.
- **Clamping is the backstop, not the rule.** A clamped element sits hard against a window edge with no
  relationship to its anchor — correct only when neither alignment fits.
- **A chain that has flipped stays flipped.** An element that opened leftward has the whole window to
  *its* right again, so re-deciding per level sends the next one back across what opened it.

Decide placement **after** the element's final size is known, never from the size the anchor implied.

### The modulation depth drag is one distance on every control (settled 2026-09-22)

**Assigning a modulator takes the same pixel distance wherever it is done — `Constants::modulationDragPixels`,
with no per-family override.** The rejected alternative was each family reusing its own value-drag
sensitivity, so that assigning felt like adjusting: it made one depth a 150px drag on a knob, 200px on
the octave field and 2000px on coarse pitch, and a control whose value sweep is deliberately long
became one whose depth could not be set in a single gesture. A depth assignment is its own gesture
with its own feel, and Ctrl still refines it by the plugin-wide ratio.

### An owner lays a panel's children out from getContentTop() (settled 2026-09-22)

**An owner positioning a `PanelComponent`'s children itself places them at `getContentTop()`, never at
the header strip's height.** The band between the two is the panel's own top padding, and a child
inside it is *hidden* by the panel's visibility pass rather than merely overlapped — which is why the
modulator dock's assignment bar disappeared the first time the dock was minimized and restored, and
why the anchor card overhung the dock by exactly that padding.

### A destructive action confirms through ConfirmPopupComponent (settled 2026-10-24)

A destructive action confirms through `ConfirmPopupComponent`, never through a confirm submenu, which the developer found a strange usage pattern.

### A view value is saved but never counts as an edit (settled 2026-10-24)

A value that only changes the view or a performance gesture is declared `countsAsEdit = false`: a preset saves and loads it, and changing it never marks the preset modified.

### Every owner of a MenuListComponent wires onDismiss (settled 2026-09-22)

**A `MenuListComponent` reports an outside click rather than acting on it, so an owner that assigns
nothing to `onDismiss` leaves its list open until a row is chosen.** The list reports rather than
hides because the owner usually has its own state to update in the same breath; the cost of that
choice is that the wiring is invisible when it is missing, which is how the insert picker, the insert
move menu, the waveform options list and the preset browser's menu all shipped with no dismissal at
all.

### A callback may destroy the object that invoked it (settled 2026-09-03)

**Any `std::function` member invoked as a callback is called through a stack copy, never through the
member.** A handler is allowed to destroy the component it was invoked from, and to reassign or clear
the very callback it is running — "switch the view, then re-ask the view what options it has" does
both at once. Destroying a `std::function` while its own body executes is undefined behaviour, so the
copy is what makes the pattern legal rather than merely lucky.

Three rules follow, and all three are live in `BaseInteractiveComponent::mouseUp` and
`MenuListComponent::dispatchLeaf`:

- **Copy the callback to the stack before calling it.** `auto callback = onClick; callback();`
- **Take anything the destroyed object owned by value**, not by reference — an id string owned by the
  row being destroyed is gone the moment the handler runs.
- **Guard anything the invoker touches *after* the handler** with a
  `juce::Component::SafePointer`, and skip it when the pointer went null. A trailing `repaint()` is
  the usual offender.

**This is a contract, not a workaround: the fix belongs in the shared invoker, not in the caller.**
Fixing only the handler that happened to crash leaves the same landmine for the next one, and the
handler that triggered it was a perfectly reasonable thing to write.

**Testing it needs an oracle other than the crash.** A use-after-free is unreliable evidence — the
first regression case for this drove the real mouse path against the broken code and passed, because
the freed object was immediately handed back out by the rebuild. Assert instead *which copy of the
callback is executing*: have the test's handler record its own address on entry and flag a destruction
of that address before it returns. Counting destructions proves nothing, since the stored copies are
supposed to die.

### Host and view — a block that can show more than one thing splits in two (settled 2026-08-29)

**Each component does one thing; a host switches between them.** When a block is going to render more
than one kind of picture, the block becomes a **host** — panel, padding, chrome, and one owned child —
and each picture becomes its own component in a `Views/` folder beside it. The developer's own framing,
settled while planning the waveform display's two measured views.

First and so far only instance: `src/Generate/Overtone/Units/WaveformDisplayComponent` plus
`src/Generate/Overtone/Units/Views/`. It is the block/child layout contract applied one level further
down — a container positions blocks, a block positions its view, and a view fills what it is handed.

- **A view derives a small abstract base, and that base gets its own header.** The host owns whichever
  view is current behind one `std::unique_ptr<Base>`, so adding the second view is a re-assignment
  rather than a type change. The base lives in its own file so a sibling view does not have to include
  an unrelated view just to reach its own base class.
- **The base declares no `update()`, `refresh()` or `tick()`.** This is the part worth stating, because
  it is the obvious thing to add. Views do not share a refresh mechanism: one may be driven by
  domain-state watches it registers itself, another by its own timer. A base-class tick would be a
  contract some views could not honour, and a host calling it would be driving something that already
  drives itself. **The host switches views; it does not run them.** Anything a view needs to be *told*
  is declared on the concrete view and reached through the concrete type.
- **A view is never a `PanelComponent`.** The host already paints the panel; a second panel inside it
  resolves and paints a second background and outline over the first, and the copy that loses loses
  silently. A view derives plain `BaseComponent`.
- **The host owns the padding; the view owns no inset.** The host hands the view the content box its
  own padding carved out, so a view applying an inset of its own would take it twice.
- **Reach the concrete view by cast, not by a typed pointer kept beside the owning one.** A second
  pointer is one line and free, but it is an invariant a future selector has to remember — and
  forgetting it dangles rather than failing to compile. A `dynamic_cast` has nothing to maintain and
  degrades correctly: a message meant for one view is dropped when a different one is current.
- **Each view owns its own colour keys** rather than sharing with its siblings, even where all of them
  resolve to the same palette role. Rule 7 shares a key only between owners co-located by design, and
  independently swappable views are not that.
- **Do not build the selector until there are two views.** A switch against one option is scaffolding
  that has to be redesigned the moment it is first used for real. Split the classes early — that is
  free and verifiable — and add the switching when there is something to switch to.
- **The host asks a view what it can do; it does not know (settled 2026-08-29).** Once there is more
  than one view, the base gains **capability queries** — defaulted virtuals like
  `supportsScaleModes()` / `supportsTimeBase()` — and the host builds its chrome from the answers.
  A control that does not apply to the current view is **not offered**, rather than offered and
  quietly meaning nothing. This is what removes the "what should the menu show for a view that has no
  X?" fallback, which is otherwise a placeholder masquerading as a decision.
  - **This is not the same thing as the base-class tick above, and the distinction is the rule.**
    *A tick is a promise every view must keep; a query is a question every view can answer.* Add a
    query freely; add a tick only if every view can honour it.
  - **Default to the honest "no", so a view opts IN by overriding.** A view added without thinking
    about a capability then answers correctly instead of being pushed toward a wrong override.
  - **Anything the host cannot invent on a view's behalf is pure, not defaulted.** A display name is
    the example: a view the host had to name could be added with that name forgotten, and nothing
    would report it.
  - *Rejected:* `dynamic_cast` at each call site (answers "does this support X" by enumerating types,
    and grows with every view) and a `ViewType` enum on the host switched on for behaviour (no base
    change, but it makes parallel state load-bearing).
- **A parent drawing over a child-filled area uses `paintOverChildren()`, not `paint()`.** JUCE runs a
  parent's `paint()` before its children, so chrome drawn there is covered by any child occupying the
  same space. **A screenshot baseline will not usefully report this** — a hidden label and a drawn one
  move the diff by about the same amount — so it has to be got right by reasoning about paint order.

**Do the split as its own change, verified by an unchanged screenshot baseline.** A pure structural
move must come back pixel-identical; folded into the change that motivated it, a shifted baseline could
be either, and telling them apart means bisecting.

### Section folders — flat per-tab `src/` layout (SEP8, implemented 2026-08-08)

**`src/` gains one flat folder per tab: `Generate/`, `Mix/`, `Effects/`, `Modulation/`** — siblings of the
shared `Core/`, `Graphics/` and `Tests/`. `Generate/` holds **one subfolder per oscillator type**
(`Generate/Overtone/` today). A section folder owns its own components, its engine, and its
section-specific configs.

- **The carvable-vs-shared distinction lives in the compile-time section manifest, not in the tree.**
  `Modulation/` sits beside the three sections and looks exactly like one, but it is shared infrastructure
  present in every plugin target and is never carved out alone. **Do not infer separability from the folder
  layout** — the tree is organizational only.
- **Folders are created when their section is built, not up front.** `Mix/`, `Effects/` and `Modulation/`
  deliberately do **not** exist yet (developer's call, 2026-08-08): an empty `.gitkeep` folder is inert
  scaffolding that `file(GLOB_RECURSE)` ignores anyway, and an empty `Mix/` reads as work-in-progress
  rather than as intent. The convention is recorded here instead, which is where a future session looks.
- **Why it was done at cleanup time rather than when section #2 arrives:** with only one section in
  existence the move is a rename plus an include-path fix, not a refactor — so the mixer and effects
  sections are *born* into the right shape instead of being migrated into it later. This is the
  prepare-don't-build principle: the seam is cut while it is free.
- **The formal C++ `Section` interface is deliberately NOT part of this** (SEP7). Designed against the one
  section that exists, it would almost certainly be the wrong shape; it gets extracted from two real
  examples when section #2 is built. The folder convention is organizational groundwork only — **no runtime
  behavior changes, no base class, no registry.**

- **An assignment is removed from the parameter popup's modulator row, and from nowhere else
  (settled 2026-09-13).** No gesture on a control removes one: the armed drag creates and adjusts,
  Shift+drag only adjusts, and neither ever deletes. **A depth of exactly zero is a state, not a
  removal** — a modulator dragged to zero stays assigned, keeps its row, and is one drag from
  audible again. *Why:* removal is the only irreversible action in the whole gesture set, and a
  mistimed modifier must not be able to reach it. *Rejected: a depth that reaches zero removing
  itself* — it makes the one destructive action a side effect of an ordinary drag, and it makes
  "off" unreachable without deleting.

- **A modulator card's interior uses the shared card colour and its outline carries its type accent
  (settled 2026-09-13).** Each modulator type owns one `ModulatorAccent_*` role, and every surface
  that identifies that type points at the same key rather than holding a matching copy — the card's
  outline today, an assignment's chip once the assignment UI exists. *Rejected: giving the card's own
  config an accent colour field* — the card would then hold one copy and the chip another, which is
  the drift the shared key exists to prevent.
  - **The anchor envelope's chrome sharing is scoped to its own card and is a different thing.**
    `AhdsrComponent` borrows the modulation panel's colour roles outright because it cannot be
    deleted or reordered and has to read as part of the frame. That is a protection cue, not a style
    choice, and a card that *can* be reached and edited like any other must not borrow it — doing so
    would say something untrue about what the card is.

---

## Usability & design practices

How the interface should behave, so interactions stay consistent as the plugin grows. Some of these describe systems that don't exist yet — treat them as the agreed direction to build toward.

- **User-facing display text is independent of code identifiers (settled 2026-08-19).** A label the user reads is written for a reader, not derived from the class, enum, folder or parameter ID behind it — and neither constrains the other. The case that settled it: the oscillator panel header rendered `"OvertoneGenerator"`, the class name, where the label wanted is **"Overtone Generator"** — two words, because that is how it should read on screen. So a code rename never obliges a UI rename and vice versa; when they happen to match it is convenience, not a rule. **Practical consequence:** changing display text is a UI decision that needs a ruling, which is why a mechanical folder/class rename must leave display strings alone rather than sweeping them along with it. **Applied 2026-08-20:** the oscillator panel header now reads "Overtone Generator" where it read "OvertoneGenerator" — the class is still `OvertoneGenerator`, and neither constrains the other.

- **Adopt the industry-standard common language where it exists (§1).** Where synths already share an established convention — mono/legato/glide behaviour, chord-capable defaults, standard MIDI mappings, common modifier keys, user files in the Documents folder — follow it rather than reinventing it. Producers already own that vocabulary, so matching it lowers the learning curve and spends the plugin's originality budget on *workflow*, which is the actual differentiator. A deviation needs a stated reason; matching does not.
- **User testing is the ultimate arbiter — over this file too (§1).** Where empirical evidence and a priori design disagree, the evidence wins, and no decision is too established to revisit. This is why control placement is *factors to weigh, not a formula*, and it is how a **LOCKED** marker in `docs/plugin-vision.md` should be read: settled enough to build against, revisable by evidence — not permanent. Recording a convention here is therefore not a claim that it survived testing; most have not been tested yet.
- **The padlock is a state-preservation tool, not a randomization tool (§5).** The always-visible lock icon introduced for randomization generalizes to **"preserve this state across a mutating operation"** — one icon, one concept, multiple triggers: *randomize* today, *preset-load* planned. Design it that way from the start rather than as a randomization-only affordance, and manual-document it as the ordinary way to hold some parameters steady while changing others. An oscillator's shared lane components (tuning, output/routing) benefit most, since they already persist across a type swap — but that persistence is *inherent*, a different thing from the lock.

- **Typed parameter input — one plugin-wide system, not a per-module feature (settled 2026-08-23).**
  Clicking a parameter lets the user **type a value**: a time-based entry (`250`, `250ms`) is used as
  written, and a **musical timing** (`1/8`, `1/4T`) is converted for them. It is specified here rather
  than inside any one module because it is the general answer to "let me enter this precisely", and it
  is what delivers tempo-sync everywhere at once. *Why it matters as a convention:* it decides that
  individual modules **do not grow their own sync toggles**. The case that settled it was the anchor
  AHDSR — `plugin-vision.md` §22.6 asks that envelope for "note-length input for timing", and rather
  than build a note-length mode into the envelope, the developer scoped it out so the envelope ships
  with plain millisecond times and inherits sync when this system lands. *Rejected:* a per-module
  sync toggle, which would have meant re-solving note-length parsing in every module that wanted it.
  Not built yet.

- **The padlock stays reserved for state preservation — a fit/zoom control needs its own icon
  (settled 2026-08-23).** A direct corollary of the padlock bullet above: one icon, one concept. The
  case that surfaced it was the AHDSR graph's fit-to-view control, which was initially described as a
  "lock" — giving one symbol two unrelated meanings on the same interface. It gets a distinct
  frame/fit glyph instead. Generalise: before reusing an established icon for a new behaviour, check
  whether the *concept* carries over, not just whether the metaphor sounds right.

**Modifier keys — consistent meaning across every control.** Where a control can sensibly support it:
- **Ctrl → finer control** of the current action: slower/higher-resolution dragging, and bypassing value snapping (e.g. the harmonic volume sliders' 0.5 standard-series snap). Always read **live** (`ModifierKeys::getCurrentModifiersRealtime()`), so it engages/disengages mid-gesture, never only at gesture start. The target of the refinement **need not be a parameter** — Ctrl can equally refine a non-parameter gesture (a zoom or pan on a canvas, say); it means "finer control of whatever this drag does," not specifically "finer parameter adjustment." (Confirmed 2026-07-23. **The two components were named the wrong way round here until 2026-08-23** — corrected against the code, which has said the opposite for some time: `TextLabelDraggableComponent` and `KnobComponent` read live via `getCurrentModifiersRealtime()` and are the working reference implementations; **both box sliders read `e.mods`**, the event's own snapshot, so Ctrl pressed part-way through a box-slider drag does not take effect until the pointer next moves. `TextLabelDraggableComponent`'s mirrored doc had recorded the truth since 2026-08-08 and this entry was never reconciled with it. Bringing the box sliders into line is unscheduled work, not a settled decision to leave them.)
- **Alt → alternative tool / alternate action** for the control (e.g. marquee-select = Alt-drag on a canvas).
  - Alt+left-click on a cable deletes it, since Alt is the alternative action (settled 2026-10-17).
- **Shift → modulation-related** interactions. **Settled 2026-09-13, closing the TBD:** Shift+drag on a parameter control **adjusts the focused modulator's own entry on that control, and does nothing when it has none** — so Shift never creates an assignment and never removes one. Creating is the armed drag's job and removing is the per-parameter popup's, which is what makes the gesture safe to try: the worst a Shift drag can do on the wrong control is nothing. It still CONSUMES the gesture when there is nothing to adjust, rather than falling through to a value drag — a modifier that silently moved the value whenever the focused modulator happened to be absent would be the worst of both. *Rejected: Shift+drag creating an assignment* — it would need a modulator picked some other way first, which is the arming step, and two ways to create one is two ways to create the wrong one.
  - **Alt keeps BOTH its meanings, and the surfaces are what separate them (settled 2026-09-13).** Inside a curve editor Alt inverts the snap toggle for as long as it is held; on a parameter control Alt held during an assign or adjust drag makes that assignment **bipolar**. This is the same reasoning the Shift+wheel entry below already uses — the gestures and the surfaces differ, so neither meaning is reachable where the other applies — and it is why the general "Alt → alternative action" rule above is a direction rather than one behaviour.
  - **A bipolar modulation source is read as -0.5 .. +0.5 (settled 2026-09-23).** Full depth then fills the target's whole range in either polarity, where a -1 .. +1 reading spanned 2 against a unipolar assignment's 1 and made a bipolar depth of one half already cover everything. **An on-control overlay draws a bipolar band centred on the base** rather than starting at it, for the same reason: that is where the value actually goes, and a band starting at the base claimed a unipolar excursion under a bipolar assignment. *Rejected: leaving the span at 2 and halving the depth at the assignment site* — the depth is what the user dialled in and what the popup shows, so the two would have had to disagree.
  - **Scoped to controls, not to canvases: Shift+wheel on a pannable surface is horizontal scroll** (settled 2026-08-23 by the envelope graph, which gave up the wheel on 2026-10-31 for its scrollbar's zoom handles). Shift+wheel is an OS-wide horizontal-scroll gesture that users arrive already knowing, and spending it on a modulation meaning would mean teaching them out of a reflex. This does not collide with the reservation above for the same reason Ctrl+click and Ctrl+drag do not collide with each other — **the surfaces and the gestures differ**, and the modulation meaning is for Shift on a *parameter control*. Read live via `getCurrentModifiersRealtime()`, like Ctrl. The reserved meaning stopped being TBD on 2026-09-13, and this scoping survived it unchanged.
- **A widget that shows one parameter binds it directly, rather than taking a plain value and leaving the owner to wire it** (settled 2026-08-23, when `KnobComponent` joined `TextLabelDraggableComponent` in doing it). The widget takes a `juce::RangedAudioParameter&`, and owns the normalised conversion, the host `beginChangeGesture`/`endChangeGesture` pair, and a listener on the parameter so it follows presets, automation and any other control bound to the same parameter. Rationale: a hand-wired binding **appears to work** — it responds to the user's own drags — and only fails when something *else* moves the parameter, which is the failure mode least likely to be noticed while building the widget. Binding once inside the widget also means an owner placing five of them writes no wiring at all.
  - **The two box sliders deliberately do not follow this**, and that is an artefact rather than a decision: they predate the pattern, fix a `0..1` range on their inherited `juce::Slider` and leave the owner to connect it. Converting them was explicitly declined as out of scope when the rule was settled, so the inconsistency is known and unscheduled — not an oversight to re-report.
  - **Deriving `juce::Slider` and binding a parameter means the inherited value must be left inert.** `KnobComponent` never reads or writes it, and its `mouseDrag()` deliberately does not chain to `juce::Slider::mouseDrag`, since that call is the only thing that would move it. Keeping both in sync was rejected outright: two copies of one number is the exact failure the binding exists to prevent. The visible cost is that inherited behaviour depending on that value silently does nothing — the mouse wheel, in `KnobComponent`'s case.
- **View state stores the musical quantity, not its pixel consequence (settled 2026-08-23, by the envelope graph's zoom).** A component's view scale is held as **how much of the domain is visible** — `visibleMs`, a time span — and the pixel scale is derived as `visibleMs / widthPx` wherever it is needed. Storing the derived form instead (a millisecond-per-pixel) is the trap: it depends on the widget's width, so the same stored number silently means a different picture the moment the component is resized, with nothing to report the change. Same principle as authoring a range's skew as its midpoint value rather than as a skew factor — state the fact, derive the arithmetic.
  - **A view mode whose default derives itself on every repaint is not a mode, it is auto-fit wearing the mode's name.** The graph's "absolute" mode was supposed to draw durations at true relative size, but with no zoom yet pinned it recomputed a scale each paint so the envelope exactly filled the width — which made four 0.1 ms stages *fill the graph*, the precise opposite of the mode's purpose. **An authored default is what makes a scale mean anything**; a derived one silently normalises away the very quantity the view exists to show.
- **A protection cue is implemented by *sharing* a colour role, never by copying its value** (settled 2026-08-23, by the anchor AHDSR card). Where one element must permanently read as part of another's chrome — because it is fixed in place and must not look removable — it shares that owner's `StateColorType` keys outright rather than declaring its own that happen to hold the same colours. This is the case `ConfigKeys.h` rule 7 exists for: two entries holding matching colours would break the cue **silently** the first time either was re-skinned, and nothing would report it. The anchor envelope card shares `ModulationPanel_*` and `ModulationHeader_*` for exactly this reason.
- **A container whose contents are fixed-size gets a fixed size too, and the window's minimum is then derived from it rather than authored (settled 2026-08-23, by the modulator dock).** The developer's reason is about what it prevents rather than what it tidies: *"make the modulation panel have a fixed height... this means we will not have to worry about resizing issues with the modulators later."* Modulator cards are already fixed size, so fixing the container means the two never have to negotiate — a whole class of future problem removed. Two consequences are part of the rule, not side effects:
  - **The fixed region is taken off the layout first, and the flexible region takes the whole remainder.** `bounds.removeFromBottom(modulatorPanelHeight)` before laying anything else out is what makes the dock genuinely incompressible; deriving both regions from one split leaves the fixed one able to be squeezed.
  - **The minimum window size stops being a free choice.** With the dock and the tab row both incompressible, `minHeight` is arithmetic — `headerHeight + modulatorPanelHeight + minTabAreaHeight` — and is written that way rather than as a literal, since an authored minimum silently stops holding the moment the fixed region's height changes. Accepting a larger minimum window (350 → 528 here) is the price of the guarantee, and is the developer's call to make explicitly rather than something to work around.
- **Layout arithmetic that only `PluginEditor` performs needs its own unit test, because nothing else touches it (settled 2026-08-23).** Every screenshot entry renders **one component in isolation**, so the editor's own region maths is exercised by no test at all — and it was wrong for as long as it existed: one number was computed as a *height* and then used as an absolute *Y* without adding the tab row's height, overlapping two panels by 26 px and leaving a 30 px dead strip at the bottom of the window. It rendered without complaint the whole time. **The generalisable half:** centralising a value into `Constants.h` stops it being *duplicated* but does nothing about it being *misused*, so a shared constant is not a substitute for a test. The guard that works is an assertion over the *authored numbers themselves* — that the regions tile their container exactly, and that a fixed container is large enough for the stack it holds — which is decidable from constants and configs alone, with no component, processor or message thread involved. `ModulatorDockLayoutTests` is the worked example.
- **`layoutRow()` is used even for a single child, and even where `setBounds()` would be shorter.** It is the one point at which the editor-wide downscale step is applied, so a component positioning a child by hand silently opts that child out of `GlobalScaleManager` — no error, no test failure, just a child that stops scaling with everything around it. A one-element vector looks redundant and is not.
  - **To centre a fixed-size child, flip the direction rather than reaching for `setBounds()`.** `layoutRow()` aligns a fixed child on the **cross** axis only, so a `row` centres vertically and leaves the child pinned to the left. Passing `Direction::column` makes the horizontal axis the cross axis, which is usually the one that needed centring.
- **The padlock icon means state preservation, and nothing else** (reaffirmed 2026-08-23 when the envelope graph needed a fit-to-view control). One icon, one concept: "preserve this state across a mutating operation" — randomization locks today, preset-load locks planned. A fit-to-view or zoom-to-frame control is a *different* concept and takes a different glyph (Phosphor `frame-corners`), because reusing the padlock would give one symbol two unrelated meanings on the same interface.
  - **A button that performs an action carries one glyph, permanently; only a button that reports a state swaps glyphs** (settled 2026-08-23, when the envelope graph's fit *toggle* became a fit *action*). While it was a toggle it swapped between `frame-corners` and `corners-out`, each naming what the next click would do — correct for a toggle, because the glyph is the readout of which mode you are in. An action has one meaning and no state to report, so a second glyph would be showing something that is never true. **The corollary that matters:** the shared `ButtonIconComponent::setIcon()` added for that swap was **removed** in the same change rather than left behind, because an unused public setter on a shared component invites use that nothing exercises.
  - **Phosphor codepoints must be verified, never guessed.** Glyphs are addressed by private-use-area codepoint, so a wrong one renders a *different icon* rather than failing — no compiler error, no test failure. `res/Fonts/Icon.otf` carries no glyph names (its `post` table is version 3.0), so the font alone cannot identify them. Check a new codepoint against the upstream `@phosphor-icons/web` mapping *and* confirm the codepoints already in the codebase match that same source, which is what proves the source describes this font file.
- **Ctrl+click (a click, not a drag) → toggle multi-select** on canvas-style surfaces. This coexists with Ctrl-as-finer-control (a *drag* modifier) because the gestures differ; don't treat them as a conflict.

**Keyboard navigation — recurring patterns (now anchored by the LOCKED §10 model).** Surfaced repeatedly across the effects-patcher and mixer-matrix grilling and since settled as the plugin-wide keyboard-navigation grammar in `plugin-vision.md` §10 (Accessibility); generalize these into that model when the system is built, rather than reinventing them per surface:
- **Inward/outward hierarchical nav.** Select an *outer* element (a matrix cell, a patcher node/effect), then move **inward** to adjust its value/mode or enter its popup, and **outward** to return to element-level navigation. The mixer-matrix cells, the patcher node-select mode, and the node-popup arrow-enter/exit all share this shape. (In §10 this is the Page Up/Page Down = outward/inward, arrows = within-level grammar.)
- **Auto-pan/zoom to the target.** On a zoomable/pannable surface, selecting an element automatically pans/zooms the canvas to keep it visible — this is what satisfies §10's "every node keyboard-targetable regardless of zoom."
- **Auto-focused popup.** A popup opened by a keyboard action grabs keyboard focus automatically (the effects-patcher popups, the scale "Set all" popup, modulation popups all do this); the recurring shape is worth a shared helper.

### Keyboard navigation (settled 2026-10-04)

The §10 grammar's open sub-decisions, settled in one grilling session; the plan set `docs/plans/2026-10-04_nav-*` builds them.

- The grammar reaches the whole editor: tab row, preset browser, generator, dock, keyboard strip, menus, popups and floating windows.
- The root level is four regions: plugin header, tab content, modulation dock, keyboard strip.
- A level is a bordered panel or card, and the groups inside one are flattened into it.
- Arrows pick the nearest element on screen in the pressed direction, and do nothing when there is none, so they never leave the level.
- Page Down into a level selects the child last selected there, else the first in declared order.
- Tab and Shift+Tab walk the level in declared order and stop at its ends.
- A button is a leaf that Enter or Space presses and that is never stepped into; Alt+Enter performs a component's right-click action.
- One arrow press moves a continuous value as far as two pixels of that control's own drag, Ctrl four times finer; a whole-interval value moves exactly one interval.
- Shift+arrow while adjusting moves a modulation depth exactly as a Shift or armed drag does.
- An open menu is a level: arrows move the highlight, Page Down or Enter opens a folder, Page Up leaves one and closes the menu at the top, Escape closes it.
- A graph's handles and points are stops that arrows move in X and Y while adjusting; bending and adding or deleting points stay mouse-only.
- The keyboard strip's piano keys are not navigable; the QWERTY toggle plays notes.
- One overlay draws the ring: `Color_1` while navigating, the dark-blue `Color_2` and thicker while adjusting, so the two modes differ by colour and shape.
- Keyboard navigation is a mode the preset menu's checkbox switches, off by default and remembered per host type; while on, the ring always shows and a press lands in adjust mode on an adjustable stop.
- Selection is real keyboard focus, and the editor hands navigation only keys the focused component declined.
- Every navigable component carries a screen-reader handler for its kind.
- The global menu's Manual entry opens the full manual, whose Keyboard Navigation chapter holds the key list.
- A root region's ring is drawn inside it, because the regions reach the window's edge.
- Navigation scrolls a viewport to centre the selection, clamped to the content, and no viewport consumes a key.
- While a modulator is armed, plain arrows in adjust mode move its depth, as an armed drag does.
- In navigation mode a parameter popup opens as a level, its value field waiting for Enter, and closing it returns the selection to its control.
- The effects canvas adds Ctrl+N (add effect), Ctrl+L (node select, then arm a cable), Ctrl+E (open the effect's window) and Delete; Escape leaves node select or drops an armed cable (settled 2026-10-16).

**Manual & preset system (planned — settled via grilling 2026-07-18; supersedes the earlier per-header design).** Headers gain a **preset browser** and a **menu button** — and *no* standalone manual or randomize buttons (both fold into the menu). Details:
- **Presets** are scoped to the component the header belongs to (e.g. the `OvertoneComponent`), capturing values for all that component's relevant child parameters/components — local to the component, not global. (Unchanged.)
- **Manual mode is a single GLOBAL toggle** — a latching button beside the global header's menu button, plus F1 — never a per-component-header button: it arms a **read-only** exploration mode plugin-wide, where clicking or keyboard-selecting any control surfaces its manual tooltip instead of changing its value. Exit the mode to operate normally.
- **Manual access and randomize are entries in the preset-browser's menu button**: a *component's* menu opens *its* manual chapter and its randomization modes; the *global* menu opens the full manual and global randomization.
- **A preset browser carries a manual button right of its menu button (revised 2026-10-05):** in the global header it is the latching manual-mode toggle, in the Overtone Generator and Modulation headers it opens the viewer scoped to that segment, because the menu entry alone was too hard to find. The manual ships as an **in-plugin Markdown viewer plus a generated PDF** (both, single-sourced from `res/manual/**` `.md`).
- **Three-tier expertise (Beginner / Advanced / Expert)** is a machine-global preference driving both the tooltip and the full manual; each level shows **its own band plus every band below it**, because each band is written as an expansion of the previous one (revised 2026-10-04 from exclusive bands). One authored per-target entry serves both surfaces (single source, two presentations).
- **The manual system's implementation design is settled in `docs/plugin-vision.md` §9 "Implementation design" (2026-10-04)**: explicit anchors, heading-based `.md` format, `contents.md` order, own subset renderer, header toggle + F1, outlined documented elements, chrome stays live, fixed scrolling tooltip, detachable viewer, live-tree coverage test.
- **Manual file format:** a file opens with one `# Title {#anchor}` chapter heading holding its overview, each `## Name {#anchor}` opens an entry, `### Beginner` / `### Advanced` / `### Expert` open its bands in that order, and `res/manual/contents.md` orders the chapters as a nested bullet list.
- Manual mode is one overlay above the floating layer and below the navigation ring; chrome is marked with `ManualAnchor::markChrome` and passes clicks through.
- Manual entries are written Beginner plain, Advanced later, Expert for sound design: every entry has all three bands, Beginner in one to three plain sentences, Advanced as the one-line placeholder until final authoring, and Expert explaining the code only where it shapes the sound and otherwise giving sound-design tips (revised 2026-10-05 from "Expert read from the code").
- Every new interactive element gets an anchor at construction; `ManualCoverageTests` fails until it does.
- **Monotonic coverage rule:** the set of *documented elements* must be non-decreasing with expertise level — every element covered at a lower level is covered at all higher ones, and the constants system is Expert-only. So no beginner is shown a constants control and no expert finds an obvious parameter undocumented; content per element still differs by level.
- **Menu capabilities this needs** (shared with the effects add-menu and scale broadcast): a `MenuItemComponent` "don't close on select" flag (rapid re-fire of a randomize/broadcast mode; toggle manual mode in place), the not-yet-built `MenuFolderComponent` for nested submenus, and (later) menu items hosting arbitrary child components (e.g. a Vary-amount slider).

**Configurable constants (planned — `TODO.txt`).** Values currently hard-coded as constants should become user-adjustable without recompiling, via a config file and/or an in-plugin menu: edit live in the plugin while debugging, then export a `.json` that ships with the release.

**Logging (planned — `TODO.txt`).** A logging system tracks plugin activity and errors to aid debugging, especially inside a DAW. A small in-plugin window displays the log output and may double as a command input (e.g. for setting the configurable constants above).

### One header look (settled 2026-10-17)

- Every component header is 20 px.
- Its buttons are squares at the header's height, flush, square, with a 1 px outline that continues the header's own 1 px lines, each under its own key.
- A header-hosted preset browser fills the strip with no margin.
- The main window's preset browser keeps its own look.
- The main window's preset browser and manual-mode toggle keep their rounding.

### Modulation display colours (settled 2026-10-17)

- Every knob's value arc is grey, so the accent always means modulation.
- The focused modulator's band draws in its accent at 75 % (raised from 50 % on 2026-10-18).
- The live modulated position draws in white.
- A modulated button's outline is white while the modulation turns it on and accent at 75 % while it is off.

### Labels are Title Case (settled 2026-09-06)

Every user-facing label is Title Case, and all-caps is reserved for tokens that are written uppercase in the world outside the plugin: note names (`C`, `F#`, `Bb`), unit symbols (`Hz`, `dB`, `ms`, `ct`, `%`) and acronyms (`LFO`, `MIDI`, `AHDSR`, `FFT`).

The exception is a property of the **token**, not of the widget it sits on, so a tab button, a latching toggle and a descriptor label all follow the same rule.

*Rejected — tab buttons stay all-caps as navigation chrome:* it makes "is this navigation?" a judgment call every time a button is added, and turns a token-level exception into a category-level one.

*Rejected — tabs and toggles both stay all-caps:* three registers to keep straight, re-decided per widget, and moving the insert target toggles into the header would have made `V P R` a fourth case.

Changing the case never licenses changing the word: `RANDOM` became `Random` and not `Randomize`, because the abbreviation was chosen on width grounds and `drawText` clips with an ellipsis rather than shrinking.

---

### A descriptor label uses Text_main (settled 2026-10-04)

A label naming a control uses Text_main, the colour the tuning and scale labels set, because the developer wants every descriptor label to read alike.

### A latching toggle names its state, and its label names its subject (settled 2026-09-30)

A latching toggle whose two states are not obvious from its styling alone reads "On"/"Off" in its own text, and the label above it says what it controls.

### Note names put middle C at C3 (settled 2026-10-03)

MIDI note 60 is named C3, the Ableton convention the developer likes, so C0 is MIDI 24; every displayed note name follows it.

## Parameter, modulation & serialization architecture (planned — agreed direction to build toward)

Cross-cutting principles settled across the 2026-07-18 vision-upgrade grilling (effects patcher §4.3, mixer §6.2, scale §8, randomization §11, section separability §17). None is binding on code today (the systems aren't built yet), but they're the agreed direction and constrain those systems when they're built — recorded here so they aren't lost in the plan's grilling records. Fuller rationale lives in `docs/plugin-vision.md` and `docs/plans/2026-07-17_codebase-cleanup.md`.

- **Two parameter tiers — automatable+modulatable vs. modulatable-only.** *Continuous, bounded* controls (effect params, per-cable gains, mixer-matrix depths) become real APVTS params: DAW-automatable **and** modulatable. *Discrete/structural or boolean* state (bypass, mute, solo, matrix FM/PM/AM/RM mode, key/scale/mode, randomization locks) is **modulatable-only internal domain state with no APVTS slot** — macros give indirect automation later. Rationale: keeps the tight §16 pre-allocated budget for real sound params, and booleans need threshold/gate semantics when modulated. **Consequence:** the modulation router must be able to target internal domain state, not only APVTS params.
- **Authoritative domain model; JUCE structures are derived render targets.** The plugin's own data model is the single source of truth; anything built from it (e.g. the effects `juce::AudioProcessorGraph`) is reconciled *from* the model and never becomes the authority. All UI/keyboard queries and serialization run on the model. First applies to the effects-patcher engine.
- **Preset version-gating (the section-partitioned tree was scrapped 2026-10-23; a preset stays the APVTS tree plus the domain-state node).** Presets are **not** retroactively version-compatible: each carries a version stamp and loading a *newer*-than-current preset is blocked outright — the accepted trade for freely tweaking structural maximum-constants between versions.
- **Format follows the consumer (§12).** A file's format is chosen by *who reads and writes it*, which is why presets (machine-persisted → JUCE-native XML, packed to binary) and skins (human-authored → JSON) differ — that difference is the principle working, **not an inconsistency to reconcile**. Test fixtures straddle deliberately: preset *data*, but plain-text XML so a developer can hand-author and git-diff them. Apply the same question to any new file type before picking its format.
- **Preset hierarchy — three nested scopes, each a valid preset (§11).** Component ⊂ section ⊂ global: a **component** preset (oscillator, effect, modulator) is self-contained and portable into any matching slot; a **section** preset (Generate/Mix/Effects) recovers the relational data a component preset must drop, and doubles as a standalone section-plugin's *global* preset — free, given the byte-identical guarantee in the separability rules; a **global** preset is the whole plugin state and the graceful default. Bigger presets do **not** embed smaller preset files — the section-partitioned tree is simply structured so components are **extractable**, which is what lets factory content be authored once as globals and flow downward automatically.
- **Constant-driven dynamic UI.** Structural counts (output buses, oscillator/effect/modulator slots) come from single `Constants.h` values (extends "One source of truth for shared limits/constants" above), and the interfaces that depend on them — the mixer matrix, output mixer, patcher Audio-In effects — must **rebuild automatically when the constant changes**, never hardcode the count. Built this way now so those maximums stay tweakable across versions.
- **Undo spans domain state, one global stack.** A single plugin-wide undo/redo stack (global-header buttons) covers *both* APVTS params and non-APVTS domain state in one transaction boundary — any domain-state-touching op (randomize, routing edits, scale broadcast) must coordinate with APVTS's `UndoManager` so undo can't half-revert and desync the authoritative model. Design the undo architecture around this.
- **Modulator type-color identity.** Each modulator *type* has a visual identity — an outline color plus a slightly-dimmed background tint — applied **everywhere that modulator is referenced** (the compact modulator bar, the wide device cards, the on-control modulation arc, the unified per-parameter popup, the Mod-Matrix strips), so one glance identifies the *kind* of modulator across every surface. Plugin-wide; flagged as possibly extending to oscillator/effect types later. See `docs/plugin-vision.md` §4.5/§6.1 (Interface I10).
- **An effect instance lives in a fixed slot (settled 2026-10-16)** — each type owns a contiguous slot run, one slot per parameter set, so a slot is an identity and never a position.
- **Effect parameter IDs are `{type}{set}_{key}`, and cable gains `{type}{set}_{in|out}{node}_c{cable}`, all 1-based and frozen (settled 2026-10-16).**
- **The processor renders in modulation-chunk sub-blocks (settled 2026-10-16)** — anything reading modulated values per block must sit inside that loop, or a render starts depending on the host buffer size.

### Preset storage today — normalized APVTS, and presets may break between builds (settled 2026-08-19)

Unlike the planned items above, this one **is in force now**, and it is an **accepted trade-off rather
than an open question or a defect**.

- **What is stored.** `PresetSerializer` saves the **raw normalized APVTS ValueTree**. Its plain-text
  flavour exists so null-test fixtures are git-diffable by hand — that is a *different* sense of
  "readable" from human-readable domain values, and the two are easy to conflate.
- **What it costs, accepted knowingly.** A parameter's **range** change invalidates existing presets,
  because a stored `0.5` means whatever the current range says it means. **Presets may therefore break
  across plugin builds, and during early development that is fine** — ranges are still moving, and
  freezing them to protect presets nobody has authored yet would be the more expensive mistake.
- **The superseded alternative.** The 2025 four-layer value-domain contract specified presets storing
  **human-readable domain values**, precisely so a later range change would *not* break them. It was
  dropped during the null-testing work in favour of the standard JUCE import path, "to make everything
  easier". That was a deliberate simplification, and 2026-08-19 confirms it stands rather than being a
  drift to reverse.
- **Recorded future direction, not scheduled work.** A **version number / version tracker in the preset
  format** would let a range change be rectified retroactively — read an old preset, know which ranges
  it was written against, migrate it. Note this is a *different* mechanism from the version-gating
  bullet above: that one **blocks** a newer-than-current preset, this one would **repair** an older one.
  Neither is built.

### Every preset is stamped (settled 2026-10-23)

- Every preset file and every host session carries `presetFormat`, `pluginVersion`, `pluginVersionCode`, `presetKind` and `presetComponent` properties on its root, because the developer wants old presets parseable later.
- A preset whose format or plugin version code is newer than the running build is refused and logged, never attempted.
- A component preset is the same tree shape as a global one, holding only what its component owns.
- Every preset browser is driven by a `PresetBrowserBinding` over a `PresetController`.

### A per-oscillator scalar may be applied to the summed output — only while it is unmodulated (settled 2026-08-27)

**In force now.** A value that is one scalar for every voice — an oscillator's output level, its mute,
its polarity — may be applied to the **summed** output after the voice loop rather than inside it.
`Σ(voice_i × env_i) × k` equals `Σ(voice_i × env_i × k)` exactly, so the result is identical and the
cost is one multiply per sample instead of one per voice per sample.

**The equivalence has a stated expiry, and it is the part that matters.** It holds only while the
scalar is *static across voices*. The moment the modulation router can target one — which is the whole
point of the modulation substrate being born-in — a modulated value becomes per-voice, and applying one
voice's value to every voice's sum is simply wrong. **Any code taking this shortcut must say so at the
site**, naming the condition that ends it, so the multiply that has to move is findable rather than
being rediscovered as a bug. `OvertoneEngine::renderSegment()` is the reference case.

The corollary is that this is a **licence to optimise, not a licence to assume**: a scalar that is
already modulatable, or that is per-voice for any other reason, does not qualify and belongs inside the
loop from the start.

**The expiry arrived on 2026-09-13, for output level.** `Osc1_OutputVolume` became a modulation target,
so `OvertoneEngine::renderSegment()` moved its multiply inside the voice loop and reads the level per voice
— through a one-entry decibel cache per voice, since the conversion is a `std::pow` and the value moves
at most once per modulation chunk. **Mute and polarity did not move and are not expected to.** Both are
oscillator-level *gestures*: rhythmically gating the whole oscillator is the wanted effect, where gating
one note of a chord is not, so they stay on the sum and are read at
`ModulationRouter::voicelessIndex`. That is the shortcut's other half working as intended — a scalar
leaves it when it becomes per-voice, not when it becomes modulatable.

### Domain state — one write path, and a UI that polls (settled 2026-08-25, built 2026-08-26/27)

Also **in force now**, not planned direction. These two rules govern every value in the
modulatable-only tier — anything held by `DomainStateRegistry` rather than by the APVTS.

- **Every write goes through `DomainStateRegistry::set()`, and its storage is private so that stays
  true.** A second writer anywhere is a defect, not a shortcut. The point is not tidiness: a single
  choke point is what keeps undo a later **one-function** change instead of a search across every call
  site, and it is what gives a change exactly one place it can be observed from. A second writer
  silently costs both properties, and nothing exists that could detect it. Undo is deliberately not
  built today — the shape that permits it is. This holds **during a load too**: `readFrom()` restores
  by calling the class's own public `set()`/`setActiveCount()`/`resetToDefault()` rather than reaching
  storage directly, so the invariant has no exception on the day it was written down.
- **UI learns about a domain-state change by polling a version counter through `DomainStateWatcher`,
  never by a listener callback on the writing thread.** `MessageManager::callAsync` heap-allocates per
  call, so a listener that marshals to the message thread is a real-time violation per value per tick
  once the modulation router writes domain state from the audio thread. Polling moves that cost off the
  write path entirely — a writer bumps one atomic counter and is done — and coalesces a 512-value
  preset load into a single refresh. There is **one** poller, owned by the editor so it lives and dies
  with the window; a consumer that wants a slower rate raises its own rate divisor rather than the
  shared interval being lowered. Do not add a second timer for this, and do not add a listener list to
  the registry. See `docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`.

### A view derived from state recomputes on the watch tick, never in `paint()` (settled 2026-08-29)

**In force now**, established by `WaveformDisplayComponent` and written down because the next such view
— a meter, a scope, a spectrum — will hit every part of it.

- **The derivation belongs in the watch callback, and `paint()` only maps stored numbers into a box.**
  A `paint()` runs for reasons that have nothing to do with the data: a resize, an overlapping window,
  a neighbour repainting. Putting a 2048-point transform there would pay for all of them. Cache the
  derived result *and* anything expensive computed from it — the waveform display stores both the cycle
  and its peak, because the peak is a property of the data and the data only moves when the watcher says
  so.
- **One watch per entry the view depends on, not one for the view.** Two arrays are two version
  counters, and either moving alone makes the picture wrong. Both callbacks call the same refresh; the
  duplicate refresh when both move in one tick is harmless and cheaper than any coalescing.
- **Seed before registering the watches.** A watch never fires on registration — it takes the entry's
  current version as its start and reports the *next* change. Without an explicit seed, an editor
  reopened over an edited patch draws whatever the defaults are. This has now been the same bug twice,
  in the output module's toggles and here.
- **Say in the class block that the component never writes**, because every other state-bound component
  in the codebase does, and a reader will otherwise go looking for the write path. A control that only
  changes *how* the data is displayed does not break this — say that too.
- **Anything anchored to "what the defaults do" is computed from the declared defaults, never authored.**
  The waveform display's absolute scale is anchored so the default sawtooth exactly fills the view; it
  reconstructs `DomainStateConfigs`' declared defaults once at construction and takes that peak. An
  authored constant would be a second copy of a fact the defaults already own and would stop being true
  the day they change, with nothing to detect it. It is also **not a number worth trusting yourself to
  estimate**: the authored guess for this one was wrong by a factor of two, because it reasoned from the
  amplitude series and ignored the phases that exist to lower the crest factor.
- **Expose a setter for any display mode, even one only a menu drives.** A menu cannot open in a headless
  render — `MenuListComponent::showFor()` refuses an anchor with no parent — so a mode reachable only
  through its own chrome cannot be photographed, and a screenshot baseline is the only coverage a drawn
  view gets.

### A typed-input widget binds `EditableParameter`, never a JUCE parameter (settled 2026-08-28)

**In force now.** Two rules, both learned by moving 1,024 values between storage tiers without breaking
the popup that edits them.

- **A widget that can be typed into is written against `EditableParameter`, not against
  `juce::RangedAudioParameter`.** The interface names the ten value operations and the subscription a
  typed-entry surface actually uses; both storage tiers adapt to it, so **the widget branches on
  nothing** and works unchanged whether its value is a host parameter or bulk domain state. This is not
  a preference — the alternative was tried on paper and is dead: a faked
  `juce::AudioProcessorParameter` for domain state asserts inside JUCE, because
  `begin/endChangeGesture()` require the parameter to be attached to a processor. The gesture calls
  survive into the interface and **no-op** on the domain-state side; that is settled, not a gap.
- **A widget either owns its adapter or borrows one, and must take its popup down before that adapter
  goes.** `KnobComponent` owns one because it is handed a JUCE parameter;
  `TextLabelDraggableComponent` borrows one, because an owner binding the same value to several
  widgets would otherwise hold several adapters over it (settled 2026-09-13, chosen over adding a
  second constructor for the domain-state case, and over leaving the LFO's grid controls unbuilt).
  The sharp edge is not obvious — the popup lives in the `ParameterEditable`
  base, and **a base is destroyed *after* the derived class's members**, so an adapter held as a member
  would already be gone when the popup deregisters from it. An owning widget therefore calls
  `dismissParameterPopup()` at the top of its own destructor; an owner that hands *borrowed* adapters
  to child widgets (the harmonic bank, one per bar) declares the adapter arrays **before** the widget
  arrays, so reverse-declaration-order destruction takes the widgets and their popups down first. See
  `docs/human-documentation/src/Core/Parameters/EditableParameter.md`.

### A drawable curve is one shared type, and its axis meaning belongs to the section (settled 2026-09-13)

**In force now.** Two rules, learned when the LFO became the second thing in the plugin a user draws a
curve on.

- **A drawable curve is one `DrawableCurve` over a three-lane domain-state entry**, never a per-consumer
  implementation. Position, value and the bend leaving each point are the three lanes, and the type lives
  in `Core/Curve/` rather than under whichever section reached for it first. The reason is the one
  `EnvelopeCurve` and `WaveformReconstruction` already follow: the line an editor paints and the values
  the engine applies both come from `valueAt()`, so a second implementation would be a defect even if it
  were correct the day it was written. The type's storage and an entry's length are separate — an
  instance takes a **capacity** from its own entry, so a short entry's curve cannot grow past what it can
  be written back into.
- **An editor's axis meaning belongs to the section that owns it, never to the shared widget.**
  `CurveEditorComponent` sits in `Graphics/` and knows a curve, a plotting area and a set of gestures; a
  section whose axis means something supplies its reference lines by overriding two hooks. The rejected
  alternative was one editor that branched on which axis it was drawing, which would have put a
  generator's arithmetic inside `Graphics/` and made every future axis a third branch. The snap grid is
  the same rule from the other side: it divides an axis into **equal** steps, so a section whose axis is
  not evenly divisible — the remap's logarithmic harmonic axis — simply passes no grid.

### A modulator is added and removed only through ModulatorRoster (settled 2026-10-31)

`ModulatorRoster` is the one writer of the order entry, so its reset and assignment cleanup cannot be skipped.

### Modulation resolves at read, never by writing a value back (settled 2026-09-13, built the same day)

**In force now.** Two rules, both about where a modulated number is allowed to exist.

- **No parameter and no domain-state entry ever holds a modulated value.** The base stays exactly where
  the user put it, and a consumer that wants the modulated number asks `ModulationRouter` for it through
  a `ModulatedRead` it caches once. That is what makes a modulated control still show what was dialled
  in, what makes removing an assignment restore the sound with nothing to undo, and what stops a preset
  saving a modulated value as though a user had chosen it. *Rejected: writing the resolved value back
  into the parameter each block* — the value and the control then drift apart, and a host recording
  automation records the modulation as well as the gesture.
- **A discrete target is quantised on read, so a boolean is a two-step enum whose boundary sits at
  0.5.** A `Bool`, `Int` or `Enum` domain-state target has no meaning between its steps, so the router
  rounds the resolved value rather than leaving it to whatever the consumer's own cast does. Treating a
  boolean as its own case was rejected: it is the two-step instance of the general rule, and giving it
  its own branch is how the two acquire different boundaries.

Both sit on top of a third fact worth stating with them: **modulation advances on a fixed chunk grid
anchored to a render counter, not on the host's block.** A preset therefore renders bit-identically at
any buffer size, which is the only thing that makes a null-test baseline portable between hosts.

### The floating layer owns every floating window (settled 2026-09-05, built the same day)

**In force now.** Nothing but `FloatingLayerComponent` parents, positions or destroys a floating
window, and nothing keeps a pointer to one.

- **A window is opened through the layer, on behalf of an OWNER**, and the layer closes it when that
  owner is destroyed or stops being visible. A component that opened a window therefore has nothing
  to clean up — which matters because the openers here are rebuilt constantly: an insert slot
  reconstructs its whole face every time its occupant changes.
- **A caller holds an id, never a pointer.** Ids are never reused, so a stale one can only ever miss,
  and every method answers benignly for one. "Is my window still open?" is asked of the layer
  (`findWindowForOwner()`), never remembered — a remembered answer is wrong as soon as the user
  presses close.
- **A window's close button REQUESTS a close; the layer performs it, deferred.** Destroying a
  component from inside its own button's click — along with the trailing repaint the base class runs
  after the handler — is the shape of the plugin's only crash bug. `PanelComponent::close()` is
  specifically *not* what a floating window's X does, because it deletes the panel.
- **Geometry is session state.** A window's size and position are never written to a preset.
- **`setFloating(true)` is a header restyle and nothing more.** It does not detach a panel; there is
  no detach-in-place feature. Floating windows are content *hosted by* a `FloatingWindowComponent`.

### Detach lives in a floating window's title-bar menu (settled 2026-10-17)

- **Every floating window's title bar carries one menu holding Detach, and every detached OS window a strip menu holding Attach**, because it matches the menus the component headers already use. *Rejected:* the 2026-10-05 title-bar Detach button. When the content's title-bar accessory is a preset browser, Detach and Attach move into its menu instead, so an effect window shows one menu (developer, 2026-10-24).
- **A detached window stays open across tab switches** and closes only when its owner is destroyed or the editor closes, since seeing it while working elsewhere is the point of detaching. *Rejected:* closing it on a tab switch like a floating window.

### A parameter belongs to an identity, never to a position (settled 2026-09-05, built the same day)

**In force now**, for the harmonic insert chain and for anything reorderable that follows it.

Where a user can **reorder** things that own parameters, the parameters bind to the thing's
**identity**, and the order is separate state holding identities in sequence. They never bind to the
position.

- **The concrete shape.** `osc1_ins2_depthVol` names a parameter an *effect* owns — a **block**. The
  chain's order is a domain-state array of block indices, so element `p` says which block is
  processed at position `p`. Reordering permutes that array and writes **no parameter at all**.
- **What the rejected version costs.** Binding to positions is simpler and needs no order array. It
  also silently re-points every automation lane a producer wrote the first time anything is dragged:
  the lane still says "slot 2", and slot 2 now holds a different effect. This was the planning
  session's own assumption, corrected by the developer during the 2026-09-05 grilling session. **Do
  not "simplify" the indirection away** — it looks like pointless misdirection until you ask what a
  drag does to automation.
- **Blocks are pre-allocated, never allocated on placement.** A host fixes its parameter count at
  instantiation, so an unoccupied block still declares its parameters; the cost is an inert lane in
  the automation list. This is the fixed-grid case. `§4.3`'s patcher uses a **claimed pool** instead,
  because its canvas is unbounded — the rule above still holds there, only the allocation strategy
  changes.
- **Parameters carry their owner's index from the first release** (`osc1_…`) even while only one
  oscillator exists. Adding an oscillator later is *new* IDs; renaming existing ones breaks every
  saved automation lane pointing at them. Naming is frozen early, allocation is not.
- **The ordering array's permutation property is an invariant nothing enforces at the storage layer.**
  A duplicated identity processes one thing twice and silently drops another. Assert it in the suite
  that owns the reorder.
- **A per-instance value dies with the instance it describes.** Removing an effect resets every
  parameter that block owned, in the developer's words because *"the depth knobs are part of the
  effect, so they die with the now removed effect, otherwise we would have a depth of nothing being
  applied which makes no sense."* Preserving them for a later re-placement was the rejected option;
  the accepted cost is that there is no undo. This does not contradict a control that preserves a
  value across a toggle's off→on — there the thing owning the value is still present.

See `docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md`.

### A dynamic system's instances keep their parameter set by creation order (settled 2026-10-16)

- Every dynamic system (effects, and later oscillators and modulators) stores in the preset which parameter set each instance owns, so the Nth instance added binds to set N on every load.
- The developer's reason: a track carrying the plugin moved into another project must keep its automation driving the same devices.
- A deleted instance frees its set for the next instance of that type; nothing shifts to fill the gap, and a set is assigned lowest-free first.
- Each type has an instance cap, and each instance owns its type's own named parameters rather than a generic block, because the developer wants every effect parameter fully automatable.
- A discrete choice inside an instance (a mode, tonality or type) is set-and-forget domain state, neither automatable nor modulatable, because switching it live invites clicks and edge cases.

---

## Documentation folder structure & naming (`docs/`, `docs_old/`)

`docs/` holds only live, current documentation — anything superseded moves out via `git mv` to
`docs_old/`, which mirrors `docs/`'s own subfolder layout (`docs_old/plans/`, `docs_old/overviews/`,
`docs_old/clang-tidy-check/`) so a retired file lands in the same relative spot it left. This keeps
`docs/` trustworthy to read at face value: if it's there, it's current. See `CLAUDE.md`'s "Plan &
overview lifecycle" for exactly when a plan or overview makes that move.

- **Folder names use hyphens between words, never spaces** — `human-documentation/`, not
  `human documentation/`. **This reverses the previous rule** (spaces "read as a label rather than a
  slug, and visually distinguish a folder from a file at a glance"), which was overturned 2026-07-25:
  every link in `docs/human-documentation/` is now a **project-root-relative path** (below), so a link
  target necessarily *names its own containing folders* — and a raw space inside a markdown link
  destination terminates the destination in most parsers. The old scheme only appeared to work because
  file-relative targets climbed past the doc root without ever spelling it out; the moment the paths
  became root-relative, 463 of 693 targets broke at once. **Rejected alternative:** keep the spaces and
  percent-encode (`human%20documentation`) — it parses, but it makes every link visually noisy and any
  hand-written link that forgets the encoding fails *silently*, which is the exact invisible-failure
  mode this whole pass existed to remove. Renaming fixes it once, permanently.
  - **The last spaced folder, `docs/clang tidy check/`, was renamed to `docs/clang-tidy-check/` on
    2026-08-20.** It had survived the doc-root rename for one concrete reason: its path is hardcoded
    in `scripts/check_warnings.py` (twice), so renaming it was a code change that did not belong in a
    documentation pass. It was harmless only while the folder was empty and nothing linked into it —
    the first generated report that needed linking would have broken exactly as the doc tree's links
    did. No spaced folder remains under `docs/`.
- **File names use hyphens between words, all lowercase** — `plugin-vision.md`, `conventions.md`,
  and the free-form part of a dated filename (below). No spaces, no `PascalCase`, in a `docs/`
  filename.
- **Dated files** (one per planning/review session) follow `YYYY-MM-DD_short-hyphenated-name.md` —
  an underscore separates the date from the name, hyphens separate words within the name itself,
  e.g. `2026-07-04_state-color-config-refactor.md`.
- **Exception: `docs/human-documentation/`'s per-file docs mirror `src/`'s exact filenames**,
  including their `PascalCase` (`HeaderComponent.md`, not `header-component.md`) — the doc's name
  *is* the source file's name, by design (see `docs/human-documentation/_process.md`), so it
  follows the code-style casing rule instead of the lowercase-hyphenated rule above.

### Markdown links in docs (settled 2026-07-25)

- **Every link target is a path from the project root** — `docs/conventions.md`,
  `src/Core/Managers/ColorManager.h` — never file-relative (`../../conventions.md`) and never
  absolute (`/docs/...`).
- **Reason: Obsidian is the designated reader for this doc tree, and the project root doubles as the
  Obsidian vault root** (`.obsidian/` sits at the repo root, gitignored). Obsidian resolves a
  vault-root-relative path, so root-relative targets navigate correctly there. **Verified by the
  developer 2026-07-25.**
- **⚠ CLion's markdown preview does *not* resolve these links, and that is a known, accepted cost.**
  An earlier version of this section claimed root-relative paths were the form CLion navigates —
  **that was wrong**, and the developer disproved it by testing after the conversion. Neither form
  works there. He chose to read the tree in Obsidian instead. **The cost is real and worth stating:
  the `## Source files` chapter is least useful in the reader that works** — Obsidian navigates the
  doc-to-doc links well but cannot usefully open a `.h`/`.cpp`, while CLion could open source
  files and won't follow the links to them. **Do not "fix" the convention back toward CLion without
  a tested demonstration**; the last untested renderer assumption cost a full tree rewrite.
- **The rejected alternative was the previous convention**: a root-relative *label* over a
  file-relative *target*. It lost on a reason that has nothing to do with any renderer: the depth was
  hand-counted per doc (five `../` from `src/Core/Managers/`, six from
  `src/Graphics/Components/General/`), so copying a link between docs silently broke it — the
  mechanism behind the 22-broken-link incident of 2026-07-06, and behind an error in the template's
  own worked example that stood until 2026-07-25. Root-relative targets are identical from every doc,
  so copying one is the safe operation. That benefit stands regardless of which reader is used.
- **A path-shaped link label matches its target exactly.** `[`docs/conventions.md`](docs/conventions.md)`
  — backticked, full path, identical on both sides. Labels woven into prose (`see [`JsonFileLoader`](…)`)
  stay prose; only labels that *are* a path get normalized, since a stale `../../` label is as
  misleading as a stale target.
- **A path-existence check is necessary but not sufficient.** Resolve every `](target)` against the
  filesystem *case-exactly* — Windows is case-insensitive and will happily resolve a link that fails
  on GitHub — and separately assert no target contains a raw space. The 2026-07-25 pass found the
  tree "0 broken" on a plain existence check while the developer was looking at links that did not
  work; existence alone cannot see a renderer-level failure.

---

## Code style

- **Naming:** `camelCase` for members and locals, `PascalCase` for classes and files.
- **File header:** Projucer-style block comment with filename, date, and author on every `.h` and `.cpp`.
- **Separator:** `//==============================================================================` with a blank line above and below it, placed between the include block and the first declaration/definition in every file.
- **Comments:** see "Code comments" below — the full convention, settled 2026-07-26.
- **Managers:** Singletons accessed via `getInstance()` (`ColorManager`, `FontManager`, `ConfigFactory`). New singletons must follow the same pattern.
- **Spelling:** American English in all prose, identifiers, and comments (`color`, not `colour`; `behavior`, not `behaviour`) — matches `ColorManager`'s own naming. Exception: JUCE's own API (`juce::Colour`, `ColourGradient`, `Graphics::setColour`) keeps its native British spelling since it's a fixed external name, not ours to rename.

### Empty destructors (settled 2026-08-08)

**A leaf class does not declare an empty destructor — let the implicit one exist.** A polymorphic base
**keeps** its out-of-line `~Base() {}`. The split is deliberate, and the two halves have different reasons:

- **Leaves:** an empty `~Foo() {}` is pure noise. It costs nothing to remove — `JUCE_DECLARE_NON_COPYABLE*`
  already declares a deleted copy constructor, and *that* is what suppresses the implicit move operations,
  so the moves were gone long before the destructor was written. (This corrects an earlier belief that the
  destructor itself was the cost; it never was.)
- **Bases:** an out-of-line destructor definition anchors the vtable to one translation unit rather than
  emitting it in every one. That is a real code-size property, so bases are a **separate judgement** and are
  left alone. Never sweep them in with the leaves.

**"Base" means anything actually inherited from in `src/`, not just a class named `Base*`.** The 2026-08-08
sweep nearly missed `PanelComponent`, which is a base for `OvertoneComponent` and `TuningPanelComponent`
despite its name — check for subclasses, don't pattern-match the name.

**Form: remove it entirely rather than writing `= default`.** The one pre-existing out-of-line `= default`
(`ScreenshotTestRunner`) is left as-is; it is not the pattern to copy. `= default` earns its place only when
a destructor must exist but do nothing — an out-of-line definition for a base, or a class whose destructor
has to sit in the `.cpp` because a member type is incomplete in the header. Neither applies to a leaf.

---

## Code comments

Settled in full 2026-07-26. Before that, the codebase had three incompatible styles across 51 headers: 14 Config classes with real Doxygen, 14 headers carrying rich prose in a plain `/* */` that the IDE could not see, and 23 empty `/* */` stubs — including `OvertoneEngine`, the DSP core.

### The division of labour

Three surfaces, three jobs. They must not overlap, because overlapping copies drift and nothing detects it.

| Surface | Job | Answers |
|---|---|---|
| `/** */` at a declaration | **the caller's contract** | "how do I use this correctly, and what would surprise me?" |
| `//` inside a body | **this implementation's reasoning** | "why is the code written *this* way?" |
| `docs/human-documentation/` | **design history** | "why does this exist, what did we reject, how did it evolve?" |

**The rewrite test decides between the first two.** Reimplement the function correctly, some other way — would the comment still be true?

- **Still true → it's contract.** It belongs in a `/** */` at the declaration, where a caller sees it on hover. A contract-shaped comment found in a `.cpp` body is a signal the header is missing it.
- **No longer true → it's implementation.** It stays a `//` where it is, however long it runs.
- **Neither → delete it.** `// loop over the harmonics` explains *what* the code already says.

Worked example — both of these are correct as written:

```cpp
// implementation: dies with a rewrite, so // is right, at 10 lines
// setTransform() scales a component's logical bounds *and position* together,
// relative to its parent's origin -- so to land back on the intended footprint,
// the bounds handed to setBounds() must be the footprint divided by `step`.

/** Audio-thread only. prepareToPlay() must run before any processBlock(). */
// contract: survives any rewrite, so it belongs at the declaration
```

### Coverage

- **Every class and struct gets a `/** */` block** — all of them, including private nested ones, and including classes defined in a `.cpp` (the unit-test classes, `FixedSizeHarness`, `CapturingUnitTestRunner`). Block length scales with how non-obvious the contract is; a one-line block is a legitimate block. The rule is deliberately uniform rather than "only where it's non-obvious", because that judgment is what produced the 23 empty stubs. `OvertoneEngine::ActiveNote` is the case that settles it: a private nested struct with no external caller at all, and the least self-evident code in the project. *(Extended past headers 2026-07-26, when writing `check_comments.py` exposed that the original ruling's count came from a headers-only grep and had never considered `.cpp`-local classes.)*
- **Every method gets one, except two mechanically-checkable categories:**
  1. one-line inline accessors that just `return field;` (122 of them, nearly all Config getters);
  2. bare JUCE overrides adding no contract of their own (`paint`, `resized`, `mouseDown`…) — JUCE documents those upstream.

  The exemptions are *categories*, not judgment calls, so coverage stays script-checkable.
- **An empty `/* */` or `/** */` stub is never acceptable.** Delete it or fill it.
- **A prose block directly above a declaration must be `/**`, not `/*`.** One asterisk is the entire difference between documentation the IDE shows at every call site and documentation nobody sees unless they open the file. 31 blocks were on the wrong side of it.

### Content — the six contract dimensions

A block states every dimension that applies and silently omits the rest. Do not write a heading for a dimension that doesn't apply.

1. **Threading / real-time safety** — which thread may call this; whether it allocates, locks, or blocks.
2. **Call-order & lifecycle** — what must have run first; what must run after.
3. **Ownership & lifetime** — who owns what; what outlives what; what a returned reference is valid for.
4. **Units, ranges, sentinel values** — Hz vs. normalised, radians vs. degrees, what `std::nullopt` means here.
5. **Invariants the caller must maintain** — what breaks if they don't.
6. **Deliberately not handled** — deferred scope, so a reader can tell "decided against" from "nobody got to it".

Typical triggers by class kind — a hint, not a mandate: engine classes → 1, 2, 4 · Managers → 1, 2, 3 · Components → 2, 5 · Configs → 4, 5 · `Tests/` → 6.

### `@param`

**On the constructor only.** The class block describes what the type is and holds, in prose.

The previous rule duplicated every `@param` verbatim in both the class and the constructor block, for CLion's type-hover popup. It was dropped because it drifted: `MenuItemConfig.h`'s two copies disagreed, and the *constructor* copy — the one the parameter-info popup shows while you are typing the arguments — was the one missing the `rowHeight` vs `fixedHeight` disambiguation. The duplication defeated its own purpose silently. `@param` on a class is also not standard Doxygen (it's a function tag; CLion renders it anyway, which is why it worked).

### Which form on a data member (settled 2026-07-26, during the `src/Graphics/` pass)

The three-surface table covers declarations a *caller* reaches. A data member needs one more distinction, because the coverage rules never mention members and the enforcement script never checks them — so the two forms were being used interchangeably, twice within one file.

- **A public data member gets a `/** */`.** It is part of the type's surface, so the same reasoning as a method applies: a caller sees it on hover and needs its contract. `HeaderComponent::onClose`, `BaseInteractiveComponent::onClick`, `ParameterConfigs`' switches.
- **A private data member gets a `//`.** It has no caller by definition, so anything worth writing about it is *why the implementation is shaped this way* — which is exactly what the rewrite test sends to a `//`. `PanelComponent::oldHeight`, the box sliders' `dragProportion`.
- **The test that decides it is still the rewrite test**, not the access specifier: a private member's comment survives only as long as the implementation that needs the member does. If a member's comment *would* survive any reimplementation, that is a signal the fact belongs on the class block instead, where it is stated once about the type rather than about one field.
- **Private *methods* are unaffected** — they keep their `/** */`. Coverage exempts only one-line inline accessors and bare JUCE overrides, and neither exemption is about visibility.

### Placement

- **Always on its own line above** the statement, member, or parameter it describes.
- **One exception: enumerators in an enum list may use a trailing `//`.** An enum is a lookup table, and the aligned column is its readability mechanism — a reader scans names and reads across, which is a different act from reading code. `ConfigKeys.h` is the reference case: 102 annotations that would triple in height and stop being scannable.
- **No length trigger.** Meaning and location decide, never size. A 10-line `//` run is correct when it is genuinely implementation reasoning; a 2-line one is already wrong when it is contract. A run past ~8 lines is worth a second look — in practice, misplaced contract is what makes body comments sprawl — but it is a smell, not a rule.

### Comments are standalone — never cite a documentation path

A comment must carry its full reasoning inline. Do not write `see docs/conventions.md's "X" entry`, `docs/plans/…md §4.3`, `see Known Issues`, or a bare `(§5)`: a comment whose meaning only resolves by opening another file isn't documentation, it's a pointer.

- **Applies to every target, including the permanent docs** (`conventions.md`, `lessons.md`, `plugin-vision.md`, `docs/human-documentation/`) — not just to plans. The defect is the citation being the sole carrier of meaning, which is independent of how stable the cited file is.
- **Plan citations are the worst case, and the reason this rule exists.** A finished plan is eventually moved to `docs_old/`, which `CLAUDE.md` forbids reading or acting on without asking — so a `docs/plans/…` reference in code decays into a pointer at a file nobody is allowed to follow, with nothing (no compiler, no test) to surface it.
- **Provenance is dropped, not relocated.** Omit the citation entirely rather than redirecting it at the mirrored doc, so comments can never rot into dead links. The full discussion still lives in the mirrored doc; the code side just doesn't point at it. Keep a bare date (`settled 2026-07-10`) where the *when* matters — that's a fact, not a pointer.
- **Section numbers and phrases like "the plan" are the same defect in a cheaper disguise**, and worse than a path, since they don't even name the document. A grep for `docs/plans` misses `resizes plan §4.2` entirely — that exact gap let 11 hits survive a sweep that reported itself clean.

### Removing reasoning from a header

When trimming a header to contract-only, **every line removed must first be confirmed present in the mirrored `docs/human-documentation/` doc — and moved there in the same commit if it isn't.** Never delete reasoning outright. Headers get shorter and stay true; the reasoning is relocated, not lost.

### Deleting a function means grepping for comments that name it

Nothing else surfaces them — not the compiler, not the tests. Removing `BaseComponent::effectiveScaleStep()`/`selectScaleStep()` at `62b413a` left comments describing the deleted mechanism as live in three separate files, undetected for weeks.

### Enforcement

`scripts/check_comments.py` checks the mechanically-decidable half: coverage gaps, empty stubs, `/*`-instead-of-`/**`, banned citations, `@param` on a class, `@param` names not matching the signature, and trailing comments outside an enum. It needs no build, no clang-tidy and no `claude` CLI, so it runs instantly.

**It cannot check the half that matters most.** Whether a block states the *contract*, whether a comment is contract or implementation, which dimensions apply, and whether prose is history that belongs in the mirrored doc are all judgment. Those live in `CLAUDE.md` as working instructions, because a clean script run is not evidence that the comments are any good.

**It also has three blind spots within the mechanical half**, all found by hand during the 2026-07-26 sweep that took `src/` from 286 findings to 0. A clean run does not mean these are clean, so check them yourself when working in a file:

1. **A `//` run above a declaration counts as coverage for a method.** `preceding_block()` classifies it as `line-prose`, which is only *reported* for classes (as `missing-asterisk`), never for methods. So a method documented with `//` satisfies the script while violating the convention. Four existed in `src/Core/` alone and appeared in none of that folder's 42 findings.
2. **Nothing checks namespace-scope declarations.** The declaration tracker only descends into classes, so `/*` or `//` prose above a namespace, a namespace-scope constant, or a free function is invisible. `ConfigKeys.h`'s entire naming-convention block was a `/*` that no IDE ever showed.
3. **Nothing checks the mandated file-header banner or the `//====` separator.** Ten files were missing a banner — `PresetSerializer.cpp`, `PluginEntry.cpp`, and every file under `src/Tests/UnitTests/`.

**One trap when relocating a trailing comment:** a bare `// NOLINT(...)` moved onto its own line silently stops applying. clang-tidy needs `// NOLINTNEXTLINE(...)` for the line below. Six of these had to be converted during the sweep, and nothing would have surfaced six quietly-disabled suppressions.
