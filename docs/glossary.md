# Addictive — Glossary

Project-specific vocabulary, so a fresh conversation shares your language immediately instead
of re-deriving it from scratch. This is a living document — Claude should add a term here
whenever a new one gets defined or clarified in conversation (see `CLAUDE.md`'s "Documentation
maintenance" section).

Format: a `### Term` heading, then one or two sentences, plus a pointer to where it's implemented
if relevant. **Every term is a heading so it can be deep-linked** — `docs/glossary.md#co-located`
reaches one definition, where the earlier `**term** —` bold form gave no anchor and let a doc link
only the file as a whole. Follow the same shape when adding one, and keep the heading to the **bare
term**: any qualifier (a scope tag like *(Effects Patcher, not yet built)*, a clarifying aside, the
implementing identifier) belongs on the definition line below it, since a qualifier in the heading
lands in the anchor and makes the link unguessable.

---

### The three surfaces

*(code comments)* — The three places a "why" can live, each with one job and no overlap: a `/** */` block at a declaration is the **caller's contract**; a `//` inside a body is **this implementation's reasoning**; a `docs/human-documentation/` doc is **design history and rejected alternatives**. Overlapping copies drift and nothing detects it, so a fact belongs in exactly one of the three. See `docs/conventions.md` → "Code comments" → "The division of labour".

### The rewrite test

The question that decides which of the three surfaces a comment belongs on: reimplement the function correctly some other way, and ask whether the comment is still true. Still true → it is contract, so it goes in a `/** */` at the declaration. No longer true → it is implementation, so a `//` in the body is right, however long it runs. Neither → delete it, because it is restating the code. A contract-shaped comment found in a `.cpp` body is therefore a finding — it means the header is missing it — not a style nit.

### The six contract dimensions

The checklist a `/** */` block is written against: threading/real-time safety, call-order and lifecycle, ownership and lifetime, units/ranges/sentinels, invariants the caller must maintain, and deliberately-not-handled scope. It is a checklist to consult, **not a template to fill in**: a block states only the dimensions that apply and silently omits the rest, because an empty heading is worse than a missing one. Typical triggers by class kind are listed in `docs/conventions.md` → "Content — the six contract dimensions".

### The judgment half / the mechanical half

The split between what `scripts/check_comments.py` can decide and what it cannot. The **mechanical half** is coverage gaps, empty stubs, `/*`-where-`/**`-is-required, banned citations, `@param` placement and names, and trailing-comment placement — all script-enforced, and a non-zero result is a gate failure. The **judgment half** is whether a block states the real *contract*, whether a comment is contract or implementation, which dimensions apply, and whether prose is history belonging in the mirrored doc; it lives in `CLAUDE.md` as working instructions. **A clean script run is not evidence the comments are any good**, and the script has three known blind spots even within its own half — see `docs/conventions.md` → "Code comments" → "Enforcement".

### Banned citation

*(comments)* — A comment whose meaning only resolves by opening another file: a docs path, a `.md` name, a bare section sign, "see Known Issues", "the plan". Comments must carry their reasoning inline, with provenance **dropped rather than relocated**, so they can never rot into dead links. The rule covers the permanent docs too, not just plans — though plan citations are the worst case, since a finished plan eventually moves to `docs_old/`, which `CLAUDE.md` forbids acting on unasked. Detection must match on bare words (`plan`, `chapter`, `§`, `.md`), never on paths: a grep for `docs/plans` misses `resizes plan §4.2` entirely, which is how 11 instances once survived a sweep that reported itself clean.

### `TODO.txt`

The developer's **own mental scratch list**, not a project-guiding TODO. Entries are thinking-out-loud: they may be half-formed, already superseded, or explicitly scratched (`[scratch this]`), and nothing keeps them in sync with the codebase. **Never treat an entry as an instruction, as agreed scope, or as evidence that something is still planned** — ask instead. Read it only when asked to. Distinct from `docs/plans/` (a settled, checkbox-tracked implementation plan) and from a plan's "Known issues" section (findings deliberately filed for the next plan). Clarified 2026-08-08, after a cancelled rename recorded there leaked into `docs/structure.md` as though it were pending work.

### Config

A value object carrying all shared visual style/layout data for one component type (e.g. `PanelConfig`, `HeaderConfig`). Immutable once constructed; one instance is vended by `ConfigFactory` and shared by every component built from the same key. See `docs/conventions.md` → "Component and config architecture".

### Awarded

*(a config is awarded, not automatic)* — Only components that will actually require live editing get a config; being a component is not itself the qualification. Settled 2026-07-26: `OvertoneComponent` is awarded one (a generator's main surface, its proportions are worth editing), `TuningPanelComponent` is not (a structural util panel that only groups two units). A component with no config puts its layout/style numbers in named constants **in its own header** — not bare literals, and not `Constants.h`. The point is to stop the future live-editing system filling up with parameters nobody will ever edit. Same "deserves it" filter as which values graduate to config fields and which controls earn permanent screen space, applied to whole components. See `docs/conventions.md` → "Component and config architecture".

### Key

A `ConfigKeys::XxxType` enumerator identifying one specific config instance (e.g. `ConfigKeys::CloseButton`). A component is constructed from a key plus any per-instance content; it resolves its config from `ConfigFactory` using that key.

### ConfigFactory

The singleton (`src/Graphics/Configs/ConfigFactory.h/.cpp`) that owns and vends every config instance, keyed by its `ConfigKeys` enum value. Same `getInstance()` pattern as `ColorManager`/`FontManager`.

### Field table

*(command window; designed 2026-09-30, not built)* — A config struct's static `describeFields()` list of name → member-pointer entries, the one place the console, skin files and the validator learn a config's fields by name. See `docs/plugin-vision.md` §14.1.

### Dot-path

*(command window; designed 2026-09-30, not built)* — A console address of the form `config.<Family>.<Key>.<field>`, naming one field of the config stored under one `ConfigKeys` key.

### StateColorConfig

A named group of colors (base, mandatory, plus an open set of `StateColorConfig::State` values — today `Hover`/`Select`) describing one visual role (e.g. "a button's background"). Resolved via `ConfigKeys::StateColorType` keys through `ConfigFactory::getStateColorConfig()`. Don't confuse `ConfigKeys::StateColorType` (which *role*) with `StateColorConfig::State` (which *interaction moment* within that role) — see `docs/conventions.md`'s "Two different 'state' axes" note. See `docs/conventions.md` rules 6–9 for how `StateColorType` keys are named and when they're shared.

### Co-located

*(owners)* — Two owning config keys are "co-located" when they're permanently, structurally tied to the same parent by design (e.g. `CloseButton`/`MinimizeButton` always sit in a header; `PresetBrowserMenuDropdown` always builds `PresetBrowserMenuItem` rows) — not merely because their current values happen to match. This is the bar for sharing a `StateColorType` key across separate owners.

### Shared widget shape

*(convention)* — When two or more areas of the plugin independently need the same interaction/rendering shape (a live meter, a curve plot, a bipolar drag control), default to one shared `Component`/`Unit` with config-driven variants rather than a near-identical widget per area — the `BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent` split is the reference precedent (axis is the variant). Contrast with genuinely different *behavior* (e.g. `TextLabelStaticComponent` read-only display vs. `TextLabelDraggableComponent`'s drag gesture), which stays two separate components. See `docs/conventions.md` → "Component and config architecture".

### Shared-concept prefix

The naming scheme for a `StateColorType` key shared across co-located owners: concatenate the owner responsible for the grouping with the component family being grouped into one unbroken token (e.g. `HeaderButton`, `PresetBrowserMenu`), then exactly one underscore before the role.

### Component family

A set of `Graphics/Components/` classes sharing real implementation (not just a naming resemblance) via a common `Base<Distinction><Type>` ancestor, e.g. the *interactive* family (`BaseInteractiveComponent`/`BaseInteractiveSliderComponent`: hover/press tracking, `onClick`, color-state resolution). Two families that can't share one C++ inheritance branch (e.g. because one needs to derive `juce::Slider`) still share their real reusable logic via a value object like `StateColorConfig` instead. See `docs/conventions.md` → "Component family / base-class structure".

### Layout participant

Any widget that carries the box model, regardless of which JUCE class it derives. Concretely: a class implementing `LayoutParticipant`, which owns the four getters (`getFixedWidth()`/`getFixedHeight()`, `getMarginKey()`/`getPaddingKey()`), the derived non-virtual `isResizable()`, and the maths built on them. `LayoutParticipant` deliberately does **not** derive `juce::Component` — it reaches the two `Component` methods the maths needs through a pure-virtual `asComponent()` — which is what lets `BaseComponent`, `BaseInteractiveSliderComponent` and `BaseViewportComponent` all implement one definition despite sitting on three different JUCE branches. "Participant" rather than "component" is the point of the name: it is what `BaseComponent::layoutRow()` accepts, so being one is what qualifies a widget to be a row member. Extracted 2026-08-20; see `docs/conventions.md` → "Component family / base-class structure" and `docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`.

### Dead API

A declaration that compiles, is implemented, and is called by nothing. The project's worked example is the `isResizable()` the slider and viewport bases re-declared "for symmetry" from 2026-07-10 until an audit found it in the 2026-08-19 grill. Pure-virtual API hides this especially well: forcing every subclass to implement something reads as demand for it. The tell was that its own doc comment justified it by naming callers that did not exist — so when an API is justified by who uses it, grep for that user before trusting it.

### Per-axis fixedness

A component's width and height are each independently either fixed (frozen at an authored pixel constant) or flexible (stretches/shares space with its layout siblings), rather than the whole component being uniformly "resizable" or not. Expressed end-to-end as `std::optional<int>`: `std::nullopt` on an axis means it flexes, a value means it's fixed at that many pixels. Carried by every config's `fixedWidth`/`fixedHeight` fields, forwarded by a component's `getFixedWidth()`/`getFixedHeight()` overrides, and consumed per-axis by `BaseComponent::layoutRow()`. Replaced the earlier whole-component `resizable` bool (resizes plan §4.2, 2026-07-10) — see `docs/conventions.md`'s "Per-axis fixed size" and "`layoutRow()`" entries.

### Scale step / ladder

*(removed 2026-11-09)* — The editor-wide 0.5–1.0 downscale that shrank fixed-size components below 1300 wide; the window now stops at 1300×720 instead.

### Unit

A composite widget under `src/Graphics/Units/` (e.g. `PresetBrowserComponent`, `TuningComponent`) built by composing several `Graphics/Components/` widgets into one named UI section, rather than being a primitive itself. Contrast with a plain **Component** (`src/Graphics/Components/`), which is a single-purpose primitive. See `docs/conventions.md` → "Folder layout".

### Visualizer

*(Effects Patcher, not yet built)* — A **parameter-driven** diagram of an effect's inner workings, shown on the effect's compact face in the patcher — updated live from the effect's own settings, with **no audio input** (an EQ's response curve, a compressor's transfer diagram, a distortion's ±remap graph). Always present: where an effect has no legible parameter-diagram, the window shows a **static image** instead, never nothing. Contrast with **Analyzer** below (audio-driven). Planned as a standardized on-face *surface* (config-driven frame) with bespoke per-effect `paint()` content, on the `BaseComponent` foundation. See `docs/plugin-vision.md` §4.3.

### Tap

A fixed point in the signal path that **publishes recent audio for display**. A tap is a non-draining
circular history: reading it does not consume, so several analyzers can read the same one
independently and none destroys another's data. **Contrast with a FIFO** — `juce::AbstractFifo` is
single-reader/single-writer with consume semantics, so a shared tap built on one would have the first
view to poll take the samples the second needed. A tap is written by exactly one producer (the audio
thread) and read by any number of consumers on any thread, with tearing caught rather than locked out:
a read that the writer overtook returns false, meaning *"keep your previous frame"*, not *"error"*.

Taps carry **raw samples**, never transformed data — every FFT, window and average happens on the
reader's thread, which is what lets one tap serve consumers that want different transforms. A tap is
owned by its producer and reached by a typed accessor; there is deliberately no tap registry, because
taps sit at a few fixed, architecturally significant points rather than being dynamic in count. See
[`AudioTap`](docs/human-documentation/src/Core/Analysis/AudioTap.md) and **Analyzer** below, which is
what consumes one.

### Scope

*(Measured views)* — An **oscilloscope**: a picture of a signal against **time**, showing waveform shape.
Addictive's is the measured waveform view, triggered so a steady signal draws at the same phase every
frame. Contrast with **analyser** below, which is the same audio against **frequency**. The pair is the
distinction the waveform display's `View` menu offers, and the two answer different questions: a scope
says what the wave *looks* like, an analyser says what it is *made of*.

### Analyser (measured spectrum)

*(Measured views)* — A **spectrum analyser**: the same audio against **frequency**, on a log axis with a
dB vertical. Addictive's is fixed at 20 Hz – 22.5 kHz **regardless of sample rate**, and that fixity is
the whole point: the view exists to be read against another scope later in the signal chain, so a user
can deduce what the effects and the mixer in between are doing. **An axis that changed width with the
host's rate could not be compared with anything.** That makes it a *measurement instrument* rather than
a picture of the generator's own data — which is why a harmonic-index axis was rejected despite sharing
the harmonic editor's X.

Distinct from the patcher's planned **Analyzer** effect below, which is the same idea as a placeable
device rather than a view inside a block. See
[`SpectrumMeasuredViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md).

### Trigger

*(Measured waveform view)* — The rule deciding **where in a buffer of recent audio a trace starts**, so
successive frames of the same steady signal are drawn at the same phase instead of sliding. Addictive's
is **signal-derived with hysteresis**: it searches for a rising zero crossing that the signal has first
fallen below a negative band to reach, where the band is a fraction of the buffer's own peak rather than
an authored absolute.

**The hysteresis is not an optimisation.** An additive patch crosses zero many times per cycle, so a
naive rising-edge search latches onto whichever high harmonic crossed last — and the failure is not
jitter but a **half-cycle flip**, the trace alternating between drawing a peak and drawing a trough.
A buffer with no qualifying crossing (silence, DC) is drawn **untriggered** rather than not drawn, and
nothing distinguishes the two for the caller. See
[`WaveformTrigger`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md).

### Time base

*(Measured waveform view)* — **How much time one trace covers**, in milliseconds, chosen by the user from
a menu rather than derived from the signal. Deliberately not "N detected cycles": the harmonic ratio
array exists to allow an **inharmonic** series, so a stretched patch has no period to detect — cycle
detection would work today and silently degrade the day the remap insert lands. A time base is what
makes the measured view's axis **time** where the computed view's is **phase**: the same patch played
an octave higher shows twice as many cycles here and looks identical there. Every offered value must
stay at or under `Constants::analysisMaxWindowMilliseconds`, the ceiling the **tap**'s ring was sized
for. Contrast with **trigger** above, which decides *where* a window starts rather than *how long* it is.

### Analyzer

*(Effects Patcher, not yet built)* — A dedicated **audio-consuming** effect placed on the patcher canvas whose whole job is to display a live signal measurement (spectrum, oscilloscope, goniometer, LUFS meter). Distinct from a **Visualizer** (above), which is parameter-driven and lives on an ordinary effect's face. Likely **slot-free** (a utility-class effect — taps/passes signal through without altering it) and post-v1. See `docs/plugin-vision.md` §4.3.

### Effect

*(Effects Patcher, not yet built)* — The device/box placed on the patcher canvas (reverb, delay, EQ, …), wired to others via **cables**. An effect declares its own in/out **nodes** and, if param-bearing, claims one of the 64 §16 slots (utility/analyzer effects are slot-free). Has a compact fixed-size **face** plus a pop-out floating full-parameter window — one effect, two presentations. See `docs/plugin-vision.md` §4.3.

### Node

*(Effects Patcher, not yet built)* — A single input or output attachment point on an effect's edge — what a **cable** connects to. Inputs render on the left, outputs on the right; input nodes **auto-sum** incoming cables. An effect declares its own nodes by function (most 1-in/1-out; the compressor sidechain is the v1 multi-input case); users never add/remove them. **Max 8 cables per node** (bounds the pre-allocated per-cable params). See `docs/plugin-vision.md` §4.3.

### Cable

*(Effects Patcher, not yet built)* — A stereo-by-default connection from an output node to an input node, carrying its own per-cable controls: a two-point gain (**output volume** × **input gain**), **mute**, and **solo** (single-click, globally exclusive — ≤1 soloed cable patch-wide). Mute/solo are modulatable-only domain state (see param tiers below). See `docs/plugin-vision.md` §4.3.

### Utility effect

*(Effects Patcher, not yet built)* — An effect that reshapes routing or measures signal without being a param-bearing processor (Split/Merge, gain nodes, and post-v1 **Analyzers**); **slot-free** — it claims none of the 64 §16 param slots. See `docs/plugin-vision.md` §4.3.

### Authoritative domain model

*(cross-cutting, mostly not yet built)* — The principle that the plugin's *own* data model is the single source of truth, and any JUCE structure built from it (e.g. the effects `juce::AudioProcessorGraph`) is a **derived render target** reconciled from the model, never itself the authority. All UI/keyboard queries (Tab order, cycle/valid-target checks) and serialization run on the model. Introduced for the effects-patcher engine (§4.3), and the general shape recurs (randomization validation/repair, undo). See `docs/plans/2026-07-17_codebase-cleanup.md` Effects-Patcher branch 14.

### Automatable-and-modulatable vs. modulatable-only

*(parameter tiers; cross-cutting, planned)* — A two-tier split settled repeatedly across grilling. *Continuous, bounded* controls (effect params, per-cable gains, matrix depths) become real APVTS params — DAW-**automatable AND modulatable**. *Discrete/structural or boolean* state (bypass, mute, solo, the matrix FM/PM/AM/RM mode dropdowns, key/scale/mode, randomization locks) is **modulatable-only internal domain state** with **no APVTS slot** (macros give indirect automation later). Rationale: keeps the tight §16 budget for real sound params, and booleans need threshold/gate semantics when modulated. Requires the modulation router to be able to target domain state, not just APVTS. See `docs/conventions.md` and Effects-Patcher branches 16–17, Mixer M5, Scale S3.

**A third kind was added 2026-08-25: bulk continuous array data is domain state too**, however continuous and bounded each individual element is. The 512 harmonic amplitudes are the case — they satisfy the first tier's test element by element, and the tier's own rationale is what rules them out anyway: the §16 budget argument breaks down by an order of magnitude when one "control" is 512 values, and 1,024 host-visible parameters serve nobody's automation lane. So the deciding question is not "is this value continuous and bounded?" but "is this *one* value a user would automate?". See `docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`.

**That third kind has its shipping instance as of 2026-08-28.** All three per-harmonic arrays — volume, phase and frequency ratio, 1,536 values — are domain state, and the registered parameter count fell from 1,038 to 14 in the process. It is no longer a rule about a hypothetical: the tier now has a real consumer, real serialization, and a UI that edits it through the same typed-entry popup the automatable tier uses. See `docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md`.

### Parameter space vs. display space

*(harmonic editor; in force)* — Two different numbers for the same harmonic. **Parameter space** (more accurately *storage* space, since 2026-08-28) is what is stored, serialized and read by the engine. **Display space** is what a bar's height shows, which the harmonic editor's **slope control** transforms: at slope 0 the two coincide, and at slope 1 a bar is drawn relative to the default sawtooth series, so a correctly-shaped saw reads as a flat row of half-height bars instead of a decaying curve. That is what makes deviations legible at high harmonic indices, where every absolute value is tiny.

**The distinction is load-bearing, not descriptive.** Typed entry through the parameter popup always works in *storage* space, so a typed number means one thing regardless of where the slope control sits — which is exactly why at slope 1 the bar's height and the popup's number disagree, and why that is the feature rather than a defect. A change that routed typed entry through the slider instead would look correct at slope 0, where the two spaces coincide, and be wrong everywhere else. `HarmonicEditorParameterSpaceTests` exists to assert precisely that the transform is *not* the identity at slope 1. See `docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`.

### Cooked arrays / the shared cook

*(harmonic chain, Overtone; in force 2026-09-05)* — The three per-harmonic arrays — volume, phase, ratio — after everything in the harmonic-effects chain that produces the **same answer for every sounding voice** has been applied. `OvertoneEngine` keeps them as three private members and recomputes them behind a dirty check, so the shared half of the chain is paid once per block rather than once per voice per note. The dirty check's inputs are the shared controls plus the three domain-state arrays' version counters; **randomization is deliberately not one of them**, because a note has already rolled its value and moving the control must not move a note already sounding.

A re-cook is **pushed into voices that are already sounding**, which is what makes editing the chain audible on a held note. The costs differ: a volume change is free (`renderSegment()` multiplies by the array every sample anyway), a ratio change costs a `retuneHarmonics()` per voice, and **a phase change reaches only harmonics that are not currently running** — `retuneHarmonics()` rebuilds a running harmonic from its own amplitude and angle rather than from the stored phase, which is what stops a retune clicking. The arrays are private and stay private: nothing outside the engine may observe an intermediate stage of a chain that later work inserts stages into. See `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`.

### Insert slot / the chain strip

*(harmonic chain, Overtone; frame built 2026-09-05)* — The chain strip (`EffectsStripComponent`) is the generator's lower bar: **six** slots laid **right to left**, five insert slots plus the [locked slot](#locked-slot) at the left end, with the signal flow drawn through the gaps between them and turning **up** at the left into the tuning panel and harmonic editor.

**Six is the FRAME, not the library.** Only one or two harmonic effects ship; the full six exist from the start because a bar that changes shape once its contents grow is a layout re-decided *after* it has been judged. As of 2026-09-05 the five insert slots are **painted placeholders**, not components — an outline and a plus — so real inserts have nothing to delete before they can take their place.

**A slot's width is derived, never authored.** Only the two gutter widths are config values; the strip divides whatever is left six ways, so the slots tile the bar exactly at any width and differ from one another by at most a pixel. That is why the locked slot's own config declares no fixed size: two owners for one number means whichever runs last wins.

**A gutter carries the OUTPUT of the slot to its right**, because the signal runs right to left — so it is drawn dimmed when that slot is empty, which is what makes "passes through untouched" legible. See `docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md`.

### Locked slot

*(harmonic chain, Overtone; built 2026-09-05)* — The one slot of the chain strip's six that cannot be removed, replaced or reordered: `HarmonicGlobalsComponent`, carrying phase, phase randomization and harmonic count. "Locked" is legible from its **header having no close and no pop-out button**, where every other slot has both — the panel is otherwise styled exactly like its neighbours, deliberately, since being locked is already said once.

It is **leftmost and therefore LAST in signal order**, which is the counter-intuitive half and the one a future session is most likely to reverse. Two of its controls are per-note rather than shared, so they are unavoidably applied after everything the inserts do; drawn first, the diagram would claim a phase remap could reshape already-randomized phases, which it cannot. *Accepted cost:* harmonic count truncates after the inserts, so a curve over the harmonic axis spans the full axis even when few partials survive. See `docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md`.

### Per-voice tail

*(harmonic chain, Overtone; in force 2026-09-05)* — The part of the chain that **cannot** be shared between voices, and therefore runs at note-on rather than in the cook. Today it is exactly one thing: the randomization roll, drawn once per note and added equally to every harmonic, so the waveform rotates as a whole and the phase relationships drawn in the harmonic editor survive. The roll is **stored on the voice** (`ActiveNote::phaseRoll`) rather than discarded once applied, because a re-cook re-derives every phase from the cooked array and would otherwise snap the note back onto the phase setting. Contrast the shared cook above: the deciding question is not "is this expensive?" but "is this the same for every voice?".

### Modulator type-color identity

*(modulation UI, planned)* — Each modulator *type* carries a visual identity (an outline color + a slightly-dimmed background tint) applied **everywhere that modulator is referenced** — the compact modulator bar, the wide device cards, the on-control modulation arc (§4.6), the unified per-parameter popup, and the Mod-Matrix strips (§4.4) — so one glance identifies the *kind* of modulator across every surface. A plugin-wide convention (flagged as possibly extending to oscillator/effect types later). See `docs/plugin-vision.md` §4.5/§6.1; Interface I10. Since 2026-10-02 a modulator card marks its type with its header's accent line rather than its outline, which matches the anchor card.

### Inward/outward keyboard navigation

*(cross-cutting keyboard pattern, planned)* — A recurring hierarchical pattern: select an *outer* element (a matrix cell, a patcher node), then move **inward** to adjust its value/mode or enter its popup, and **outward** to return to element-level navigation. Flagged across the effects-patcher node-select + node-popup and the mixer-matrix cells as a plugin-wide pattern to generalize when the keyboard system is designed. See `docs/conventions.md` "Usability & design practices"; Mixer M7, Effects-Patcher branches 10–11.

### Navigation level

*(keyboard navigation, settled 2026-10-04)* — A container Page Down steps into and Page Up steps out of: a bordered panel or card, or one of the editor's four root regions. See `docs/conventions.md` → "Keyboard navigation".

### Adjust mode

*(keyboard navigation, settled 2026-10-04)* — The state in which arrows change the selected value or move the selected graph handle instead of moving the selection; entered with Page Down on an adjustable leaf, left with Page Up or Escape, and drawn with the thicker `Color_2` ring.

### Counts as an edit

*(presets, built 2026-10-24)* — Whether changing a saved value marks its preset modified; view state and the wheels do not.

### Confirm popup

*(UI, built 2026-10-24 as `ConfirmPopupComponent`)* — The centred box over a dimmed window that asks before a destructive action.

### Preset version-gating

*(cross-cutting serialization, planned)* — Presets are **not** retroactively compatible across plugin versions: each preset carries a version stamp, and loading a preset from a *newer* version than the running plugin is **blocked outright** rather than attempted. The accepted trade for being able to freely tweak structural maximum-constants (bus counts, slot counts) between versions. **Not the same as the "version tracker" idea recorded 2026-08-19**, which would *repair* an older preset after a parameter-range change; gating *blocks* a newer one. Neither is built. See `docs/plugin-vision.md` §12 and `docs/conventions.md` → "Preset storage today"; flagged in Mixer M6.

### Preset stamp

*(serialization, built 2026-10-23 as `PresetFormat`)* — The five root properties every saved state carries (format, plugin version string and code, kind, component id), which the load gate reads to refuse a newer or foreign-component preset.

### Preset target

*(presets, built 2026-10-23)* — What one preset browser captures, applies and resets: the whole plugin, one `ParameterScope`, or one effect instance.

### Preset browser binding

*(presets, built 2026-10-23)* — The object that connects one presentation-only preset browser to its preset controller and keeps the shown name and asterisk current.

### Preset library

*(presets, built 2026-10-23)* — One target's folder of `.addictive` files under `Documents/Addictive/Presets/`, which its browser lists, steps through and writes to.

### Preset session

*(presets, built 2026-10-23)* — The processor-owned record of which preset each browser shows and the values it was clean at, saved with the host session.

### Mixer Matrix

*(not yet built)* — The FL-Sytrus-style grid on the Mixer tab: **rows = source oscillators**; **columns split into two groups** — *oscillator-modulation* destinations (each cell = a bipolar depth + an FM/PM/AM/RM mode) and *output-bus* destinations (each cell = a bipolar level). 8 × (8 + 8) for v1. Handles both audio-rate osc→osc modulation and osc→bus routing in one surface; feedback/self-mod resolved via topological evaluation + a z⁻¹ on cycle edges. See `docs/plugin-vision.md` §2/§4.2/§6.2; Mixer M1.

### FM / PM / AM / RM

*(mixer modulation modes, not yet built)* — The four osc→osc audio-rate modulation modes. Note **PM (phase modulation) is the "classic FM" sound** producers know from DX7/Operator/Sytrus/FM8; **FM here means true/linear (through-zero) FM** — both ship as distinct, clearly-labeled modes, never one hidden inside the other. FM/PM intrinsically need an oscillator destination, so a standalone mixer offers only AM/RM (see **Severable cross-link**). See Mixer M2.

### Self cell

*(mixer, settled 2026-12-05)* — A matrix modulation cell on the diagonal, whose slot modulates itself through one-sample feedback; it offers PM, AM and RM, runs a stored FM as PM, and is unrelated to the **Self-reference cell**.

### Card shadow

*(settled 2026-12-06)* — The slight 3 px shadow down and to the right that free-standing cards cast; `CardShadow`.

### Randomize vs. Vary

*(randomization, built for effects, generators and modulator cards 2026-12-06)* — The two "reach" modes of the randomize feature: **Randomize** draws each unlocked parameter fresh from its full range ("surprise me"); **Vary** nudges each a bounded distance from its current value ("explore around this"). Both are invoked from the preset-browser menu and use a "don't close on select" menu item for rapid re-firing. See `docs/plugin-vision.md` §11 (R4).

### Distribution hint

*(randomization, not yet built)* — A per-parameter property declared alongside its range (uniform / logarithmic-skewed / discrete-choice / scale-snapped) that drives how a "randomize parameters" pass samples it. Multi-parameter/correlated intelligence instead lives in a per-component `randomize()` override, not a central engine. See §11 (R5).

### State-preservation lock

*(the padlock; not yet built)* — An always-visible, directly-clickable, keyboard-navigable padlock that protects a value **across a mutating operation**. **Widened from "randomization lock" (§5):** one icon, one concept, multiple triggers — the operation is *randomize* today and *preset-load* in the planned design, so it is not a randomization-only affordance. Distinct from the *inherent* persistence an oscillator's shared lane components already have across a type swap, which needs no lock. In its randomization role it protects a value from randomization. Primarily **per-sub-component** (the boolean owned by the parent component), with **per-parameter overrides** for special cases (e.g. purely-visual params like zoom/slope). Pure domain state — no automation/modulation/MIDI — saved with the preset. See §11 (R3).

### Format follows the consumer

*(serialization, partly built)* — A file's format is chosen by **who reads and writes it**, not by a project-wide uniformity rule. Presets are machine-persisted → JUCE-native XML packed to binary; skins are human-authored → JSON; null-test fixtures straddle (preset *data*, plain-text XML so a developer can hand-author and git-diff them). The resulting mix of formats is the principle working correctly, **not an inconsistency to reconcile** — which is the point of naming it, since it otherwise reads as one. See `docs/plugin-vision.md` §12 and `docs/conventions.md` → "Parameter, modulation & serialization architecture".

### Preset hierarchy

*(component ⊂ section ⊂ global; not yet built)* — Three nested preset scopes, each independently a valid preset. **Component** (oscillator, effect, modulator) is self-contained and portable into any matching slot; **section** (Generate/Mix/Effects) recovers the relational data a component preset must drop and doubles as a standalone section-plugin's *global* preset; **global** is the whole plugin state. Nesting is **structural, not file-embedding** — bigger presets don't contain smaller preset files, the section-partitioned tree just makes components extractable, so factory content authored once as globals flows down to the lower tiers automatically. See `docs/plugin-vision.md` §11.

### Key / Scale / Mode

*(pitch model; the headless half built 2026-09-05 as `MusicalScale`)* — Three **orthogonal** axes for the scale system: **Key** = tonic pitch (*where*); **Scale** = the parent interval collection (*which set*); **Mode** = rotation within the collection (*which degree the tonic sits on*). Diatonic modes are **dual-labeled** — Major (Ionian) · Dorian · … · Minor (Aeolian) · Locrian — so scale-thinkers and mode-thinkers drive one control. Scales are stored as cents-based interval lists (12-TET for v1; custom/microtonal via Scala `.scl`/`.kbm` deferred), and the three axes are three separate domain-state entries, so a future per-axis broadcast stays granular. Mode indices are **0-based** in code and displayed from one. See `docs/plugin-vision.md` §8; Scale S4/S5.

**Three divergences from §8, decided 2026-09-04 and deliberate — do not "correct" them back.** (1) §8 S5 specifies three separate selectors; the built component merges **Scale and Mode into one nested menu** (a collection is a folder of its rotations, a single-rotation collection is a leaf), which removes the need for a disabled Mode control entirely. The *data model* stays three separate entries, so only the presentation merges. (2) §8 lists **Chromatic** among the collections; it is **dropped**, because in a 12-TET-only plugin it admits every pitch, which is exactly what the new **Off** entry does, and two menu entries a user cannot tell apart is worse than one. Chromatic returns only if custom scales make it a genuine tuning table. (3) §8 makes Diatonic the default; **Off is the first entry and the default**, so the component does nothing until the user picks a collection.

### Scale snap pipeline

*(pitch chain; built 2026-09-05)* — The order the oscillator's pitch contributions are applied in, and the thing most likely to be misremembered: **stepped transposition → snap → fine detune.** The snap's input is `midiNote + octave·12 + semitone`, plus `coarsePitch` when the component's coarse toggle is on (its default); `cent` **never** enters the snap. Snapping the raw MIDI note *before* transposition is the conventional order and is wrong here — the transposition would then happen after the correction and walk straight back out of the scale. Snapping the whole tuned total including cents is also wrong: it silently zeroes the fine controls whenever a scale is active, so they keep moving in the UI and change nothing. With the toggle **on**, sliding coarse pitch walks the scale in steps; with it **off**, coarse pitch glides freely over the snapped note. A `cent` control's whole purpose is being off-pitch, which is why it is excluded outright rather than toggled. **`frequencyOffset` is outside the pipeline entirely and has its own lock**: it is an additive per-harmonic Hz shift rather than a transposition, so the snap cannot consume it — but it *does* move harmonic 1, and therefore the sounding pitch. Its lock exempts harmonic 1 alone, so the note keeps the pitch the scale gave it while every partial above it still spreads by the full offset. Both locks are inert while the collection is Off.

### Scale broadcast

*(action, not state; scale system, not yet built)* — "Global scale" is a one-shot broadcast **action** from the global preset menu that sets all active scale-owning components to a chosen key/scale/mode (or a subset of those axes) at once — **not** a persistent global state. Each component then stays independently editable, and a component added *after* a broadcast doesn't auto-inherit it (nothing to inherit). See §8 (S1/S2).

### Manual mode

*(manual system)* — A single plugin-wide toggle (in the global header) that arms a **read-only** exploration mode, drawn by `ManualModeOverlayComponent` and answered with a `ManualTooltipComponent`: while armed, clicking or keyboard-selecting any control surfaces its manual tooltip instead of changing its value; view-changing chrome (tabs, scrolling, minimize) keeps working. Toggled by the global header's manual button or F1. Component headers carry no manual-mode toggle; the Overtone Generator and Modulation headers' manual buttons open their scoped manual instead (2026-10-05, see `docs/conventions.md` "Manual & preset system"). See MAN11/MAN15.

### Manual anchor

*(manual system)* — The stable string that ties an on-screen element to its manual entry: a parameter or domain-state ID for a widget bound to one, otherwise an explicit dotted string its owner sets in the component's componentID; every hand-written anchor lives in `src/Manual/ManualAnchors.h`.

### Chrome (manual mode)

*(manual system)* — A view-changing control, such as a tab button, a scrollbar or a floating window's title bar, that keeps working while manual mode is armed.

### Manual chapter

*(manual system)* — One `res/manual/` file: its `#` heading and overview, then its entries, placed in the manual by `contents.md`.

### Manual entry

*(manual system)* — One documented element under a `##` heading carrying the element's anchor, holding up to three bands.

### Band

*(manual system)* — One level's text inside a manual entry, opened by `### Beginner`, `### Advanced` or `### Expert`.

### Expertise level

*(L1/L2/L3; manual system, not yet built)* — A machine-global **Beginner / Advanced / Expert** preference that renders both the manual-mode tooltip and the full manual at that depth, showing that level's band **plus every band below it** (cumulative since 2026-10-04, each level expanding on the previous). L3 = mathematical / constants-level reasoning; the constants system is Expert-only. A preset may optionally bake in a transient level as an overlay. See MAN3/MAN4/MAN9.

### Monotonic coverage

*(manual/documentation convention, planned)* — The rule that the set of *documented elements* is non-decreasing with expertise level: every element covered at a lower level is covered at all higher ones (constants Expert-only), so no beginner is shown a constants control and no expert finds an obvious parameter undocumented. Content per element still differs by level. See `docs/conventions.md` "Manual & preset system"; MAN5.

### Section

*(separability, mostly not yet built)* — One of the three top-level, almost-independent areas of the plugin — **Generate**, **Mix**, **Effects** — each of which is intended to also ship as a **standalone plugin** someday. A section bundles its own DSP engine, UI tab, parameter-slot block, and serialization subtree. Gives its name to a `src/` folder (`src/Generate/`, `src/Mix/`, `src/Effects/`) and a preset subtree (`<Generator>`/`<Mixer>`/`<Effects>`). Contrast with **shared infrastructure** (below). See `docs/plans/2026-07-17_codebase-cleanup.md` (SEP1–SEP8) and `docs/plugin-vision.md` §17.

### Carvable section vs. shared infrastructure

A **carvable section** (Generate/Mix/Effects) is one that can be compiled out into its own standalone plugin; **shared infrastructure** (the Modulation system — panel + Mod-Matrix tab — plus `Core/`, `Graphics/`, config/serialization) is present in *every* plugin and is never carved out on its own. The distinction lives in the **section manifest**, not in the folder tree (the flat per-tab `src/` layout makes `Modulation/` look like a section even though it's shared). See `docs/plans/2026-07-17_codebase-cleanup.md` SEP2/SEP8.

### Section manifest

*(compile-time)* — The per-plugin-target declaration of which sections compile in (main = all; Addictive FX = Effects + shared; etc.). One shared core, N thin `juce_add_plugin` targets; per-target compile definitions gate tabs, matrix mode-sets, the parameter budget, and the serialization schema — no runtime section toggling. `ParameterRegistry` assembles its slot list from the manifest rather than a hardcoded global list, with section-namespaced IDs stable across targets. See `docs/plans/2026-07-17_codebase-cleanup.md` SEP4/SEP5.

### Severable cross-link

A minimal, explicitly-bounded dependency from one section into another that is designed to **compile out cleanly** when the other section is absent. The archetype is FM/PM in the mixer matrix: those modes reach into an oscillator's phase accumulator, so a standalone mixer (no generator) simply drops them and offers AM/RM only. Sections should connect *only* through such links, never ad-hoc reach-ins. See `docs/plans/2026-07-17_codebase-cleanup.md` SEP3/SEP7.

### Derived plugin vs. main plugin

The **main plugin** (Addictive) compiles in every section; a **derived plugin** (e.g. Addictive FX) compiles in one carvable section plus the shared modulation/global pages. Parameter IDs are identical across targets; the section-partitioned serialization that would have made a derived plugin's global preset byte-identical to the main plugin's was scrapped on 2026-10-23. See `docs/plans/2026-07-17_codebase-cleanup.md` SEP2/SEP5/SEP6.

### Parameter presentation

*(settled 2026-08-24)* — A parameter's display name, unit, how it renders to text, and how text parses back into it — all four owned by the **parameter itself**, via `ParameterFormats`, rather than by a config or a widget. The point is one source of truth: the typed-entry popup, the draggable label, the host's parameter list and the automation lane all read the same answer, where four separate copies would drift. Grouped by *kind of quantity* (`ParameterFormats::Unit`), not per parameter, so the four envelope times cannot fall out of step. See `docs/conventions.md` -> "A parameter owns its own presentation".

### Self-reference cell (`SelfRef`)

*(settled 2026-08-24)* — A `shared_ptr<atomic<RangedAudioParameter*>>` holding a parameter's own address, published by `ParameterRegistry::makeParameter()` the instant the parameter is constructed. It exists because JUCE's `valueFromString` has **no failure channel** — it must return a number for any input — so "leave the value where it is" on unparseable text needs the parameter's current value, which is unreachable while its own attributes are still being built. One word of indirection breaks that cycle. See `docs/human-documentation/src/Core/Parameters/ParameterFormats.md`.

### Widest-value baseline

*(testing, settled 2026-08-24)* — A screenshot entry that poses every readout at the **widest string its parameter can produce** (`16000.00 ms`, `-100 ct`), rather than at a comfortable or representative value. It is the only guard on text overflowing a field, because a field's text is constrained by height alone and `drawText` clips with an ellipsis rather than shrinking — silently, and invisibly at default values. `Ahdsr_WidestValues` and `TuningComponent_WidestValues` are the two; both found a real clip on their first render.

### Parameter popup

*(settled 2026-08-25, partially built)* — The one *everything about this parameter* surface, raised by **right-click** on any control implementing `ParameterEditable`. Shows the parameter's name, its value as an editable field with its unit, and its range; it will later also host that parameter's full modulator list, which is why it is named for the parameter rather than for typing. Its subject is always **exactly one** parameter — which is what excludes the envelope graph, whose DecayEnd handle drives two. See `docs/plugin-vision.md` §4.6 (I5) and `docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`.

### Anchor AHDSR default target

*(settled 2026-08-25, built 2026-08-27)* — Where the always-present amplitude envelope is wired **by default**: the **oscillator's own output volume**, not the mixer bus. Both are legal targets and the router is fully composable, so this is a question of default wiring rather than of capability. Two consequences follow. It makes the per-oscillator output module the envelope's permanent home, so the engine's per-voice gain point stopped being a temporary VCA and became the real thing in the right place — only its *wiring* is still provisional. And because an oscillator's level **is** its FM/PM modulation index once the mixer matrix exists, enveloping the volume also envelopes the index, so timbre evolves with the envelope. That is standard FM behaviour and usually wanted; the accepted cost is that an oscillator used purely as a modulator has its index enveloped by default, which occasionally is not. See `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`.

### Generator roster

*(settled 2026-10-31)* — Which of the eight generator slots the patch holds, one Bool per slot in `generator_roster`, written only by `GeneratorRoster`.

### Voice pool

*(settled 2026-10-31)* — The fixed set of notes every generator renders against, owned by `VoicePool`, so voice N is one note in every generator.

### Channel

*(settled 2026-10-31)* — One of the eight mixer channels, each a stereo output bus feeding its own Audio In.

### Matrix slot

*(settled 2026-10-31)* — One of the eight fixed inputs M1 to M8 that generators cable into on the OSC tab, and a row of the Mixer Matrix.

### Domain-state entry

*(settled 2026-08-25, built 2026-08-26/27)* — The unit of storage in `DomainStateRegistry`, and **always an array**: a scalar is simply an entry of one element, so there is no second species to maintain. One entry is one thing the modulation router can target, one thing serialization writes as a single blob, and one thing a version counter tracks — which is why 512 harmonic amplitudes are *one* entry rather than 512, and why `HarmonicEditor` will register two or three watches where it registers 1,024 APVTS listeners today. See `docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`.

### Drawable curve

*(settled 2026-09-13)* — One `DrawableCurve` over a three-lane domain-state entry: a handful of points on a normalised 0..1 axis, each carrying its position, its value and the `EnvelopeCurve` bend of the segment leaving it. It is the shared type, not one effect's — the remap insert and the LFO are two consumers of the same arithmetic, which is what stops the drawn line and the applied values being produced by two implementations. The type carries 32 points of storage; an instance carries a **capacity** it reads from its own entry's element count, so a curve loaded from a sixteen-point entry refuses a seventeenth point rather than growing past what can be written back. **A drawable curve is not a transfer function**: it maps a position to a value, and what a position and a value mean belongs to the consumer — which is exactly the distinction the entry below is about.

### Modulation chunk

*(settled 2026-09-13)* — The fixed number of samples every modulator advances at once, and so the granularity every modulated value moves at. `Constants::modulationChunkSamples`, 32, which is 0.7 ms at 44.1 kHz. The grid is anchored to a counter the render owns rather than to the host's block, and that is the whole point: a preset renders bit-identically at any buffer size, so a null-test baseline stays valid across hosts. Advancing once per host block would make a baseline true only at the block size it was recorded at. Set it to 1 for genuinely sample-accurate modulation — nothing in the router assumes a chunk longer than one sample, so lowering it changes cost and not behaviour.

### Modulation target

*(settled 2026-09-13)* — One value the router can drive, identified by a **frozen number** from `ModTarget`. An assignment is serialized as that number, so the numbering is authored by hand and never derived from declaration order, parameter order or a hash — each of those is something a refactor may change, and changing one would repoint saved patches at different controls rather than failing. New targets append and a removed number is retired for good. A target names a **whole value, never one element of an array**: the harmonic arrays are permanently excluded, because a target per partial would exhaust the assignment cap after three of them, and harmonic-domain modulation reaches them through the insert slots' own parameters instead.

### Assignment

*(settled 2026-09-13)* — One wire: a source, a target, a signed depth in the target's normalised space, a bipolar flag and an enabled flag. All of them live in one domain-state entry addressed as (index, lane), capped at `Constants::maxModulationAssignments` (128) and kept a contiguous prefix. One flat array rather than a list per source or per target, because an assignment is a pair and neither half owns it — a list per source could not answer "what drives this target" without walking every list, and the reverse has the mirror problem. Assigning the same pair twice **adjusts** rather than adding a second wire, which is what makes an armed drag move its own modulator instead of stacking duplicates.

### Voiceless read

*(settled 2026-09-13)* — What a consumer with no voice of its own gets when it reads a modulated value: the **last-triggered voice's** value, held in the extra column each target's row carries beyond `maxVoices`. The harmonic cook and the UI's on-control marker are the two consumers that need it. On a chord it is one voice's modulation standing in for all of them, which is wrong in exactly the way a single shared harmonic spectrum is already wrong — the same compromise, not a new one, and it is resolved by the same change that gives voices their own spectra.

### Handle

*(domain state; settled 2026-08-25)* — An opaque, permanently valid reference to one domain-state entry, resolved **once** from a string ID and then kept. It is an index, not a pointer: entries are fixed at construction, so nothing can invalidate one. Its purpose is that no path reaching the audio thread ever looks a value up by name — `DomainStateRegistry::resolve()` is the one string operation on the class and is message-thread only. A default-constructed handle is invalid, and every accessor answers benignly rather than asserting when given one, so a stale UI handle cannot fault the audio thread.

### Stride

*(domain state; settled 2026-08-25)* — How many floats make **one logical element** of a domain-state entry, so a value is addressed as `(element, lane)`. A breakpoint curve is one entry of N points at stride 3 (position, value, tension) rather than three parallel arrays plus a length that nothing enforces — the count cannot desync from the data because there is only one count. It exists because the obvious alternative, a struct per element, is not workable: a 12-byte `std::atomic` is not lock-free on MSVC, falls back to a mutex, and therefore cannot be read on the audio thread at all. The stride keeps storage as plain atomic floats while giving the grouping a struct would have given.

### docs_old/

Superseded snapshots of docs that have been renamed out of `docs/` (via `git mv`) once outdated. Never read or rely on content in `docs_old/` without asking first — treat it as historically interesting, not authoritative; using it unchecked risks "old doc poisoning" (acting on stale decisions that were later revised).

### lessons.md

(`docs/lessons.md`) — Running log of discoveries, bugs, and decisions, one entry per heading. Managed via `scripts/manage_lessons.py`.

### structure.md

(`docs/structure.md`) — Annotated ASCII tree of the project's file structure, kept in sync whenever files/folders are added, moved, renamed, or deleted.

### conventions.md

(`docs/conventions.md`) — Single source of truth for established architecture, code-style, and UX conventions (this file's sibling).

### plugin-vision.md

(`docs/plugin-vision.md`) — The overall architectural vision for Addictive (signal chain, oscillator types, modulation systems, UI layout, dev priority stack). Reference it when producing implementation plans to keep new work aligned with the long-term direction.

### docs/plans/

One dated markdown file per planning session (`YYYY-MM-DD_short-name.md`), holding the concrete implementation plan being executed. **Actively lifecycle-managed**: at most 1–2 plans exist here at once, exactly one is "the active plan" at any point in a conversation, and adding to "the plan" unprompted means adding to that one — see `CLAUDE.md`'s "Plan & overview lifecycle". A finished plan moves to `docs_old/plans/`. While a plan is actively being implemented, out-of-scope bugs or loose ends noticed along the way (e.g. something unrelated that crashes, a pre-existing inconsistency not worth derailing the current step for) get appended to that plan's own file under a trailing "Known issues" section, rather than into `docs/lessons.md` — keeps them attached to the context they were found in, and feeds directly into designing whichever plan comes next.

### docs/overviews/

Dated codebase snapshots and code-review reports (`YYYY-MM-DD_description.md`), produced after major sprints or review passes. Unlike `docs/plans/`, nothing here is an actionable spec meant to be implemented directly — it's informational: current-state analysis, or forward-looking synthesis (e.g. `2026-07-04_future-architecture-snapshot.md`) not yet decided in a planning session. **Managed less strictly than `docs/plans/`**: no active/passive distinction, no count cap, and moved to `docs_old/overviews/` manually by the developer rather than automatically on completion. Long-term/architectural considerations noticed while implementing a plan get appended to whichever overview fits best (see `CLAUDE.md`).

### docs/human-documentation/

Per-file design-reasoning docs mirroring `src/`'s folder structure 1:1 (including the `src/` segment itself), e.g. `src/Graphics/Components/HeaderComponent.h/.cpp` → `docs/human-documentation/src/Graphics/Components/HeaderComponent.md`. Captures *why* a file is built the way it is (alternatives considered, constraints, open friction with `plugin-vision.md`) — not what the code does, which well-named identifiers already show. See `docs/human-documentation/_process.md` for the full template and process; also see **Module doc** below.

### Amount target

*(modulation, built 2026-10-24)* — The modulation target for a Mod Matrix strip's global amount, numbered `X + amountTargetOffset` for target X.

### Mod Matrix card

*(modulation, built 2026-10-28)* — One modulated target's on-screen card in the Mod Matrix, the strip entry element it is drawn from.

### Add-modulator card

*(modulation, built 2026-10-28)* — The "+" under a Mod Matrix card's last block that adds a modulator to that card.

### Add-parameter card

*(modulation, built 2026-10-28)* — The "+" right of the Mod Matrix's last card that adds an empty card for a chosen parameter.

### Depth target

*(modulation, built 2026-10-28)* — The modulation target that scales one modulator's depth on one real target.

### Occurrence

*(modulation, 2026-10-29)* — Which copy of one modulator's assignments on one target an assignment is, counted in list order from 0; it numbers the copy's depth target.

### Strip entry

*(modulation, built 2026-10-24)* — The domain-state element holding one modulated target's Mod Matrix bypass and global amount.

### Module doc

(`_module.md`) — A doc placed at a subsystem's folder root (e.g. `docs/human-documentation/src/Graphics/Configs/_module.md`) capturing design reasoning shared across every file in that subsystem, so it isn't restated (and left to go stale) in every per-file doc. A per-file doc links up to the relevant module doc instead of repeating shared architecture.

### activeHarmonicCount

Per-note count of `OvertoneEngine` harmonics currently below Nyquist for that note's current (tuned) frequency; recomputed only when the note is retuned, never per-sample. Both `renderSegment()` and `retuneHarmonics()` treat it as a strict *prefix*: harmonics `0..activeHarmonicCount-1` are all valid and contiguous, which is what makes the per-sample generation loop branch-free and SIMD-ready. See `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`, Chapter 3.

### PitchUpdateStrategy

(`ParameterConfigs::PitchUpdateStrategy`) — Which cadence `OvertoneEngine` uses to push a freshly-read tuned frequency into an already-sounding note's DSP state: `SampleAccurate` (every sample, gated by a dirty-check) or `Periodic` (every `pitchRetunePeriodSamples` samples). A flat inline switch, not a Manager — see `docs/conventions.md`'s matching entry for why. See `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`, Chapter 5.

### Read cost vs. apply cost

In `OvertoneEngine`, *reading* a tuning parameter (a cached `std::atomic<float>*`) is effectively free; *applying* it to DSP state (`retuneHarmonics()`'s `cos()`/`sin()` calls, one-plus per active harmonic) is the actual cost center. `PitchUpdateStrategy`'s dirty-check exists specifically to skip the apply side, not the read side, when nothing has actually changed. See `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md` Appendix D for the measured cost breakdown.

### Harmonic kernel

The function that steps a voice's harmonic recurrences over one segment; `HarmonicKernels::select()` picks the AVX2+FMA one or the SSE2 fallback once, in `prepareToPlay()`.

### Harmonic reactivation

In `OvertoneEngine`, a harmonic crossing back *into* range after having left it (below Nyquist again, or — with `frequencyOffsetAliasingEnabled == false` — back above 0 Hz) is never treated as a coefficient-only swap; its DSP state (`lastSample`/`secondLastSample`) must be freshly derived, since the old recursion state is stale, not paused. See `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`, Chapter 4 and Chapter 6 §6.6.

### Phase accumulator

(`ActiveNote::phaseAccumulator`) — A per-harmonic running phase (radians), advanced on every retune using only cheap arithmetic (no trig), for all 512 harmonics regardless of whether they're currently active. Exists so a dormant/silenced harmonic's reactivation phase is exact — derived from its true frequency path while it was inactive — rather than approximated from elapsed note-on time. See `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`, Chapter 6 §6.6 (which replaced an earlier, tested-and-insufficient elapsed-time approximation, §6.5).

### Tension / shape

Two names for the **same number**: how much a curved envelope stage bows away from a straight line, stored as the height its curve reaches at its own midpoint (inverted). **Tension** is the user-facing name and the parameter name (`ampEnvAttackTension`); **shape** is the maths-facing name and the argument name (`EnvelopeCurve::apply(phase, shape)`). Range `(0,1)`, clamped to `[0.001, 0.999]`, where `0.5` is exactly linear, lower bulges upward and higher sags.

The split is deliberate rather than drift — a tension is what you adjust, a shape is what the arithmetic takes — but it is one concept under two names, so expect to meet both. Only stages that curve have one: attack, decay and release. Hold and sustain are flat by definition, so there is no curve to bend and no parameter for it.

### Anchor AHDSR

The always-present, per-voice amplitude envelope every note passes through — "global" in identity only; it *is* the per-voice VCA. Fixed in place: it cannot be deleted or reordered like a modulator card, which is why it is rendered in the modulator panel's own chrome colour rather than in a modulator type-colour. Because its limitations become the instrument's limitations, it carries five stages including Hold rather than the usual four. Its parameters are prefixed `ampEnv`, which distinguishes it from the added envelopes, numbered `env1` to `env8`.

### Envelope (modulator)

An added per-voice AHDSR modulator, up to eight per patch, shaping whatever it is assigned to and never the note's volume unless assigned there; its sustain is a percentage defaulting to 0, where the Anchor AHDSR's is decibels. See `docs/plugin-vision.md` §4.5 "Dynamic modulators".

### Visible span

How much time the envelope graph's horizontal axis covers, in milliseconds — the field `visibleMs`, started from the config's `defaultVisibleMs` (2000 ms) and changed only by the scrollbar's zoom handles and by the **fit action**. It is the graph's entire axis model: there is one scale, `visibleMs / timeWidthPx`, and durations are always drawn to true relative size. A 2 ms attack really is drawn 250 times narrower than a 500 ms decay.

It is stored as a *time span* rather than as a millisecond-per-pixel on purpose. A ms-per-pixel depends on the widget's width, so a stored one silently changes meaning when the card is resized; a span does not.

The accepted cost is that a very short envelope's handles overlap and only the first is grabbable — which is what the fit action is for.

**Zoom anchors at time zero while the view starts there, and at the pointer once it does not** (2026-08-23). Attack is drawn first, at the left edge, so a pointer-anchored zoom pushes it off-screen — and it is the stage a user is most often looking at while editing. Anchoring at the origin keeps it visible. The predicate is deliberately `viewStartMs <= 0` rather than "some of the attack is on screen": the latter would have to *move* the view back to zero to honour itself, so a zoom after a partial scroll would jump sideways. This way a zoom either holds the origin or holds the pointer, and never moves the view unexpectedly.

**Shift+wheel scrolls the axis**, by `panStepFraction` of the visible span per notch, clamped at time zero. It exists because the anchoring rule needs it: holding the origin is only tolerable if there is a deliberate way to leave the origin. Ctrl refines either gesture.

**A scrollbar under the graph shows and drags the same span** (2026-08-23). Its track is the envelope's own total, *stretched* to `viewStart + visibleMs` whenever the view has gone past the end — so the view never gets dragged back inside a shrinking extent when a stage is shortened. The bar holds no copy of the view: the graph publishes it through `getViewRange()`/`setViewStart()`/`onViewChanged`, and the card wires the two together in one direction each.

### VCA seam

The single multiplication in `OvertoneEngine::renderSegment()` where each voice's harmonic sum is scaled by that voice's `AhdsrEnvelope` value. Named because it is a **seam**, not a design: it is one commented line to delete, and nothing else in the audio path knows the envelope is there.

**It exists against the stated architecture, knowingly and for a bounded period.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §6.1 says the amplitude envelope reaches the signal through the modulation router targeting mixer output, exactly like every other modulator — no bespoke hardcoded VCA path. That router does not exist yet, and the alternative was shipping an envelope that was fully editable and permanently silent. So the violation is real, deliberate, and time-boxed.

Keeping it to *one* multiplication at *one* point is the whole discipline of it: threading envelope reads through the harmonic loop would have spread it across the hottest code in the plugin and turned its eventual removal into a refactor instead of a deletion.

### Fit action

The envelope graph's one-shot "make the envelope fill the axis" button: sets the **visible span** to the envelope's own total (`attack + hold + decay + release`) and scrolls back to zero. Nothing is toggled and nothing is remembered, so the next parameter change does not re-fit.

**It is an action, not a mode** (changed 2026-08-23). The graph originally had two view modes — an absolute one and a *fit* one that floored every stage at a grabbable width — but with no zoom pinned, the absolute default derived its scale on every repaint so the envelope exactly filled the width. That is auto-fit under another name, and it made four 0.1 ms stages look like the longest thing on the graph. Collapsing to one authored zoom fixed it, and took `ViewMode`, `fitWidths()`, `minStageWidth` and the rate-vs-positional drag split with it. Horizontal dragging is now positional everywhere.

So the action is not a convenience: at an ordinary zoom, sub-millisecond stages sit within a fraction of a pixel of each other and only `AttackEnd` can be grabbed. Pressing fit is what rescales them apart and makes the other three editable at all.

Its button is deliberately **not** the padlock icon — that glyph is reserved for state preservation, and one symbol may not carry two unrelated meanings on the same interface. It carries `frame-corners`, permanently: an action has one meaning, so there is no second glyph to swap to.

### Computed view vs. measured view

The waveform display's two kinds of content, and the distinction governs what each one can be trusted to
say. A **computed** view is a pure function of the patch's own settings — it needs no note, no sample
rate and no audio thread, it is correct before a note has ever been played, and it is the only kind that
can carry a screenshot baseline. A **measured** view samples the generator's actual output, so it needs a
lock-free audio→UI path that does not exist yet.

**The gap between them is a real source of misreading, not a technicality.** The computed view ignores
everything downstream of the harmonic arrays: the output module's level, mute and polarity, the amplitude
envelope, and every modulator. **A patch drawn at full height can be silent**, and that is correct for a
settings-derived preview. Three views are planned — computed waveform, measured waveform, measured
spectrum — and only the first is built. There is deliberately **no computed spectrum**: an Hz axis needs
a fundamental, and with no note sounding there is none. See `docs/plugin-vision.md` §22.8.

### Normalised vs. absolute scale

The waveform display's two vertical scales, and each is defined by what it refuses to tell you.
**Normalised** divides the trace by the current cycle's own peak, so shape stays readable at any level —
and two patches at different levels draw identically. **Absolute** divides by a fixed reference chosen so
the **default sawtooth fills the view exactly**, so level becomes comparable between patches.

The reference is **computed** from the harmonic arrays' declared defaults, never authored, so the claim is
true by construction rather than by a constant that decays. Absolute deliberately **does not clamp**: a
patch louder than the reference draws overflowing the box, because that overflow is the information the
mode exists to give. Overflow is common rather than exceptional — the default patch's alternating phases
keep its own peak down near 1.24, so a handful of near-aligned partials exceeds it easily.

### Init preset

The plugin returned to its declared defaults: **both** halves of its state, since parameters and
domain state are stored in entirely separate places and a reset that walks one of them leaves a
plugin whose UI reads default and whose sound does not. Reached from the preset browser's hamburger
menu; implemented as `AddictiveAudioProcessor::resetToDefaultState()`, which is the only class that
knows there are two halves and which order they go back in.

**It is not a persistence change, and the distinction matters because the finding that produced it
read like one.** Session state surviving a reboot in the standalone build is JUCE's own
`StandalonePluginHolder` writing to a settings file, not project code — and the developer chose
deliberately to **keep** it for its debugging value (2026-09-03). Disabling it was the rejected
option, not a deferred one.

### Insert slot / locked slot

*(OvertoneGenerator lower bar, designed 2026-09-05, not yet built)* — The lower bar draws **six** slots.
Five are **insert slots**, each either empty (a grey "+" dummy the signal passes straight through) or
holding one harmonic effect. The sixth is the **locked slot**, which holds the generator's basic phase
and harmonic-count controls, cannot be emptied or swapped, and sits **leftmost — meaning last in signal
order**, because the chain flows right → left before turning up into the tuning and harmonic components.
See `docs/plugin-vision.md` §22.8.

### Parameter set (effect instance)

*(Effects Patcher, designed 2026-10-16, not yet built)* — One effect instance's own named parameters (`reverb3_decay` is reverb set 3), kept by that instance for life and freed for the next instance of its type when it is deleted. See `docs/conventions.md` → "A dynamic system's instances keep their parameter set by creation order".

### Instance cap

*(Effects Patcher, designed 2026-10-16)* — The maximum number of instances of one effect type in a patch (8 for now), which is also how many parameter sets that type pre-allocates.

### Tonality

*(Reverb effect, designed 2026-10-16)* — A set-and-forget choice inside a reverb mode that sets internal colour, decay-curve shape and early-reflection character without moving any visible parameter; each mode has its own tailored list.

### Parameter block (harmonic inserts)

*(designed 2026-09-05; the parameters and the topology state built 2026-09-05)* — `osc1_ins2_*` names a
**block**, which is an *identity an effect owns*, **not a position in the chain**. Chain order is separate
domain state: an ordering list over block ids. The distinction is the whole reason drag-to-reorder is
automation-safe — reordering permutes the order list and touches no parameter, so an automation lane keeps
pointing at the effect it was drawn for. Contrast §4.3's patcher, which uses a **claimed pool** instead,
because its canvas placement is unbounded where this topology is a fixed 5-per-oscillator grid.

There are **five blocks per oscillator and eight parameters each** — three depths (volume, phase, ratio)
plus five generic values an effect maps its own controls onto. All five exist whether occupied or not,
because a host fixes its parameter count at instantiation; the IDs carry `osc1_` from the first release
because renaming later breaks saved automation. See `docs/plugin-vision.md` §22.8 and §23.

### Harmonic insert

*(harmonic chain, Overtone; the abstraction built 2026-09-05)* — One harmonic effect: a transform over
the three harmonic arrays, run inside the engine's shared cook. `HarmonicInsert` is deliberately the
narrowest interface that can still be an effect — it receives the arrays, its three depths and its five
generic parameter values, and transforms the arrays in place. It reads no parameter, resolves no
handle, and knows neither which [block](#parameter-block-harmonic-inserts) it occupies nor what runs
before or after it; all of that is the chain walk's business, and none of it is something an effect can
get wrong if it cannot see it.

**Neutrality at zero depth belongs to the walk, not to the effect.** A block whose three depths are all
zero is skipped outright, so placing an effect cannot change the sound until a depth is raised — which
is what keeps recorded null baselines valid — and an effect cannot implement its own no-op incorrectly.

**The library held nothing until the remap insert landed on 2026-09-06.** The chain walk is still
exercised by `StubHarmonicInsert`, a
test-only effect that is deliberately non-commutative so that an ordering bug cannot hide behind
operations that commute.

### Pop-out editor / detach-in-place

*(floating windows; pop-out built 2026-09-05, detach-in-place NOT built)* — Two different features that
§22.3 and §4.3 both call "floating", and only one of them exists.

A **pop-out editor** opens a *second, larger* presentation in a floating window while the compact face
**stays in its slot**. That is what shipped, and it is what the remap insert needs: a curve drawn in a
compact slot gets 0.36 px per harmonic.

**Detach-in-place** would take a panel *out* of its layout and float it, leaving a gap behind. It is
not built. An insert that detached would leave a hole in the very signal-flow diagram the chain bar
exists to draw — so pop-out was the only one the chain could use. §22.3 promises detach-in-place for
the Modulator Panel and that promise is still unmet; the [floating layer](#floating-layer) is reusable
for it, so adding it later is a feature rather than a rewrite.

**`PanelComponent::setFloating(true)` is neither of them.** It restyles the header's bars and nothing
else; setting it on a laid-out panel does not detach that panel.

### Floating window

*(floating windows; built 2026-09-05)* — `FloatingWindowComponent`: a `PanelComponent` hosting
arbitrary content, dragged by its title bar and resized from a bottom-right grip, living in the
[floating layer](#floating-layer). It sets `PanelComponent::setFloating(true)`, which is what that
flag was always for — the header draws its floating bar style rather than its docked one.

**Content is composed, not inherited.** An editor knows nothing about windows, so the same content
stays reusable in another host.

**Its close button REQUESTS a close rather than performing one.** `PanelComponent::close()` detaches
and deletes the panel, which would destroy the window while the layer that owns it still held a
pointer — and doing it inside the button's own click is the shape of the plugin's only crash bug. The
layer defers the close through an `AsyncUpdater`.

**A drag starts on the title bar itself** — not on its buttons (dismissing a window would otherwise
also move it) and not on the hosted content (which would drag the window out from under the pointer).
A press *anywhere* still raises the window, because clicking one is what says "work in this one".

### Floating layer

*(floating windows; built 2026-09-05)* — `FloatingLayerComponent`, the transparent overlay covering the
whole plugin editor that every floating window lives in. **One owner**, rather than each window
parenting itself to whatever opened it: z-order, cascade placement and bounds clamping are answerable
in one place only if one object holds them all, and — the decisive argument — a window parented to its
opener dies when that opener is rebuilt, which an [insert slot](#insert-slot-face) does on every
occupant change.

**Mouse-transparent for itself, opaque for its children.** Backwards, the entire plugin becomes
unclickable.

**A window belongs to an OWNER and is CLOSED when that owner is destroyed or stops being visible.**
That is how a floating editor disappears when its tab does — the tabs are panels toggled with
`setVisible()` — and the layer names no tab, so the same rule covers an owner that went away for any
other reason. Closed rather than hidden, because the developer settled that it does **not** come back
on returning to the tab: *"hide with the tab, no restore on return."*

**`juce::Component::isShowing()` is the wrong predicate for that** and was the first implementation: it
requires a window *peer*, so it is false in every headless render and would close every open window
during a screenshot pass.

**Clamping keeps the TITLE BAR inside the editor, not the frame** — clamping the frame makes a window
larger than the editor unmovable, and clamping nothing lets a user lose one off-screen. Geometry is
session state and is never written to a preset.

### Chain reorder

*(harmonic chain, Overtone; built 2026-09-05)* — Moving an insert to a different place in the chain.
Two paths, and neither is a lesser version of the other: **drag** a slot's header, or **right-click**
it and choose "Move left" / "Move right". Both permute [`osc1_chain_order`](#chain-occupant--chain-order)
and write **no parameter at all**, which is what keeps a producer's automation pointing at the effect
it was drawn for.

**Screen slot and chain position are MIRRORED.** Position 0 is first in signal order and therefore
**rightmost**; screen slot 0 is the **leftmost** and holds the locked slot. So a block at position `p`
is drawn at slot `slotCount - 1 - p`. Writing that conversion as the identity reverses the entire
chain with nothing on screen to say so.

**A drag starts on a header and nowhere else** — the face below it is full of controls that own their
own drags, and an empty slot has no header at all, which is what makes it ungrabbable. The drop
target is the slot under the **pointer**, not under the dragged face's centre: reconstructing that
centre needs a grab offset and a slot width, and the two round in opposite directions. Releasing
outside the bar cancels. Every insert slot is a valid drop position, empty ones included.

**"Move left" is position + 1**, because the chain runs right to left. Moves past either end are
no-ops rather than wraps.

### Insert slot face

*(harmonic chain, Overtone; built 2026-09-05)* — What an [insert slot](#insert-slot--locked-slot) draws.
Two states, and **both are painted rather than built where nothing needs to be interactive**:

- **Empty** — a "+" glyph and *no child components at all*, header included. A slot holding an
  invisible control would still take the click meant to open the picker, and there would be something
  to destroy every time an effect is placed.
- **Occupied** — three bands: a header carrying the effect's name, its three
  [target toggles](#target-toggle) and its remove button; a preview band showing the effect's own
  picture of what it is doing; and a depth row of one draggable per reachable target. The preview
  absorbs every pixel of vertical slack and is the click target that opens the
  [pop-out editor](#pop-out-editor--detach-in-place); the header carried a caret for that until
  2026-09-10, when two controls for one action stopped being worth 18px of an 18px strip.

**A target the effect cannot reach is painted, not disabled.** Nothing in the widget library has a
disabled state, and adding one would mean a fourth state on every config that has colours; a control
that exists but ignores clicks is also one a later change can re-enable by accident.

**The header's X empties the slot rather than closing the panel.** `PanelComponent` wires it to its own
`close()`, which detaches and deletes the panel under a non-editor parent — so the slot rewires that
callback in its constructor, and the rewiring is load-bearing.

**The picker anchors on the whole slot.** `MenuListComponent` sizes its columns from its anchor, and a
narrow anchor is what once collapsed every row of a menu to "...".

### Title-bar accessory

*(presets, built 2026-10-23)* — A component a window's content owns and puts in that window's title bar, docked or detached, such as an effect window's preset browser.

### Target toggle

*(harmonic chain, Overtone; built 2026-09-05)* — One of the three latching switches on an insert slot'''s
face, one per target (volume / phase / ratio). Stored as `osc1_chain_target_enable`, the layout'''s first
**strided** domain-state entry: five blocks of three lanes, because the three are one control group a
face redraws together rather than three independent values.

**A disengaged target'''s depth reaches the engine as exactly zero while its parameter keeps the value
the user set.** That survival is the entire argument for a toggle over "just set the depth to 0" — it
is what makes an A/B non-destructive. Exactly zero matters: the [chain walk](#chain-walk)'''s skip is an
equality test, so a block with all three targets off must be indistinguishable from one at zero depth.

**They default to ENGAGED**, the second entry in the layout that defaults to true. A freshly placed
effect is already inert because its depths are zero; defaulting the toggles off as well would mean
raising a depth did nothing until a second control was found and switched, which reads as a broken
control rather than as a safety. Removing an effect re-engages all three.

### Insert description / insert library

*(harmonic chain, Overtone; built 2026-09-05)* — Everything the UI may know about an effect **type**:
its name, which targets it can reach, whether it has an expanded editor, and what its generic
parameters are called. All four are type-level facts held in `InsertDescription` and reached through
the `InsertLibrary` interface — **never from a `HarmonicInsert` instance**, because the engine owns
every instance privately and runs it on the audio thread, so nothing on screen can hold one to ask.
The metadata lived on the insert interface for exactly one chapter before that proved unreachable.

`InsertLibrary` is an interface rather than a direct call into the shipping library for two reasons:
the shipping library is empty until the remap insert, so a face written against it could never be
shown occupied and would go unverified; and a slot should depend on "a library", not on "the library".

### Chain walk

*(harmonic chain, Overtone; built 2026-09-05)* — The middle stage of the engine's cook:
`OvertoneEngine::cookHarmonicArrays()` walks the chain **by position**, reading which block sits at
each one, applies every occupied block whose depths are not all zero, and then applies the locked slot.
Walking the blocks instead and asking where each sits would give the same answer only while the order
list is a permutation, and a preset written by another build is not obliged to respect that — so an
entry naming no real block is skipped rather than indexed.

A pure static rather than a method, for the same reason `tunedSemitoneOffset()` is one: the cooked
arrays are private and nothing reports them, so handing the arithmetic its inputs directly is the only
way to assert what the chain actually did.

### Chain occupant / chain order

*(harmonic chain, Overtone; built 2026-09-05)* — The two domain-state entries holding the insert chain's
topology, five elements each. **`osc1_chain_occupant`** says which effect type sits in each
[block](#parameter-block-harmonic-inserts), where **0 means empty** rather than meaning the first effect
type — one value carrying both "is anything here" and "what is here", so there is no separate occupied
flag to fall out of sync. **`osc1_chain_order`** holds *block indices* in processing order, right to left;
element `p` says which block is processed at position `p`.

Both are domain state rather than automatable parameters because they are topology, not values: there is
no meaningful continuous range between one effect type and another for a host to sweep. The order array's
invariant is that it stays a **permutation** of 0..4 — a duplicated index would process one effect twice
and silently drop another — and nothing at the storage layer enforces it, so the unit suite does.
`HarmonicChainState` is the one implementation that writes either of them.

### Cooked arrays / per-voice tail

*(OvertoneEngine, designed 2026-09-05, not yet built)* — The two stages the harmonic-insert chain runs in.
The **cook** transforms the three harmonic arrays once for all voices, recomputed on the audio thread by a
dirty check when any chain input changes — the same pattern `tuningValuesChanged()` already uses. The
**per-voice tail** is the work that cannot be shared because it differs per note: phase randomization
today, phase advance if it is ever built. The split is not an optimisation, it is a correctness boundary
— anything per-note placed in the cook would make every note identical. See `docs/plugin-vision.md` §22.8.

### Pop-out editor vs. detach-in-place

*(floating windows, designed 2026-09-05, not yet built)* — Two different features that §22.3 and §4.3 both
call "floating". A **pop-out editor** opens a *second, larger* presentation in a floating window while the
original stays in its slot — what an insert needs, since a detached slot would leave a hole in the very
signal-flow diagram the bar exists to draw. **Detach-in-place** is a laid-out panel *leaving its slot* and
becoming draggable — what §22.3 means for the Modulator Panel, and what `PanelComponent::setFloating()`
implies today. Only the pop-out is being built; both share one overlay layer, so the other stays cheap to
add. See `docs/plugin-vision.md` §22.3 and §22.8.

### Phase Cycles

*(overtone, 2026-10-29)* — A remap slot's toggle that turns its phase offset into a start delay of whole harmonic cycles instead of a wrapped phase.

### Remap insert vs. Remap modulator

*(insert built 2026-09-06; modulator not yet built)* — **Same word, unrelated curves**, and the collision
is why this entry exists. Both are drawn on a [drawable curve](docs/glossary.md#drawable-curve), which
is the shared type and carries no opinion about either axis; what follows is what the two consumers make
of it. The **remap insert** (§22.8) is *index-domain*: X is a position on the harmonic
axis — logarithmically, so harmonics 1..22 occupy the left half — and Y is what the harmonic at that
position receives. It multiplies volume, offsets phase or multiplies ratio, each at its own depth. The
**remap modulator** (§22.6) is a *transfer function*: X is an incoming modulation value, Y is the outgoing
one. Neither is a generalisation of the other, and a session that assumes one shape while reading about
the other will design the wrong component. The type they share is named for what it is rather than for
either of them, which is what the 2026-09-13 rename of `RemapCurve` to `DrawableCurve` was for.

The insert's own three targets each have a **different neutral value** — volume is neutral at 1 because it
multiplies, phase at 0 because it offsets, ratio at 0.5 because its map is `exp2(2c - 1)` and is centred
on unity. That is not an inconsistency: depth lerps between untouched and fully applied, so every target
is untouched at depth 0 whatever the curve says. The stored default sits at volume's neutral, because
volume is the target a remap is reached for first.

### Timebase

*(LFO; settled 2026-09-13)* — What an LFO's rate is **counted in**: `Hertz` reads the rate parameter
directly, while `Beat`, `BeatDotted` and `BeatTriplet` read a division of the host's tempo. It is
deliberately orthogonal to [trigger mode](docs/glossary.md#trigger-mode) and named so the two cannot
be confused — a timebase decides how long a cycle is, a trigger decides where its phase starts, and
all twelve combinations are meaningful. Stored as a number, so the order is frozen; Keytrack and Note
Length are the expected next two. A synced rate names its division as an **index** into
`LfoTiming::divisionQuarters`, which is why that table is frozen too: inserting an entry in the
middle would repoint every saved patch at a different tempo.

### Trigger mode

*(LFO; settled 2026-09-13)* — Where an LFO cycle's **phase starts**: `Note` gives each voice its own
phase, restarted at that voice's note-on; `Free` runs one shared phase from the start of the render;
`Transport` derives the shared phase from the host's bar position, so the cycle is locked to the
timeline; `Envelope` plays one cycle per voice from its note-on, then holds the curve's end. The source holds a per-voice phase **and** a shared phase at all times and the mode selects
which a voice reads rather than which exists — so switching mode mid-note never has to build state
that was not being kept. `Note` and `Envelope` are the only modes in which the source reports itself per-voice.
A stopped transport falls back to the shared accumulator rather than freezing, because an LFO that
stops when the transport stops is indistinguishable from a broken one.

### Type accent

*(settled 2026-09-13)* — The one colour that identifies a **modulator type** wherever it is
referenced: on its card's outline today, and on an assignment's chip once the assignment UI exists.
Each type owns one `ModulatorAccent_*` role, and every surface that marks that type points at the
same key rather than holding a matching copy — which is what stops the card and the chip drifting
apart. Distinct from the anchor envelope's **protection cue**, which is the opposite move: that card
borrows the modulation panel's own chrome roles so it reads as part of the frame rather than as a
removable card, and a card that *can* be reached and edited must not borrow it.

### Armed modulator

*(settled 2026-09-13)* — The modulator a chip on the assignment bar has put into assign mode. While
one is armed, a **plain drag on any modulatable control assigns it** rather than moving the value —
which is what makes assigning one gesture rather than a menu and a drag. Arming is a **mode the user
enters and leaves**: a chip click toggles it, Escape leaves it, and so does a press anywhere that is
not a control or a chip. At most one modulator is armed at a time, and arming also sets
[modulation focus](docs/glossary.md#modulation-focus). It lives on `ModulationUiState`, which the
editor owns — never a singleton, because two plugin instances in one host would otherwise share it.

### Modulation focus

*(settled 2026-09-13)* — The modulator every on-control display is currently showing. **Distinct from
[arming](docs/glossary.md#armed-modulator), and that separation is the point:** arming is a mode, focus
is just which modulator you are looking at, and it **survives disarming** — so finishing an assignment
does not blank every overlay on the interface. Arming sets focus; nothing sets arming but the user. A
control drives what it shows from the focused modulator's own assignment on that control, so a control
that modulator does not drive shows nothing even while another modulator drives it.

### Armed drag

*(settled 2026-09-13)* — The gesture that creates an assignment: with a modulator armed, drag any
modulatable control and the vertical distance becomes the **signed depth**, in the target's own
normalised space. It is measured from the press point rather than accumulated, so returning the
pointer returns the depth. Dragging a control the armed modulator **already** drives adjusts that one
entry rather than stacking a second, because the router refuses a duplicate source/target pair. Alt
held during it writes a **bipolar** assignment; Ctrl refines it, exactly as it refines a value drag.
Contrast the **Shift drag**, which only adjusts an entry that already exists and never creates one.

### Log history

*(built 2026-09-30)* — One plugin instance's bounded log, owned by its processor, which the command window displays. See [`LogHistory`](docs/human-documentation/src/Core/Logging/LogHistory.md).

### Active skin

*(built 2026-09-30)* — The user skin loaded on top of the defaults, remembered in `settings.json`. See [`SkinManager`](docs/human-documentation/src/Graphics/Configs/SkinManager.md).

### Reference skin

*(built 2026-10-03)* — `Default.json` in the skins folder: every default value written out to read and copy from, installed when missing; loading Default resets to the built-ins rather than reading it.

### Keyboard navigation mode

*(settled 2026-10-04)* — The state the preset menu's "Keyboard Navigation" checkbox switches: while on, navigation keys and the ring work and a click lands in adjust mode; while off, neither does.

### Keyboard strip

*(designed 2026-10-03)* — The always-visible performance strip along the editor's bottom: wheels on the left, keys in the middle, voice and scale sections on the right. See `docs/plugin-vision.md` §4.7.

### Target path

*(modulation UI, 2026-10-29)* — Where a modulation target sits (top folder, owner, groupings, its own name), shared by the add-parameter menu and a Mod Matrix card's name.

### Mod Matrix strip

*(modulation UI, built 2026-10-24)* — One modulated parameter's column on the Assign tab: its modulators, its bypass and the amount scaling them together.

### Mod wheel card

*(built 2026-10-03, up to four since 2026-12-06)* — An addable modulator card remapping the keyboard's one mod wheel through its own graph.

### Legato

*(designed 2026-10-03)* — A new note continues the running envelope and modulations instead of retriggering them: in mono the one voice moves, and with more voices it takes over the newest held voice's state; it says nothing about whether the note glides.

### Glide overlap (Always / Overlap)

*(designed 2026-10-03)* — Whether every note glides (Always) or only one that overlaps a held note (Overlap); the hardware term "fingered" was rejected as obscure.

### Scaled glide

*(designed 2026-10-03)* — Glide whose time applies per octave, so a wider leap takes longer.

### QWERTY mode

*(designed 2026-10-03)* — Playing notes from the computer keyboard whenever the editor has focus and no text field takes the key, toggled from the voice section; on by default in standalone, off in the plugin.

### OS window

*(built 2026-10-02)* — A panel hosted in its own top-level window, as opposed to a [floating window](#floating-window) inside the editor. See [`OsWindowComponent`](docs/human-documentation/src/Graphics/Components/Window/OsWindowComponent.md).

### Navigation level

*(built 2026-10-04)* — A bordered panel or card that Page Down steps into and Page Up steps out of; arrows move only among its children.

### Adjust mode

*(built 2026-10-04)* — The navigation state entered with Page Down on an adjustable stop, where arrows change its value instead of moving the selection, shown by the thicker dark-blue ring.

### Console

*(built 2026-10-02)* — The logging and command window, hosted in an [OS window](#os-window) or a [floating window](#floating-window). See [`ConsoleController`](docs/human-documentation/src/Console/ConsoleController.md).

### Kept child

*(built 2026-10-05)* — The one child a minimized panel leaves showing below its header, used by the modulation dock for its assignment bar.

### Manual scope

*(built 2026-10-05)* — The overview anchor a viewer is limited to, showing that manual file and the files nested under it in `contents.md`; empty means the whole manual.

### Bench case

One entry in `tests/audio/bench_cases.json`: a preset, a note schedule and a duration, timed rather than diffed. See `src/Tests/BenchmarkRunner.h`.

### Slot (effects)

*(settled 2026-10-16)* — One fixed place an effect instance can occupy; each type owns one slot per parameter set, so `reverb3` is always the same slot.

### Cable slot

*(settled 2026-10-16)* — One of a node's eight places a cable can attach; a cable's gains, mute and solo belong to its cable slots, not to its row in the cable list.

### Mode cell

*(settled 2026-10-16)* — A per-delay pointer the registry fills once domain state exists, so a Time parameter prints in its instance's time mode.

### Reconcile

*(settled 2026-10-16)* — Rebuilding the effects graph to match the patch; the graph is never edited any other way.

### Cable gain node

*(settled 2026-10-16)* — The zero-latency graph node every cable runs through, carrying its two gains, its mute and solo silencing.

### Effect face

*(settled 2026-10-16)* — An effect instance's fixed-size card on the canvas: header, Visualizer, and its face knobs in a 2×2 grid.

### Node popup

*(settled 2026-10-16)* — The hover panel listing one node's cables, each with this end's gain, mute, solo and delete.

### Node select

*(settled 2026-10-16)* — The canvas's keyboard mode where Up and Down step through one effect's nodes, and Ctrl+L arms an output as a cable's source.

### SVF core

*(settled 2026-10-16)* — The shared zero-delay state-variable filter every Filter and EQ band runs on; its digital response has an exact formula, which is what the curves draw.

### Tonality voicing

*(settled 2026-10-16)* — One tonality's internal colour constants: reflection tone and timing, the tail's two-slope shape, and scales on damping, bass, modulation and diffusion.

### Menu stepper

*(settled 2026-10-17)* — A dropdown with back and forward arrows that step through its leaves, wrapping.

### Window menu

*(settled 2026-10-17)* — The title-bar menu on every floating window, and the strip menu on a detached one, holding Detach or Attach.

### Fader

*(settled 2026-11-01)* — A vertical control whose square thumb travels a filled track, with the knob's gestures.

### Knob cell

*(settled 2026-10-18)* — An effect editor window's knob with its name and draggable value field below it.

### Per-voice insert

*(settled 2026-11-01)* — A harmonic effect whose response is computed per voice every 32 samples, multiplying volume and adding phase.

### Unison copy

A voice's extra harmonic state for one output cell above count 1, drawn from one generator's bounded pool and detuned and panned by its place; `OvertoneEngine::startCopy`.

### Unison style

*(settled 2026-12-05)* — How a unison cell weighs and pans its copies: Standard fades the middle copy or pair against the rest and pans neighbours apart, and Tight, the original sound, fades each copy by its distance from the middle and pans flat left to sharp right; `UnisonStyle`.

### Unison range

*(settled 2026-12-06)* — How many semitones a unison cell's full Detune reaches, 1 to 48, default 1; `MixConfigs::unisonRangeID`.

### Unison spacing

*(settled 2026-12-05)* — How a unison cell places its copies inside the detune range: Linear, Exponential, Inv. Exponential or Random; `UnisonSpacing`.

### Bin menu

The harmonic editor's right-click menu on a volume or phase bar: Type value, Draw mode, Copy, Paste, and the Clear, Shape, Randomize and Transform folders, where Lower and Higher mean the bars below and above the one right-clicked (2026-12-04).

### Draw mode

A harmonic editor state, toggled from the bin menu, in which a left drag paints every bar it crosses instead of dragging one bar (2026-12-04).

### Plugin clipboard

`PluginClipboard`, the plugin's own one-item clipboard shared by every editor in the process; a paste target only accepts the kind it copied from (2026-12-04).

### Paste with modulation

The second paste on every copyable card: besides the settings, it replaces the destination's modulation with the copied object's, mapped onto the destination's own controls; for a modulator that includes the assignments it makes (2026-12-04).
