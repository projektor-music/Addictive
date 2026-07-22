# StateColorConfig Refactor — Research Appendix

Moved out of `docs/plans/2026-07-04_state-color-config-refactor.md` (its Appendix section) into its
own overview so the active plan stays focused on Phases 1–3 (the actual `StateColorConfig` refactor
work). This is an independent research pass, run in auto mode against the current codebase,
`docs/plugin-vision.md`, `docs/conventions.md`, and `docs/overviews/2026-07-04_future-architecture-snapshot.md`
— still left to process (its recommendations haven't yet been folded into `plugin-vision.md`,
`conventions.md`, or new plans, beyond what's noted as already-distributed at the end of this doc).

---

## ⚠ Reconciliation (2026-07-22)

This appendix's code-level and JUCE-API findings (A.1–A.15, B.1–B.11, D.1–D.6) remain **valid and mostly unaddressed** — nothing here is retired. Two sweep-adjacent points have since been settled and are corrected here so the reader isn't misled:

- **License (A.8) is RESOLVED → AGPLv3.** Anywhere below reading "Open source: GPL v3" is superseded: JUCE 8's free tier requires **AGPLv3**, adopted as a deliberate open-source-guarantee choice (full rationale in vision §19; applied per carvable target, §17).
- **Non-drag modulation assignment (A.12) — the gesture is now SETTLED.** A.12 rightly flagged that a drag-only assignment excludes keyboard/accessibility users. The plugin-wide gesture is now the **arm-a-modulator-then-drag-on-a-param** model *with* a full keyboard path (arm from the compact bar → §10-navigate to the target → Enter assigns + opens the per-parameter popup), so the a11y concern is designed in (vision §4.5 I1/I6, §4.6 I5). Any statement below that the assignment method is undecided, or drag-only, is superseded.
- **No change needed: null-testing determinism (A.11)** stays open and correct — it concerns the *random modulator types* (gater/signals/pitcher) needing a stored PRNG seed for baseline stability, which the randomize-action's undo/determinism work (R7) does **not** cover. Keep A.11 as an open item.

---

## Appendix — Autonomous Architecture & Roadmap Review (2026-07-04)

**Not part of Phases 1–3 of the StateColorConfig plan — an independent research pass**, run in auto
mode against the current codebase, `docs/plugin-vision.md`, `docs/conventions.md`, and
`docs/overviews/2026-07-04_future-architecture-snapshot.md`. Scope: (1) sanity-check the
`StateColorConfig` refactor itself, (2) find where today's design patterns stop scaling as the
plugin grows toward the full vision, (3) find sound-design blind spots in `plugin-vision.md` itself,
(4) find performance risk in the vision's most expensive planned features, (5) sketch the
module/submodule breakdown and design themes the future backend will need. Two background research
agents were used for (3) and (4) — one for competitive/sound-design analysis (web research against
Serum 2, Vital, Phase Plant, Massive X), one for DSP/performance quantification (grounded in this
codebase's actual `OvertoneEngine.cpp`) — their findings are folded in below, condensed and
cross-checked against direct source reading rather than pasted raw. This section deliberately does
not repeat what `2026-07-04_future-architecture-snapshot.md` already covers well (the future
component/module tree, the cross-system data-flow synthesis) — read that document alongside this
one; this appendix argues *viability and risk*, that one maps *shape*.

### A.1 — Verdict on the `StateColorConfig` refactor itself

The refactor in Phases 1–2 of the plan is sound and appropriately minimal. Specifically:

- The `base` + `std::map<State, ColorManager::Type>` shape is the right level of generality for the
  actual growth rate observed — today's real data is 2 states (`Hover`, `Select`) across 61 roles,
  and the grilling session's own estimate of "unlikely to ever exceed ~15" states is consistent with
  how slowly *interaction-state* vocabulary tends to grow in a UI (compare: `ColorManager::Type` — a
  different, larger axis — has grown to 16 entries over the whole project's life so far). A
  `std::map` with 2–15 entries has no realistic performance concern anywhere it's called (paint-time
  and mouse-event-time only, never audio-thread), so "consistency with other maps in the codebase"
  is the correct deciding factor over any hashing consideration, exactly as the plan states.
- The explicit non-goals (no compositing/priority system, no keyboard-nav wiring yet) are the right
  calls — both are groundwork-without-consumer territory, and the plan's own posture ("capability
  exists, nothing consumes it yet," matching `resizable`) is consistent with how this project has
  handled that tradeoff elsewhere (see `docs/lessons.md`'s 2026-07-04 entry on
  `PresetBrowserComponent::registry`, where the *opposite* call was correctly made because that
  groundwork had zero named future consumer — `KeyboardSelected` by contrast already has one:
  `plugin-vision.md` §14's keyboard-navigation mandate).
- Phase 3.2's hover/select color-caching fix is well-targeted and, worth noting, is *load-bearing*
  for two things well beyond its stated scope: it's a prerequisite for the UI screenshot regression
  system (`docs/plans/2026-07-04_testing-system.md` §4 already says as much — a component needs to
  be "poke-able" into a given state to screenshot it, not just mouse-event-driven), and it's a
  prerequisite for the future command/skin live-edit workflow ever visibly working on a hovered
  widget. Worth keeping that dependency in mind when sequencing — Phase 3.2 should probably land
  before serious work starts on either of those two future systems, not just "whenever."
- **Added after Phase 3.2 was actually implemented (2026-07-04), flagged for revisiting soon —
  whether `resolveColor()` belongs on `StateColorConfig` itself.** Once written, Phase 3.2's
  `resolveColor()` helper turned out to be byte-for-byte identical across all four widgets it was
  added to (`ButtonTextComponent`, `ButtonIconComponent`, `MenuItemComponent`,
  `MenuDropdownComponent`): resolve a `StateColorConfig` from a key via `ConfigFactory`, `switch` on
  the component's own interaction state, wrap the result through `ColorManager::getInstance().get(...)`.
  The only thing that varies per component is where `currentState()` gets its `pressed`/`hovering`
  flags from — `resolveColor()` itself doesn't touch that. This raises the question of whether the
  whole helper (or at least the `StateColorConfig → ColorManager::Type → juce::Colour` half of it)
  belongs on `StateColorConfig` instead of duplicated per component — **conditional on confirming
  this shape is genuinely going to recur widely** (more hover-stateful widgets built the same way)
  rather than being coincidental duplication across just these four. If confirmed, a plausible shape
  is a `StateColorConfig::getColor(std::optional<State> state) const -> juce::Colour` (or similar)
  that folds in the `ColorManager` lookup, leaving each component to supply only its own active-state
  mapping. This needs a real architectural look before deciding, not a mechanical extraction —
  `StateColorConfig` doesn't currently depend on any per-component interaction concept, only on
  `ColorManager` — but it's related closely enough to this section's own verdict on the refactor that
  it belongs recorded here rather than starting a new document. Worth acting on soon, before more
  hover-stateful widgets are built against the current per-component-duplicated shape and the
  duplication calcifies further by precedent.
- No changes recommended to Phases 1–3 as originally written; the one addition above came from
  building Phase 3.2, not from a flaw in this review.

### A.2 — Where today's patterns start to strain, with numbers

This is the most concrete, directly-observed section of this appendix — everything below is from
reading the actual current source, not extrapolation.

**`ConfigKeys.h`/`ConfigFactory.cpp` growth is linear-in-component-count today, and that's about to
compound.** Today there are 11 `Components/` + 2 `Units/` (13 component types) and already **61**
`StateColorType` entries (`ConfigKeys.h:107-172`), governed by 9 written naming rules
(`conventions.md` rules 1–9). `2026-07-04_future-architecture-snapshot.md` §1/§4 projects roughly
30–40 more component/unit types across the OSC/Mixer/Effects/ModMatrix/Modulator-panel/keyboard-strip
work. If the state-color-role ratio holds (roughly 4–5 `StateColorType` entries per component type,
observed from today's data), **the flat enum could plausibly grow to 250–400+ entries** — still
mechanically fine (an enum has no scaling ceiling), but the *real* cost is human: every entry is
hand-added to two files in a strict order, cross-referencing 9 naming rules, and the project's own
"Known exception to rule 1" note (`conventions.md` line 65) already documents one place this
discipline slipped. **This is a process-discipline risk, not an architectural one** — the mitigation
already exists (`scripts/new_file.py`'s scaffolding interview) and is the right answer, but it means
that script graduates from "convenience tool" to "load-bearing infrastructure" well before the
component count reaches even half the projected total. Recommend treating any manual (non-scaffolded)
edit to `ConfigKeys.h`'s `StateColorType` block as something to actively discourage once the
component count roughly doubles from today — a periodic "did anyone hand-edit this" spot check,
not new tooling.

**The bigger, qualitatively different gap: there is no data-driven pattern yet for a *dynamic-count,
runtime-typed* collection of components — and the vision needs one almost immediately.**
`PluginEditor.cpp` today is 61 lines of hand-named, hand-wired construction:
`mainPanel`/`generatePanel`/`mixPanel`/`effectPanel`/`matrixPanel`/`settingsPanel`/`modulatorPanel`/
`testGenerator` are each a uniquely-named `unique_ptr` member, each tab button's `onClick` is a
hand-written lambda that toggles four hardcoded `setVisible()` calls (`PluginEditor.cpp:45-75`), and
`resized()` hand-lays-out each one by name (`PluginEditor.cpp:119-152`). This is completely
reasonable for *today's* fixed, small set of panels — but it is structurally incompatible with:
  - **8 oscillator lanes, each independently typed** (Overtone/Wavetable/Basic) and switchable at
    runtime via the OSC tab's "+" slot (`plugin-vision.md` §6.1) — there is no vector-of-lanes, no
    factory-by-type, no add/remove/reorder mechanism anywhere in the codebase today.
  - **32 modulator-card slots**, reorderable by drag, with one anchored exception
    (`plugin-vision.md` §6.5) — same gap, plus a reordering concern the current pattern has never
    had to solve.
  - **64 effect-patcher nodes** in an arbitrary, user-editable graph (`plugin-vision.md` §6.3) —
    same gap, compounded by needing add/remove/connect, not just add/remove.
  - Even today's **4 tab buttons** are hardcoded 1:1 with hardcoded panels; adding a 5th tab (which
    the vision doesn't currently need, but illustrates the pattern's ceiling) means writing another
    bespoke lambda by hand, not data.

  The good news: **this codebase already contains the seed of the right pattern, once, and it just
  hasn't been generalized yet.** `MenuDropdownComponent::ListHolder::rebuildRows()`
  (`MenuDropdownComponent.h:56-79`) is exactly "a `std::vector<std::unique_ptr<Child>>` rebuilt from
  a data list, with a callback wired generically per-index rather than per-name" — the shape every
  one of the three gaps above needs. Recommend a dedicated planning session (not scoped into the
  StateColorConfig plan) before serious OSC-tab/modulator-panel/patcher work starts, to lift that
  shape into a named, reusable pattern — something like a `SlotCollection<TComponent, TConfig>`
  helper or a documented idiom (`conventions.md` doesn't currently name this pattern at all) covering:
  construct N from a key + factory function, rebuild on add/remove, and a uniform way to wire per-slot
  callbacks without N hand-written lambdas. This is squarely a "before the OSC tab demo milestone in
  `plugin-vision.md` §18 can be honestly built — even stubbed" prerequisite: the demo scope explicitly
  wants "a '+' slot (type picker stubbed)," and a stub still needs *somewhere* to put the second lane
  once picked. **This gap doesn't appear anywhere in `plugin-vision.md`'s own Open Questions (§17) or
  dev-priority stack (§16)** — worth adding it there as its own line item, since none of priorities
  1–5 touch it, yet §18's demo milestone quietly assumes it exists.

**Eager, always-alive component construction will not survive multiplying by 8 lanes.**
`HarmonicEditor` (`HarmonicEditor.h:63-65`) unconditionally allocates 512
`BoxSliderVerticalComponent` volume sliders + 512 phase sliders + 512 `juce::Label`s — 1,536 real,
always-alive JUCE components — in `createControls()`, called from its constructor. `OvertoneComponent`
constructs a `HarmonicEditor` unconditionally in its own constructor (`OvertoneComponent.h:57`,
paired with `.cpp`), and `PluginEditor` constructs one `OvertoneComponent` (`testGenerator`)
unconditionally at editor-construction time (`PluginEditor.cpp:36`), regardless of whether the OSC
tab is even visible. This is completely fine today (one lane, one always-visible-ish tab). It stops
being fine the moment the OSC tab hosts up to 8 independently-typed lanes per `plugin-vision.md`
§6.1: eagerly constructing all 8 at plugin load — most invisible behind "vertical scrolling to move
between oscillators" — would mean **up to 12,288 live slider/label components in memory
simultaneously** for lanes the user isn't even looking at, on top of whatever Wavetable/Basic
oscillator UIs eventually cost. Recommend lane components (specifically anything as heavy as the
harmonic grid) be constructed lazily — only when a lane is actually scrolled into view or its type
is actually picked — rather than eagerly at plugin load or lane-creation time. This is a concrete,
actionable note for whichever future plan builds the OSC tab's lane list, not something to act on now.

**`PanelComponent`'s inheritance vs. `Units/`'s composition split (already flagged in
`2026-07-04_future-architecture-snapshot.md` §5 and `docs/lessons.md` 2026-07-04) is worth a
concrete recommendation, not just a flag.** Given this project's own stated design philosophy
(config-holds-child-keys, components resolve their own config, minimal ad-hoc coupling — see
`conventions.md`'s whole "Component and config architecture" section), **composition is the more
consistent direction to standardize on**, for one concrete reason: subclassing `PanelComponent`
(as `OvertoneComponent` does) means every future "panel with specialized content" — Wavetable
lane, Basic lane, a Mixer-Matrix cell, a Modulator card, a Patcher node — inherits `PanelComponent`'s
full public/protected surface whether or not it needs all of it, and `resized()` override ordering
becomes a subtle contract every subclass must get right (`conventions.md`'s own documented
"must call `PanelComponent::resized()` last" rule is exactly the kind of fragile inheritance-contract
this project has otherwise avoided by using keys/composition everywhere else). The alternative that
fits the project's existing idioms better: `PanelComponent` gains a way to **host an arbitrary
content component** (a `juce::Component*`/`std::unique_ptr<juce::Component>` slot it lays out below
`getContentTop()`, the same threshold `updateChildVisibility()` already uses), and something like
`OvertoneComponent` becomes a plain composed object that *owns* a `PanelComponent` plus its
`HarmonicEditor`/`TuningComponent`, exactly the same shape `PresetBrowserComponent`/`TuningComponent`
already use. This is a bigger, deliberate refactor (touches `PanelComponent` and its one current
subclass) and should get its own planning session rather than being decided inline here — flagging
the concrete direction now so that decision doesn't have to start from zero, especially before a
second `PanelComponent` subclass (Wavetable/Basic lane) gets written and the inheritance pattern
calcifies further by precedent.

**The skin/config-serialization gap is small today and will not stay small — worth deciding the
mechanism now, not once there are 40+ config types.** `GraphicsImporter` (`GraphicsImporter.h`) only
ever touches `ColorManager` — `load`/`loadFromString`/`save` are colour-only. `plugin-vision.md` §9
requires skins to expose the **entire** config surface (sizes, padding, fonts, layout flags, icon
sets), and no config type in this codebase has any serialize/deserialize mechanism today — not even
a sketch. Widening `GraphicsImporter` later means picking, for every one of the ~13 (soon ~40-50)
config types, a translation between its C++ fields and a JSON shape — either by hand per type (a
second linear-maintenance burden layered on top of the `ConfigKeys.h`/`ConfigFactory.cpp` one
already discussed above), or via a small reflection-lite mechanism decided once and applied by the
`new_file.py` scaffolder to every new config from here on (e.g. each `XxxConfig` exposes a uniform
"list my fields as name/value" method the importer/exporter and the future command parser
(`plugin-vision.md` §10) can both walk generically, rather than each having its own hand-written
per-type logic). **Recommend deciding this mechanism during whichever planning session designs the
skin/command system (`plugin-vision.md` §16 priority 1), and specifically before Wavetable/Basic
oscillator configs multiply the config-type count** — retrofitting a reflection mechanism onto 13
hand-written config classes is a much smaller job than onto 50.

### A.3 — Sound-design blind spots in `plugin-vision.md` (competitive/domain research pass)

Researched against Serum 2, Vital, Phase Plant, and Massive X (the plugin's own named competitive
set is PhasePlant specifically). Full citations available on request; condensed here to the concrete,
actionable findings.

- **Unison/voice-stacking is entirely absent from the vision, and this is the single largest gap.**
  Every named competitor treats per-oscillator unison (multiple detuned copies, stereo-spread,
  chord/octave stack modes — Vital: up to 16 voices, 0–48 semitone detune range, 0–100% stereo
  spread; Phase Plant: 18 unison modes across three categories) as a baseline feature, not an
  extra. Without it, this plugin cannot produce supersaws, thickened leads, or unison-chord textures
  without manually sacrificing multiple of the fixed 8 oscillator lanes to fake it. **This needs
  deciding before, not after, the voice-allocation model and the mono/stereo decision below** — a
  unison system fundamentally shapes how many independent copies of a voice's signal exist and
  whether they can differ per-copy in pan/phase, which both of those decisions also touch.
- **The "keep oscillators mono until the Mixer Matrix" option (already marked OPEN in
  `plugin-vision.md` §3) has three concrete, nameable casualties, not just a vague "some techniques"
  risk**: (1) per-unison-voice stereo spread requires each sub-voice to carry independent pan/phase
  *before* summing — impossible once oscillators collapse to mono pre-matrix; (2) stereo wavetable
  scanning (L/R channels reading different frame positions, a real width technique in Serum/Vital
  wavetable patches) requires stereo signal at the oscillator stage; (3) stereo FM/RM (modulator
  phase offset between channels, used for widened FM bells/pads) becomes impossible once FM happens
  between already-mono signals inside the matrix. If mono-till-matrix is still chosen for the CPU
  win, the workable compromise is unison implemented as N mono sub-voices with pan applied
  post-matrix at the Output Mixer stage — not true per-channel independence, but salvages most of the
  practical unison use case. Worth writing this compromise into §3's OPEN item explicitly rather than
  leaving "some techniques may be foreclosed" unresolved.
- **FM/AM/RM being confined to oscillator-to-oscillator inside the Mixer Matrix (§2, §4.2) forecloses
  "effect modulates oscillator" and "oscillator audio-rate-modulates an effect parameter" patching**
  — a technique Phase Plant's free-routing canvas allows implicitly. This is a real capability gap
  relative to the stated competitor, not just a nice-to-have.
- **Whether the Mixer Matrix's "FM" is true frequency modulation or phase modulation is an
  unstated, load-bearing DSP decision.** Massive X's whole differentiator over classic FM is using
  phase modulation specifically *because* feedback is stable under PM and unstable/blows-up under
  true FM. If Addictive's matrix implements literal FM, feedback paths (an oscillator modulating
  itself or a modulator/carrier pair feeding back — both named in the TODO's "feedback control"
  effect concept) either won't be offered or won't be stable — foreclosing an entire aggressive/
  metallic FM sound category. This is a phase-accumulator-level decision that isn't swappable once
  the oscillator engines are written around one or the other — worth deciding explicitly before the
  Mixer Matrix engine design starts, not discovered mid-implementation.
- **No macro/performance-control system anywhere in the vision** — Vital (4 macros), Serum 2 (8,
  with macro-modulates-macro), and Phase Plant's Performance panel all ship a small set of
  user-assignable knobs mapped to many destinations at once, distinct from the one-source-one-or-few-
  destinations mod matrix already planned. Given the plugin's stated differentiator is workflow
  speed specifically, this absence directly undercuts the plugin's own positioning — recommend
  scheduling a macro-system design pass at the same priority tier as the mod matrix itself, not as an
  afterthought, since retrofitting it later means revisiting the mod-matrix's assumed
  one-source/few-destinations shape.
- **No MSEG/freeform-drawn modulator distinct from the fixed-shape AHDSR and the (Serum2-like-but-
  reduced) LFO.** Modern competitors increasingly treat draw-your-own-curve modulation as baseline,
  not a stretch goal.
- **No wavetable warp/formant/sync layer** — Serum's Warp tab (Sync/Bend/Asym/PWM/Remap) is a cheap
  real-time manipulation of the phase-lookup path, independent of the underlying wavetable data; the
  vision currently only describes static frame content + later multi-frame morphing. Cheap to design
  in alongside the Wavetable engine's phase accumulator from day one; comparatively awkward to retrofit.
- **Smaller, cheap-now/expensive-later gaps, all worth deciding alongside the voice model that's
  already being actively designed**: no velocity or keytracking listed as modulation sources (both
  near-universal, trivial to wire into the mod-source list now, awkward once the mod matrix's source
  enumeration is frozen); no retrigger/legato/free-run trigger-mode concept for envelopes (tangles
  directly with voice-stealing/legato behavior, undecided territory the voice model will need to
  resolve anyway); glide/portamento described only as "a toggle" where competitors distinguish
  always-on-vs-legato and constant-time-vs-constant-rate curves; no undo/redo system mentioned
  anywhere (uniquely cheap to design in now specifically *because* the pre-allocated fixed-parameter-
  slot model, §12, makes a uniform command-pattern undo tractable — much harder to bolt onto ad hoc
  UI state later); no per-note aftertouch/poly-pressure as a mod source even though MPE-proper is
  reasonably deferred (this is a much smaller lift than full MPE and closes part of the same gap);
  multi-out to the DAW (independent oscillator/bus signals as separate stereo pairs) isn't mentioned
  and would need JUCE `AudioProcessor` bus API decisions made early if ever wanted — expensive to
  retrofit onto a single stereo-pair-shaped audio graph.
- **Prioritized fix list** (foreclosure risk × competitive necessity, highest first): (1) unison
  system, (2) the mono/stereo architecture decision with unison's dependency on it made explicit,
  (3) FM-vs-PM implementation choice, (4) velocity/keytracking/retrigger-mode/glide-modes (bundle
  with the voice-model work already in flight), (5) macro system, (6) Mixer Matrix connection-depth
  limits + the oversampling-boundary rule from A.4 below, (7) undo/redo, (8) MSEG + wavetable warp
  modes (lower foreclosure risk, can wait behind the above without penalty).

### A.4 — Performance/scaling risk in the vision's most expensive planned features

Grounded in the actual `OvertoneEngine.cpp` implementation read directly (not assumed), plus DSP/
plugin-engineering domain knowledge for the not-yet-built pieces.

- **The additive engine's theoretical worst case (32 voices × 8 Overtone lanes × 512 harmonics =
  131,072 harmonic-updates/sample) is real math, but not a realistic ship-blocking scenario.** At
  48kHz that's ~6.3 billion harmonic-iterations/sec; against a ~83,300-cycles/sample total budget
  (128-sample buffer, 48kHz, ~4GHz core, *for the entire plugin*, not just oscillators), even an
  optimistic 3 cycles/harmonic-iteration blows the budget by roughly 4.7x from the oscillator core
  alone — genuinely infeasible if a user actually configured that exact worst case. **But the
  Nyquist-skip already in `readSample()`/`noteOn()` (`OvertoneEngine.cpp:82`, `:125`) auto-prunes
  most of this**: full 512 harmonics only matters below ~46Hz fundamentals at 48kHz (Nyquist/512); a
  1kHz note has ~24 harmonics active, not 512. The genuine risk zone is *several* Overtone lanes
  simultaneously voicing *low bass notes* at high polyphony, not the theoretical full product — this
  is a narrower, more manageable risk surface than "512×32×8" makes it sound. **Concrete
  recommendations**: (1) the inner harmonic loop is embarrassingly parallel (each harmonic's
  recurrence is independent of every other harmonic and every other note) and currently has no SIMD
  at all — this is the single highest-leverage performance fix available whenever this becomes a
  real bottleneck, not a research question; (2) consider a stepped harmonic-count cap in the UI
  (8/16/32/.../512, the way Arturia Pigments does) rather than a free 1–512 control, both for
  predictable CPU and because it matches how few patches actually want the full 512 simultaneously;
  (3) don't spend effort on this before it's a measured problem — flag it in a future performance
  pass, not now.
- **The two-pole recurrence resonator (`y[n] = 2cos(θ)y[n-1] - y[n-2]`, `OvertoneEngine.cpp:127`) has
  no renormalization step, which sounds alarming but, on inspection, is very likely fine as
  implemented.** This recursion is marginally stable only in exact arithmetic; floating-point
  rounding perturbs it every sample. Order-of-magnitude reasoning: in the **double** precision this
  code already uses (`recurrenceCoefficients`/`lastSample`/`secondLastSample` are all `double`,
  `OvertoneEngine.h:50-53`), even the pessimistic systematic-drift case needs roughly 4.5×10¹³
  samples (~30 years of continuous sustain) to reach 1% amplitude drift — not a practical concern for
  any real musical use. The often-cited folklore about this recursion needing renormalization applies
  specifically to **float** precision, where the same math gives roughly 8.4×10⁴ samples (~1.7
  seconds) to the same 1% drift — an audible, real problem. **The concrete, actionable takeaway**:
  the current double-precision choice is quietly doing real correctness work, and it must not be
  casually "optimized away" — specifically, if the SIMD fix recommended above is ever implemented by
  dropping to float for wider SIMD lanes (a natural temptation, since double halves AVX2 throughput),
  **the 1.7-second float drift risk gets reintroduced** and would need its own fix at that point
  (periodic cheap renormalization of a coupled/quadrature form, ~3 ops every N samples, near-zero
  cost — or accept float only for this recursion's stability-insensitive callers, if any exist by
  then). Worth a one-line note wherever that SIMD work eventually gets planned, so the tradeoff isn't
  silently reintroduced.
- **Parameter pre-allocation (`plugin-vision.md` §12, already explicitly marked OPEN) is a real risk
  worth resolving with a concrete architectural direction, not just "needs research."** Overtone
  alone is already 512 harmonics × 2 params (volume + phase) = **1,024 registered `APVTS` parameters
  per oscillator slot** (`ParameterConfigs.h:21-48`, confirmed against the actual ID-generation
  functions) — across the vision's 8 pre-allocated oscillator slots (any of which could become any
  type), plus modulator (32) and effect (64) slots, the realistic total lands around **9,800–11,500+
  parameters**, squarely inside the range where host generic editors, automation-lane dropdowns, and
  plugin scan/instantiation time are empirically known to degrade in Ableton/Cubase/Studio
  One-class DAWs (no host publishes a hard ceiling, but sluggishness is commonly reported well below
  this count for other deep-modulation-matrix plugins). VST3 itself has no dynamic-parameter-count
  escape hatch usable here (note-expression is a per-voice pitch/timbre mechanism, unrelated).
  **Concrete recommended direction**: the dominant contributor is Overtone's 1,024-per-slot cost
  (8,192 of the ~8,800 oscillator-side total) — most users will never automate harmonic #437's phase
  individually. Expose a small set of aggregate/macro controls per Overtone lane as the actual
  host-automatable `APVTS` parameters (spectral tilt, even/odd balance, formant shaping — maybe 20-40
  params/lane), and keep the full per-harmonic table as plugin-internal state edited directly by
  `HarmonicEditor`'s UI and saved/loaded via the preset system, *not* registered with the DAW at all.
  This alone could cut the oscillator-side total from ~8,800 to well under 1,000, without touching
  the pre-allocation strategy's usefulness for the parameters that genuinely need DAW automation.
  Recommend resolving this specific direction *before* the Wavetable/Basic oscillator engines are
  built, since it changes the fundamental DSP-parameter-to-`APVTS` mapping strategy every future
  oscillator type will need to follow — building two more engines against the wrong mapping model
  would mean redoing all three later, not just one.
- **Mixer Matrix + per-lane oversampling stacking has a concrete, currently-unaddressed correctness
  gotcha, not just a cost one.** If Lane A runs at 8x oversampling and Lane B at 2x, and both feed one
  audio-rate FM/RM matrix cell, they cannot be combined at their native rates without corrupting the
  modulation (the samples represent different time instants) — the matrix must upsample all
  contributing lanes to a shared rate = the *maximum* factor among them for that cell, meaning a
  lane's effective oversampling cost is dictated by what it's patched into, not its own per-lane
  setting a user might expect to control independently. Oversampling filter group delay must also
  match across lanes feeding the same cell, or the FM/RM phase relationship — which directly
  determines the resulting timbre — gets smeared. **Recommendation**: design oversampling as a single
  shared "elevated processing zone" bracketing a contiguous chain of interacting nodes at one common
  target rate, with exactly one up-conversion and one down-conversion filter pair at the zone's
  boundary, rather than each node independently up/downsampling around itself (which would pay filter
  costs redundantly at every stage and still get the phase-alignment problem wrong). Worth deciding
  this before oversampling is implemented per-lane rather than globally, since it changes what "per-
  oscillator-type oversampling setting" (§13) actually means once the matrix connects lanes together.
- **The Effects Patcher's graph-orchestration cost (topological sort, cycle detection) is not a real
  performance risk at the planned scale** — at 64 nodes and realistic edge counts, both Kahn's/DFS
  topo sort and Tarjan's SCC cycle detection are O(V+E), a few hundred operations, utterly negligible
  against the ~2.7ms/block budget even if redone every block (though caching the sorted order and
  invalidating only on topology edits is still the right hygiene choice). **The real, currently-
  unaddressed design gap is granularity of feedback loops**: the graph is explicitly not guaranteed
  acyclic (the TODO's own "feedback control" utility requires this), and the standard fix — breaking
  each cycle with an inserted delay on one designated edge, resolved at block granularity — means any
  feedback loop closing within a block pays a full block of forced delay (~2.7ms at 128 samples/
  48kHz). That's inaudible as raw latency, but it's the *wrong* tool for any effect meant to *be* a
  short feedback delay/comb/flanger with an intended feedback time shorter than a block — those need
  to handle their own feedback internally at sample accuracy rather than relying on the outer
  patcher's block-granularity cycle-breaking. Worth stating explicitly in whichever future plan
  designs the patcher engine: "the graph's own cycle-breaking delay is for genuinely-external feedback
  patches (the TODO's utility effect), not a substitute for a delay/comb effect's internal feedback
  path."

### A.5 — Module/submodule breakdown and design themes for the not-yet-built backend

Building on top of (not repeating) `2026-07-04_future-architecture-snapshot.md` §2's system list and
§4's folder tree — this section proposes *how those systems should be internally organized* and names
a couple of cross-cutting design themes the future backend should adopt, mirroring how
`conventions.md` already names cross-cutting themes for the UI/config side.

**Proposed theme 1 — extend the "single owning collection" (Manager/Factory) pattern past graphics.**
`conventions.md` already names this as a *general* strategy, not a Graphics-only one (see "Single
owning collection per object type"). The future non-graphical systems are a direct continuation of
the same shape: a `VoiceManager` is the single owning collection of active voice state (one entry per
active note-and-lane combination, addressed by a key the same way `ColorManager` addresses colours);
a `ModulationRouter` is the single owning collection of modulation assignments (source→destination,
depth), addressed by an assignment ID; the Mixer Matrix engine is the single owning collection of
routing-cell state. Recommend this be stated as the explicit organizing principle for every one of
`2026-07-04_future-architecture-snapshot.md` §2's proposed `Core/` systems, rather than each being
designed independently and arriving at its own shape by coincidence.

**Proposed theme 2 — a documented "engine state vs. config" boundary, mirroring the existing UI
"config vs. component state" rule.** `conventions.md`'s "Config data vs. component state" section
(the `PanelComponent::floating`/`minimized` rule) is a clean, already-proven answer to "what's shared
style vs. what's per-instance state" for UI. The DSP side needs the equivalent rule stated explicitly
before the Wavetable/Basic engines and the Mixer Matrix engine are built: which oscillator-lane data
is **preset-scoped content** (per `plugin-vision.md` §7's preset scope rule — e.g. an oscillator's
harmonic table, its waveform selection), which is **pre-allocated `APVTS`-registered parameter state**
(per §12, and per A.4's recommended macro-exposure direction above), and which is **pure runtime DSP
state with no serialized representation at all** (e.g. a voice's current phase accumulator value,
an active note's current envelope stage — this resets on note-on/plugin-reload and is never saved).
Today's only built engine (`OvertoneEngine`) doesn't need this distinction articulated yet because it
has exactly one lane and no preset system — but the moment a second oscillator engine and the preset
serialization component (`plugin-vision.md` §16 priority 2) exist simultaneously, every future engine
needs to answer this three-way question the same way, or the preset system's "component preset saves
exactly what its own UI/audio code owns" rule (§7) has no consistent implementation to actually follow.

**Proposed theme 3 — name the "dynamic slot collection" pattern from A.2 as an actual documented
convention**, not left as an implicit idiom future code happens to reinvent per-feature (once for OSC
lanes, once for modulator cards, once for patcher nodes, each slightly differently). Recommend this
gets written into `conventions.md` once designed, in the same spot as the existing "Component and
config architecture" section, since it's the same category of cross-cutting UI pattern.

**Submodule suggestions for the largest not-yet-built systems**, extending
`2026-07-04_future-architecture-snapshot.md` §4's proposed tree with internal structure:
- `Core/Modulation/` — split `ModulationRouter` (owns assignments + evaluates them per block/tick,
  theme-1-shaped) from the individual source engines (`AhdsrEngine`/`LfoEngine`/
  `StepSequencerEngine`/`ArpeggillatorEngine`, each theme-2-shaped: which of their own fields are
  preset content vs. live runtime state) — keeps "what is a modulation source" decoupled from "how
  assignments are tracked and evaluated," so a future macro system (A.3's top recommendation) can be
  added as one more source type without touching the router.
- `Core/Mixer/` — split the routing-graph/connection-state ownership (theme-1: single owning
  collection of matrix cells) from the actual per-cell audio-rate DSP (the FM/AM/RM/pass-through math
  itself) — the former is what the Mixer tab UI (§6.2/§1.4 in the snapshot doc) reads/writes, the
  latter is pure signal processing with no UI-facing state at all, and conflating them would make the
  UI accidentally depend on DSP-internal representations.
- `Core/Effects/` — per A.4's patcher findings, this needs three distinguishable pieces, not one
  "engine" blob: graph topology/ownership (theme-1-shaped, cheap per A.4), the cycle-detection/
  latency-compensation bookkeeping (a genuinely separate concern from either topology or per-node
  DSP, per A.4's granularity finding), and the effect DSP units themselves (`Reverb`/`Delay`/etc.,
  each independent, no shared state with each other).
- `Core/Serialization/` — per `plugin-vision.md` §8's own explicit constraint ("a single component
  encapsulates the format"), this genuinely should stay one class/small unit at the boundary — but
  internally it needs a per-scope reader/writer matching §7's scope rule: one path for "a single
  component's own owned state" (called by every oscillator/effect/modulator's own save/load), one for
  "the global union" (walks every owning system per the snapshot doc §3's preset synthesis) — these
  are different enough in shape that conflating them into one code path risks the global-scope logic
  silently reaching into a component's internals rather than going through its own save/load
  interface, which the snapshot doc's §3 correctly flags as the intended boundary.

### A.6 — Does the dev-priority stack (`plugin-vision.md` §16) actually get the project to the vision?

Largely yes, with two gaps worth naming explicitly rather than discovering mid-build:

- **The dynamic-slot-collection gap from A.2 doesn't appear anywhere in §16's five priorities or
  §17's Open Questions**, yet §18's demo scope (an OSC tab with a stubbed "+" slot) quietly assumes
  it exists in at least primitive form. Recommend adding it as its own line to §17 (Open Questions) —
  it's genuinely a design question ("what does a reusable dynamic-count component collection look
  like in this codebase's idioms"), not yet an implementation task.
- **Parameter pre-allocation (§12, already OPEN) is understated as "needs research" when it's
  actually "blocks the correct design of every future oscillator engine."** A.4 above gives a
  concrete recommended direction (macro-exposure over full pre-allocation for anything with a large
  per-instance parameter count like Overtone's harmonics). Recommend resolving this specifically
  *before* Wavetable or Basic engines are started — not just before DAW automation is wired, which is
  how §15 currently frames its urgency — since it determines the DSP-to-`APVTS` mapping shape every
  future oscillator type must follow, and building two more engines against a mapping later found
  wrong would mean revisiting three engines instead of designing one mapping decision once.
- Priorities 1–5 as ordered (logging/command window → preset serialization → null testing →
  configurable constants → resizes/floating) remain internally consistent and don't need reordering
  beyond the two insertions above — the sequencing logic (each genuinely blocks the next) holds up
  under this review.

### A.7 — Condensed action list (cross-referencing sections above)

Ordered by how foreclosing a delay would be, not by ease — these are candidates for future planning
sessions, not steps of the StateColorConfig plan:

1. Decide the mono/stereo oscillator architecture together with a unison-system design (A.3) —
   both foreclose real technique categories and are cheapest to decide together, before any
   Wavetable/Basic engine work starts.
2. Decide FM-vs-phase-modulation for the Mixer Matrix (A.3) — a phase-accumulator-level decision,
   not swappable after the fact.
3. Resolve the parameter pre-allocation strategy with a concrete direction (A.4/A.6) — before
   Wavetable/Basic engines are built, not just before automation is wired.
4. Design the "dynamic slot collection" pattern (A.2/A.5 theme 3) — before the OSC tab's "+" slot,
   modulator-panel cards, or patcher nodes are built; the seed pattern already exists in
   `MenuDropdownComponent::ListHolder` and just needs generalizing.
5. Decide the `PanelComponent` inheritance-vs-composition direction (A.2) — before a second
   `PanelComponent` subclass (a Wavetable/Basic lane) gets written and the precedent calcifies.
6. Add a macro/performance-control system to the modulation design, at the same priority tier as the
   mod matrix itself (A.3) — directly supports the plugin's own stated workflow-speed differentiator.
7. Decide the oversampling shared-rate-zone rule (A.4) before oversampling is implemented per-lane.
8. Decide the config-serialization/reflection mechanism (A.2) alongside whichever session designs
   the skin/command system — before the config-type count grows much further.
9. Lower-urgency, cheap-now items worth bundling into the voice-model design already in flight (A.3):
   velocity/keytracking mod sources, envelope retrigger modes, glide-mode variants, undo/redo.

No changes were made to Phases 1–3 of the StateColorConfig plan as a result of this review —
everything here is future input, not a correction to that refactor.

---

## Appendix, continued — Second Research Pass (2026-07-04, same session)

Continuation of the autonomous review above, going deeper specifically into `plugin-vision.md`'s own
specified systems rather than the codebase's present state — looking for internal inconsistencies
between the vision's own sections, and for places where a system it already specifies in some detail
turns out to be ambiguous or in tension with another section once read closely. Also includes one
direct, primary-source-grounded licensing check the first pass didn't touch.

### A.8 — Licensing: JUCE's free tier is AGPLv3, not GPLv3 — `plugin-vision.md` §15's target license needs re-confirming

Read directly from this repo's own vendored license files, not inferred:

- **`lib/JUCE/LICENSE.md`** (the actual JUCE 8 submodule pinned in this project) states in its own
  words: *"The JUCE Framework modules are dual-licensed under the **AGPLv3** and the commercial JUCE
  licence."* Not GPLv3 — **AGPLv3**, the stricter copyleft variant with a network-interaction clause
  (largely irrelevant for a desktop VST plugin with no server component, but the license *identity*
  still matters for combined-work licensing, not just its practical clauses). `plugin-vision.md` §15
  currently says only "Open source: GPL v3" — this is a real discrepancy worth resolving explicitly,
  not silently: releasing a JUCE-Framework-based plugin under the free/open tier and *also* declaring
  the combined project "GPL v3" is very likely not internally consistent — the combined/distributed
  work generally needs to satisfy AGPLv3's terms (the stricter of the two) if any AGPLv3-licensed
  JUCE code is included and no commercial JUCE license has been purchased. **Concrete action for the
  developer**: either (a) update `plugin-vision.md` §15 to say **AGPLv3**, matching what's actually
  being used, or (b) purchase a commercial JUCE license specifically to avoid the AGPL obligation and
  then freely choose GPLv3 (or any license) for the project's own code. This is a one-line doc fix if
  (a), or a real cost/decision if (b) — either way it should be a deliberate choice, not a doc
  typo carried forward into an actual public release. Not urgent today (the vision doc itself says
  this triggers only once the null testing system is in place and the vision is settled — i.e.
  deliberately not yet), but cheap to fix in the doc right now and easy to forget later.
- **A second, more subtle finding: there appear to be two different vendored copies of the VST3 SDK
  in this project, and only one of them is actually compiled against.** The top-level `VST_SDK/`
  folder (tracked directly per `docs/structure.md`'s own description, "not a submodule") contains
  `VST_SDK/vst3sdk/`, whose `LICENSE.txt` (checked directly at the repo root, `base/`, `pluginterfaces/`,
  and `public.sdk/` — all identical) reads **plain MIT, copyright 2025, Steinberg Media Technologies
  GmbH** — a notably permissive, fully GPL/AGPL-compatible license with no restriction at all. *But*
  `CMakeLists.txt` never references `VST_SDK/` anywhere (confirmed by direct search) — the actual
  `Addictive` plugin target links `juce::juce_audio_plugin_client`/`juce::juce_audio_processors`
  (`CMakeLists.txt:79-93`), which pull in **JUCE's own internally-bundled copy** of the VST3 SDK at
  `lib/JUCE/modules/juce_audio_processors/format_types/VST3_SDK/` — a *different* vendored copy,
  whose license JUCE's own `LICENSE.md` (line 49) still describes as **"Proprietary Steinberg VST3
  License/GPLv3"** (the older dual-license framing, not the newer plain-MIT terms found in this
  project's own separately-vendored, apparently-unused top-level copy). **Concrete action**: confirm
  which VST3 SDK copy is actually the one being compiled and shipped (very likely JUCE's bundled one,
  per the CMake evidence above), and treat the top-level `VST_SDK/` folder as reference/documentation
  material only unless it's deliberately wired in later — don't assume the friendlier MIT terms found
  in the unused copy apply to what's actually shipping. If ever choosing to build against the
  top-level `VST_SDK/vst3sdk` copy instead (its MIT terms are strictly more permissive and would
  simplify the whole licensing picture), that would need an explicit CMake change, not just relying
  on the folder's presence in the repo.
- **Corroborating research + one more direct check, resolving the VST3-SDK question cleanly.** A
  background research pass (web-sourced) independently confirmed the AGPLv3 finding above from
  JUCE's own docs and licensing page, and added real value on the VST3 SDK side: Steinberg
  discontinued its old dual-license model **industry-wide** around VST 3.8 (~late Oct 2025) and now
  ships the whole SDK under plain MIT — which is exactly why this project's own top-level
  `VST_SDK/vst3sdk/` copy (2025-dated) is MIT, while JUCE's *bundled* copy is older and still
  dual-licensed. Checking `lib/JUCE/modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt`
  directly (the file actually compiled against, confirmed via the `CMakeLists.txt` search above)
  shows: *"(c) 2024, Steinberg Media Technologies GmbH... licensed under the terms of the Steinberg
  VST3 License, or alternatively under the terms of the General Public License (GPL) Version 3."*
  **This is good news, not a new problem**: the SDK actually being compiled against already offers a
  plain GPLv3 option directly (pre-dating the MIT relicense), so the VST3-SDK side of a GPLv3 release
  is fine either way — old bundled copy (GPLv3 option) or newer top-level copy (MIT, if ever wired in
  instead). **The one real, unresolved mismatch stays the JUCE-is-AGPLv3-not-GPLv3 point above** — the
  VST3 SDK was never actually the risk. Also worth noting as genuine reassurance: **Surge XT**
  (surge-synthesizer/surge) is a real, actively-shipped precedent for exactly this combination — GPLv3,
  built on JUCE 7, ships VST3/AU — proof this combination works in practice, even though its own public
  docs don't spell out the JUCE-AGPL reconciliation mechanics in citable detail.
- **This entire section is a "flag for the developer's own further verification," not a legal
  determination** — license interpretation questions like AGPL/GPL combined-work obligations are
  genuinely nuanced and this review is not a substitute for reading the actual license texts (linked
  above) or, if the stakes ever justify it, a real legal opinion before a public release. The value
  here is surfacing that `plugin-vision.md` §15's one-line "GPL v3" is resting on an assumption
  (JUCE's free tier being plain GPLv3) that this repo's own vendored license file directly
  contradicts — worth resolving with a five-minute doc read, long before it matters for a release.

### A.9 — The Command System's dot-path syntax (`plugin-vision.md` §10) is ambiguous the moment more than one instance of a config type exists

`plugin-vision.md` §10 gives this example verbatim: `config.HeaderConfig.backgroundColor = #1A1A2E`.
Read against the actual `ConfigFactory`/`ConfigKeys` structure (`ConfigFactory.h:44-57`,
`ConfigKeys.h:80-84`), this syntax has a real, concrete gap that isn't just a syntax detail:

- **`HeaderConfig` is a *type*, not an *instance* — there are already two `HeaderType` keys today
  (`ModulationHeader`, `OscillatorHeader`) and every future panel-with-a-header adds another.** The
  dot-path as written (`config.HeaderConfig.field`) names the type but not which key's instance to
  edit — it's unclear from the syntax alone whether this means "set this field on every `HeaderConfig`
  instance" (a broadcast edit) or is simply incomplete and actually needs a third path segment for the
  key (`config.HeaderConfig.OscillatorHeader.backgroundColor`). Neither reading is stated anywhere in
  §10.
- **Deeper problem: `HeaderConfig` has no field literally named `backgroundColor`.** Its actual color
  fields are `StateColorType` *keys* (e.g. `getOutlineMainKey()`, `getTextKey()` — see
  `HeaderComponent.cpp:71,87`), which resolve through a second manager
  (`ConfigFactory::getStateColorConfig()`) to a `StateColorConfig`, which itself holds `base`/`Hover`/
  `Select` states, each of which is a *third* key (`ColorManager::Type`) into a *third* manager
  (`ColorManager`) before an actual `juce::Colour` is reached. The vision's example syntax models this
  as a flat two-level path (`config.Type.field = value`) when the real object graph is four levels
  deep (`Config → StateColorType key → StateColorConfig → ColorManager::Type key → ColorManager →
  juce::Colour`) with a state dimension (base/hover/select) folded in partway through. A flat dot-path
  can't address "which state" or "which underlying `ColorManager::Type`" without either extending the
  syntax or defining a resolution convention (e.g. commands always target `base`, with hover/select
  edited some other way).
- **Concrete recommendation, to resolve before the command parser (`plugin-vision.md` §16 priority 1)
  is actually designed**: extend the example syntax to explicitly include the instance key and,
  where relevant, the state — something like
  `config.HeaderConfig.OscillatorHeader.outlineMain.base = #1A1A2E` (type → key → color-role field →
  state) — and decide whether a command can target a `ColorManager::Type` directly by name as a
  shortcut (`config.Color.Foreground_2 = #1A1A2E`, editing the shared color rather than one role's
  key) since that's arguably the more common live-tweak the "instantly update the interface" workflow
  (`docs/lessons.md` 2026-06-28 entry) is actually for. This doesn't block anything today — the
  command system is priority 1 in the stack but not yet started — but it's cheap to resolve now,
  before real parser code is written against an under-specified example.

### A.10 — Per-instance runtime skinning is not supported by the config model as designed, and nothing in the vision flags this as a limitation

`conventions.md`'s config architecture is explicit that a config instance is **shared** by every
component built from the same key — one `TabButtonConfig` styles all four tab buttons identically,
by design, to keep the config count low (`conventions.md`, "Content vs. style — keep config count
low"). This is the right call for *developer-authored* shared style. But `plugin-vision.md` §9 also
describes skins/commands as something the **end user** interacts with live ("instantly update the
interface to the latest configuration"). These two facts are in real tension the moment a user wants
to visually distinguish *individual* instances of the same component type — e.g. color-coding
individual oscillator lanes for quick visual identification (a real, plausible want once there are up
to 8 simultaneous lanes, and a known UX pattern in exactly this genre — Vital and Serum both let users
assign a color tag per oscillator/generator). **Today's model has no way to do this**: all 8 lanes
would share one `OscillatorPanel` config key (or however many keys the eventual Wavetable/Basic
engines add), so editing that key's color via a skin or command edits *all* lanes at once, not one.
The only way to get per-instance color under the current model is minting a separate key per lane
(`OscillatorPanel1`...`OscillatorPanel8`), which directly violates the "keep config count low" /
"one key, many instances" principle the rest of the architecture relies on. **This isn't a bug or an
oversight in what's built today — nothing today needs per-instance skinning — but it's an open design
question the vision doesn't currently name anywhere (not in §9, not in §17's Open Questions), and the
config system's answer to it isn't obvious**: the two live options are (a) accept that per-instance
visual tagging needs its own separate, lightweight mechanism *outside* the config system entirely
(e.g. a small per-instance "tag color" override stored as component state, not config, similar to how
`PanelComponent::floating` already lives on the component rather than in `PanelConfig` because it's
per-instance — this is actually the more consistent answer given the project's own existing
config-vs-state rule), or (b) extend the config model with an optional per-instance override layered
on top of the shared config (a new mechanism, more invasive). Recommend (a) — it reuses a rule this
project has already established and proven (`PanelComponent::floating`/`minimized`) rather than
inventing a new mechanism — and recommend adding this as an explicit line to `plugin-vision.md` §17's
Open Questions once/if per-instance visual tagging is ever actually wanted, so it doesn't get
"discovered" mid-implementation of the OSC tab.

### A.11 — The Null Testing System's determinism assumption is in direct tension with three planned modulator types

`plugin-vision.md` §11 specifies the null-testing system as: render audio from a preset + note/
duration, diff the rendered WAV against a fixed baseline WAV. This implicitly assumes **fully
deterministic rendering** — same preset + same MIDI input always produces byte-for-byte-comparable
(within tolerance) audio. That assumption holds for every oscillator/effect type currently planned
*except* three modulator types already named in `TODO.txt`'s modulator list (folded into
`plugin-vision.md`'s modulation system, §4.1): **"random gater"** (pseudorandom gate sequencing, 3
outputs), **"random signals"** (3 outputs, "generate random signals based on list of available
algorithms"), and **"random pitcher"** (random pitch/chord data). None of these can be tested against
a fixed baseline WAV unless their randomness is driven by a seeded PRNG whose seed is itself part of
the saved preset/test-case data — a requirement §11's current test-case format
(`{preset, tests: [{note, duration, baseline}]}`) has no field for. **Concrete recommendation**:
decide now (cheap, since no random-signal modulator is built yet — confirmed no `rand()`/`<random>`
usage exists anywhere in `src/` today) that any modulator whose behavior includes randomness must
store its PRNG seed as part of its own preset-scoped state (consistent with §7's scope rule — "a
component preset saves exactly what its own... code owns," and a seed is exactly that), so that
loading the same preset always reproduces the same "random" sequence for testing purposes, with true
non-determinism only ever entering via an explicit "reseed"/"randomize" user action, never silently
on every playback. This is far cheaper to bake into those modulators' design from day one than to
retrofit determinism onto shipped modulators whose existing presets already depend on their current
(undocumented) randomness behavior. Worth adding a line to §11 itself: "any non-deterministic
modulation source must expose a stored seed as part of its serializable state, so recorded baselines
stay meaningful." (Minor, related note: test cases should also probably pin the oversampling setting
explicitly per §13, so a baseline doesn't spuriously fail later just because a default oversampling
factor changed — not a determinism issue, but the same "what exactly does a baseline pin down"
question.)

### A.12 — Drag-and-drop modulation assignment (§6.5) is the primary interaction method for a feature §14 requires be fully keyboard-accessible, and these two requirements aren't reconciled anywhere

`plugin-vision.md` §6.5 states modulation assignment happens by "drag a modulator card onto any
parameter control." §14 states "all parameter controls and panels" must be keyboard-targetable, and
names JUCE's built-in accessibility API as the mechanism. These two are in real tension: JUCE's
accessibility API (like most desktop accessibility APIs) models focus, activation, and value-change
actions well, but has no natural equivalent for "drag object A onto object B" as a discrete accessible
action — a screen-reader user or keyboard-only user cannot perform a freeform drag gesture the way a
mouse user can, regardless of how thoroughly the drag source/target components implement JUCE's
accessibility handlers. **Concrete recommendation**: the modulation-assignment design pass (already
on the list in A.7 item 6's macro-system work, and implied by `2026-07-04_future-architecture-snapshot.md`
§1.7's drag-and-drop note) needs to design a **non-drag assignment path** as a first-class alternative,
not an afterthought — e.g. a two-step click flow ("select/activate a modulator card, then click a
destination parameter to complete the assignment," with drag remaining available as a faster shortcut
for mouse users) — so keyboard/screen-reader users have a real equivalent action, not just a
theoretically-focusable-but-functionally-inert modulator card. Worth stating explicitly in whichever
future plan designs the Modulator Panel + Mod Matrix drag gesture, since discovering this after the
drag-only interaction is built and shipped means retrofitting an entirely separate interaction model
onto the same feature, rather than designing both together.
- **Related, smaller implementation note for the same feature**: because a modulator card lives in
  the persistent lower-third Modulator Panel (`plugin-vision.md` §6.5) while a droppable parameter
  control can be on any of the four upper tabs (§6), the `juce::DragAndDropContainer` implementing
  this gesture must be high enough in the component tree to span *both* subtrees simultaneously —
  almost certainly `PluginEditor`/`mainPanel` itself, not something scoped locally to the modulator
  panel. Easy to get wrong if built bottom-up (starting from the modulator card outward) without this
  in mind from the start; worth a one-line note in whichever plan actually implements the drag gesture.

### A.13 — A concrete, independent near-term opportunity: basic DAW session persistence doesn't exist yet, and doesn't need to wait for the full preset system

`PluginProcessor.cpp:145-153` shows `getStateInformation`/`setStateInformation` are currently empty
stubs (`juce::ignoreUnused(...)` only) — meaning **a DAW session save/reload loses all parameter
values today**, independent of and much more basic than the full preset-serialization component
planned at `plugin-vision.md` §16 priority 2. This isn't a design gap needing a planning session — a
minimal `apvts.copyState()` → XML → `juce::MemoryBlock` round trip (the standard, few-line JUCE
idiom for this) would give real DAW-session persistence far before the fancier per-component-scoped
preset system lands, and wouldn't need to be thrown away once that system exists (the eventual
preset system likely wraps a richer version of the same underlying `APVTS` state serialization).
Flagging this as a cheap, low-risk, independent near-term win — not urgent, and explicitly not part
of Phases 1–3 of the StateColorConfig plan, but worth picking up whenever a small, self-contained
task is wanted before or alongside a bigger planning session, since it costs little and closes a real,
currently-true gap (today, closing and reopening a DAW project loses every harmonic volume/phase value
set in the harmonic editor).

### A.14 — Small consistency confirmations (things checked and found *not* to be a problem)

Worth recording briefly, since a review that only ever reports problems risks looking more alarming
than the codebase's actual state warrants:

- **`AddictiveAudioProcessor::maxNotes = 32`** (`PluginProcessor.h:65`) already matches
  `plugin-vision.md` §5's locked 1–32 dynamic polyphony decision exactly — no drift between the vision
  and the code on this point.
- **No direct Windows API usage anywhere in `src/`** (`windows.h`, `Win32`, `HWND`, `GetModuleHandle`,
  etc. — searched directly, zero matches) — the cross-platform-from-day-one rule (`plugin-vision.md`
  §15, `conventions.md`) is being honored in practice today, not just stated as an intention.
- **No `rand()`/`<random>` usage anywhere in `src/` today** — consistent with no random-based
  modulator being built yet (see A.11); nothing to fix, just confirms A.11 is a forward-looking design
  question, not a present bug.

### A.15 — Overall demo-scope feasibility verdict (`plugin-vision.md` §18)

Re-reading §18's demo milestone (global header + tab switcher, OSC tab with one OvertoneGenerator
lane + routing strip + stubbed "+" slot, logging/command window, preset serialization, null-testing
binary against ≥2 Overtone test cases) against everything found in this review: **achievable roughly
as sequenced, provided two things happen first that aren't currently called out as blocking it** —
(1) the dynamic-slot-collection pattern from A.2/A.7 needs at least a primitive form to exist before
the "+" slot can be honestly stubbed (today there's genuinely nowhere to put a second lane even as a
stub — `PluginEditor.cpp` has exactly one hand-named `testGenerator` member), and (2) the command
system's dot-path ambiguity (A.9) should be resolved on paper before real parser code is written
against it, or the first implementation will need redoing once the ambiguity surfaces. Neither is a
large amount of work relative to the demo's own scope — both are design decisions more than
implementation effort — but both are currently invisible in §16's priority stack and §18's own demo
description, and are cheap to resolve now, expensive to discover mid-build.

---

## Appendix, Third Research Pass — JUCE Documentation Cross-Reference (2026-07-04, same session)

Prompted by a developer's comment about Claude being able to "read the entire JUCE documentation in
about 10 seconds" and being asked what's supported. Two things happened as a result: (1) a small,
targeted edit to `CLAUDE.md`'s existing JUCE section, registering a documentation-reference protocol;
(2) this research pass, cross-referencing the actual codebase against JUCE's real documentation for
API misuse, and mapping ready-made JUCE features onto `plugin-vision.md`'s planned systems. Every
claim below is grounded in the actual pinned `lib/JUCE` submodule (headers read/grepped directly,
file paths and line numbers cited), not general training-data recall of JUCE — per the new CLAUDE.md
protocol this pass itself was the first real test of.

### B.0 — `CLAUDE.md` change made

Added a short subsection under the existing "### JUCE" heading (`CLAUDE.md`, after the "To update
JUCE" line) establishing: the pinned `lib/JUCE/modules/**/*.h` headers (exactly version-matched, richly
Doxygen-commented) are the primary JUCE reference — to be read/grepped directly rather than relying on
possibly-version-blended training memory; `lib/JUCE/docs/*.md` covers narrative/cross-cutting topics;
`lib/JUCE/examples/` shows idiomatic real usage; `lib/JUCE/docs/doxygen/Doxyfile` can generate full
offline HTML API docs if ever wanted (not run automatically — needs Doxygen installed, and running it
is treated like any other build-adjacent tool, i.e. ask first); external `docs.juce.com`/the JUCE forum
is the fallback only for what the vendored copy doesn't cover. No separate documentation download was
needed — JUCE already ships its own narrative docs and a Doxygen config locally, and the header
comments are the same source `docs.juce.com` itself is generated from, just guaranteed in sync with
the exact commit this project actually builds.

### B.1 — Confirmed real-time-safety violation: `OvertoneEngine::noteOn()` does 1,024 string-keyed parameter lookups (with heap allocation) on the audio thread

**File/line**: `src/Generators/OvertoneGenerator/OvertoneEngine.cpp:84-85`, calling
`src/Core/Parameters/ParameterRegistry.cpp:35-38`, called from `noteOn()` which is itself invoked from
`processBlock()` (the audio thread) on every MIDI note-on.

**Current code**: for each of 512 harmonics, `noteOn()` calls
`registry.getParameterValue(ParameterConfigs::harmonicVolumeID(harmonicIndex))` and the equivalent for
phase — 1,024 calls per note-on. `ParameterConfigs::harmonicVolumeID(index)` (`ParameterConfigs.h:21-24`)
builds a fresh `juce::String` via concatenation (`"harmonic_" + juce::String(index) + "_volume"`) —
`juce::String` is reference-counted and heap-allocates on construction/concatenation. `getParameterValue`
then calls `apvts.getRawParameterValue(parameterName)` (`ParameterRegistry.cpp:37`) — a **string-keyed
lookup** into the APVTS's parameter map, performed fresh every call.

**What JUCE's own docs say**: `AudioProcessorValueTreeState::getRawParameterValue`
(`lib/JUCE/modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.h:340-346`) returns
"a pointer to a floating point representation of a particular parameter which a realtime process can
read to find out its current value" — the documented intended pattern is exactly what its return type
implies: **fetch the `std::atomic<float>*` once, hold the pointer, and dereference it repeatedly** in the
real-time context, not re-resolve it by string every time. Separately, `AudioProcessor::processBlock`'s
own doc (`lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessor.h:208-210`) states
plainly: *"Be very careful about what you do in this callback - it's going to be called by the audio
thread, so any kind of interaction with the UI is absolutely out of the question."* The broader
principle this violates — no heap allocation, no locks, no unbounded-time operations on the audio
thread — is standard real-time audio engineering practice (not literally spelled out word-for-word in
this specific header, worth being honest about that distinction), but JUCE's own `getRawParameterValue`
return-type choice (a raw atomic pointer, meant to be cached) is itself the documentation of the
intended usage pattern.

**Consequence**: real, but bounded — this only runs on `noteOn()`, not per-sample (`readSample()` reads
already-resolved values cached in `ActiveNote::volumes`/`phases`, which is correctly real-time-safe).
Still, 1,024 heap allocations + 1,024 hash-map lookups on every note-on is measurable, avoidable audio-
thread cost — worse under fast repeated note-on events (trills, arpeggios, chord retriggering).

**Suggested fix direction**: cache the 1,024 `std::atomic<float>*` pointers once (e.g. at construction
or `prepareToPlay`, indexed by harmonic), and have `noteOn()` dereference the cached pointers directly
instead of calling `getParameterValue(juce::String)` at all. This ties directly into this project's own
earlier-flagged parameter-pre-allocation concern (prior research pass, section A.4): if Overtone's
per-harmonic parameters are eventually reduced to a smaller macro-exposed set per that recommendation,
this hot-path cost shrinks proportionally — the two findings compound, they're not independent.

### B.2 — Lifetime-unsafe raw `this` capture in `MessageManager::callAsync`, `HarmonicEditor.cpp`

**File/line**: `src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp:97,110` — both inside
`HarmonicEditor::parameterChanged()`.

**Current code**: `juce::MessageManager::callAsync([this, i, newValue] { ... harmonic_volumes[i]->setValue(...) ... })`
— captures `this` (the `HarmonicEditor`) by raw pointer, dereferenced later, asynchronously, on the
message thread.

**What JUCE's own docs say**: `juce::Component::SafePointer`
(`lib/JUCE/modules/juce_gui_basics/components/juce_Component.h:2375-2386`) documents exactly this
scenario: *"Holds a pointer to some type of Component, which automatically becomes null if the
component is deleted. If you're using a component which may be deleted by another event that's outside
of your control, use a SafePointer instead of a normal pointer to refer to it, and you can test whether
it's null before using it to see if something has deleted it."* An async callback dispatched via
`callAsync` and executed at some later, unpredictable point is exactly "an event outside your control"
relative to the capturing component's lifetime.

**Consequence**: **this is actually correct today** in the sense that `parameterChanged` itself already
does the right thing by using `callAsync` at all (see B.3's positive note below) — the gap is narrower:
if a `HarmonicEditor` is destroyed (plugin editor closed, or a future per-lane teardown once multiple
oscillator lanes exist) while a `parameterChanged`-triggered async callback is still in flight — plausible
during rapid parameter automation combined with UI teardown — the callback fires against a dangling
`this`, a real use-after-free. Low-frequency, hard-to-reproduce-by-hand, exactly the class of bug JUCE's
own `SafePointer` exists to close.

**Suggested fix direction**: capture `juce::Component::SafePointer<HarmonicEditor>(this)` by value
instead of raw `this`, and check `.getComponent() != nullptr` inside the lambda before touching
`harmonic_volumes`/`harmonic_phases`. A two-line change per call site, both already in the same file.

### B.3 — Positive confirmation: `HarmonicEditor::parameterChanged` already does the hard part correctly

Worth stating explicitly, since B.2 could otherwise read as more alarming than warranted: JUCE's own
`AudioProcessorValueTreeState::Listener::parameterChanged` doc
(`juce_AudioProcessorValueTreeState.h:356-360`) warns that this callback may fire from a non-message
thread and that touching UI directly from it is unsafe. `HarmonicEditor::parameterChanged` already
wraps its UI-touching work in `juce::MessageManager::callAsync` (`HarmonicEditor.cpp:97,110`) — the
correct, documented pattern — rather than the common beginner mistake of updating a `juce::Slider`
directly inside the callback. Only the `this`-capture lifetime detail (B.2) needs tightening, not the
overall approach.

### B.4 — `TextLabelDraggableComponent`'s hand-rolled drag doesn't call the unbounded-mouse-movement mechanism `Slider` itself uses for the same interaction

**File/line**: `src/Graphics/Components/TextLabelDraggableComponent.cpp:35-41` (`mouseDrag`).

**Current code**: computes `dy = dragStartY - e.getPosition().y` directly from absolute mouse position
each `mouseDrag` call, with no cursor-hiding or position-wrapping — the OS cursor is free to hit the
physical screen edge, at which point `e.getPosition()` stops changing in that direction and the drag
gesture can no longer continue, regardless of how much further the user tries to move the mouse.

**What JUCE's own docs/code say**: `MouseInputSource::enableUnboundedMouseMovement(bool isEnabled, bool
keepCursorVisibleUntilOffscreen)` (`lib/JUCE/modules/juce_gui_basics/mouse/juce_MouseInputSource.h:205-225`)
exists specifically to lift this limitation — confirmed (not just documented but actually used) at
`lib/JUCE/modules/juce_gui_basics/widgets/juce_Slider.cpp:848`, where `Slider`'s own internal drag
handler calls `e.source.enableUnboundedMouseMovement(true, false)` during a linear/rotary drag gesture —
the exact same interaction category `TextLabelDraggableComponent` reimplements from scratch. With this
enabled, JUCE hides the cursor and lets it move in a virtual unbounded space, re-centering the OS
pointer as needed, so a drag gesture never runs out of physical screen room.

**Consequence**: concretely reachable, not theoretical — `Constants::draggableTextLabelSensitivity =
0.0005f` (`Constants.h:27`) means traversing the full normalized 0..1 range requires 1/0.0005 = **2,000
pixels of cumulative vertical mouse movement**. On any display under ~2,000px tall (the large majority
of real monitors), a single continuous drag physically cannot reach the far end of a parameter's range
before the cursor hits the screen edge and stops registering further movement in that direction — the
user would have to release, reposition, and drag again to continue, a real, avoidable UX papercut for
exactly the kind of fine-value-entry field (octave/semitone/cent/coarse-pitch/frequency-offset) this
component exists for.

**Suggested fix direction**: call `event.source.enableUnboundedMouseMovement(true)` in `mouseDown`
(mirroring `Slider`'s own pattern) and disable it in `mouseUp`. This is a small, mechanical fix, and
worth folding into whichever future pass reconciles `conventions.md`'s already-flagged "no settled
pattern for drag-to-change-value widgets" inconsistency (prior research pass, referenced in A.2/A.5) —
if `TextLabelDraggableComponent` and `BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent` are
ever unified onto one drag idiom, this fix should land as part of that, not patched onto the soon-to-be-
replaced custom implementation in isolation.

### B.5 — `MenuDropdownComponent` reimplements outside-click dismissal that `juce::CallOutBox` already provides

**File/line**: `src/Graphics/Components/MenuDropdownComponent.h:82-102` — the private nested
`OutsideClickWatcher` class, built on `Desktop::getInstance().addGlobalMouseListener()`.

**Current code**: a hand-written `juce::MouseListener` subclass that globally listens to every mouse-
down event system/plugin-wide, with manual `start()`/`stop()` lifecycle tied to the dropdown's
open/close state, to detect "the user clicked outside the open list" and close it.

**What JUCE's own docs say**: `juce::CallOutBox`
(`lib/JUCE/modules/juce_gui_basics/windows/juce_CallOutBox.h:38-50,109-111`) is documented as exactly
this use case: *"A box with a small arrow that can be used as a temporary pop-up window to show extra
controls when a button or other component is clicked... similar to having a popup menu attached to a
button."* Its `launchAsynchronously()` helper *"will continue to run modally until the user clicks on
some other component, at which point it will be dismissed and deleted automatically"* — built-in,
self-contained outside-click dismissal with automatic lifetime management, no global listener or manual
start/stop bookkeeping required. It even exposes `setDismissalMouseClicksAreAlwaysConsumed()` for
controlling whether the dismissing click also reaches the component underneath — a nuance
`MenuDropdownComponent`'s own hand-rolled version would have to separately solve if it ever needed it.

**Consequence**: not a bug — `MenuDropdownComponent`'s current approach works — but it's more surface
area (a whole nested class, a global listener with lifecycle to get right, `Desktop`-wide event traffic)
than the problem needs, for behavior JUCE already ships as a purpose-built, tested primitive. This is
exactly the kind of "non-idiomatic but not currently harmful" finding worth recording rather than
fixing reactively — this pattern (a popup that dismisses on outside click) will very likely recur (the
Effects Patcher's node-creation context menu, per a prior research pass's A.3/A.9 notes, needs the same
behavior) so it's worth deciding once, for `MenuDropdownComponent` and every future popup alike, whether
to standardize on `CallOutBox` going forward rather than re-deriving the global-listener pattern each time.

**Suggested fix direction**: not urgent for the existing, working `MenuDropdownComponent` — but flag
`CallOutBox` as the default answer the next time any new dismiss-on-outside-click UI is built (the
Effects Patcher's node search menu is the next likely candidate, per the previous research pass).

### B.6 — `AudioProcessorParameterGroup`: a real, ready JUCE mechanism, but only a partial answer to the parameter-scaling problem

Confirmed directly (`lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessorParameterGroup.h:39-48`)
and independently corroborated by a background research pass (below): JUCE ships hierarchical parameter
grouping (`AudioProcessorParameterGroup`, nestable, attached via `AudioProcessor::addParameterGroup`) —
letting a host's generic editor/automation-lane UI present, say, "Oscillator 1 → Harmonics → Harmonic 12
→ Volume" as a collapsible tree rather than a flat list of 1,024+ entries. **This directly helps the
host-navigability half of the parameter-pre-allocation concern from the prior research pass (section
A.4)** — but it does not reduce the actual registered parameter count, memory footprint, or plugin scan
time, and (per the corroborating research below) AU hosts specifically can't even render nested
subgroups, only VST3/AUv3 can. It's a genuine, low-effort win worth adopting regardless of whether the
macro-exposure reduction from A.4 is also pursued — the two are complementary, not alternatives to each
other, and adopting grouping doesn't preclude also cutting the raw count later.

### B.7 — `AudioProcessorGraph` is a strong, production-proven foundation for the Effects Patcher engine, including its feedback-loop handling

Confirmed directly: `AudioProcessorGraph` (`lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessorGraph.h:38-53`)
is a full node/connection graph engine — `addNode()`/`addConnection()`, arbitrary topology, and (per its
own `.cpp`, `juce_AudioProcessorGraph.cpp:1191`) it **already handles cyclic/feedback connections**: when
building its internal render sequence, if a source node's output can't be found yet ("if not found, this
is probably a feedback loop" — read directly from the source, not just recalled), it substitutes a
read-only empty (silent) buffer for that block and applies the correct delay compensation
(`addDelayChannelOp`) — precisely the "break each cycle with a one-block-delay" technique the very first
research pass on this project (section A.4) recommended as the standard fix, here confirmed to already be
built into JUCE's own graph engine, not something this project would need to invent. This is the same
engine `extras/AudioPluginHost` (JUCE's own plugin-hosting demo app) runs in production. **Caveat,
corroborated below**: JUCE ships no ready-made cable/canvas UI to go with it — `extras/AudioPluginHost/
Source/UI/GraphEditorPanel.h/.cpp` is a real, hand-built reference implementation of exactly that (node
boxes, drag-to-connect cables) sitting on top of `AudioProcessorGraph`, but it lives in `extras/` (a
separate example app, not a linkable module) and would need to be read and adapted, not linked directly.
**Recommendation**: adopt `AudioProcessorGraph` directly as the Effects Patcher's execution engine rather
than hand-rolling a graph/topological-sort/cycle-handling system from scratch (as speculated might be
needed in the first research pass) — this is a materially better starting point than assumed at the
time, and `GraphEditorPanel` is a legitimate, concrete study reference for the canvas UI half.

### B.8 — Corroborating research pass: further JUCE-native building blocks mapped to `plugin-vision.md`

A background research agent independently investigated the same JUCE submodule for additional
vision-relevant features, confirming B.6/B.7 above and adding real, concrete, additional findings:

- **Per-lane oversampling — `juce::dsp::Oversampling<SampleType>`** (`juce_dsp/processors/juce_Oversampling.h`):
  a ready, production-grade oversampling processor supporting 2x/4x/8x/16x via `FilterType::filterHalfBandFIREquiripple`
  (linear phase, higher latency) or `filterHalfBandPolyphaseIIR` (lower latency, phase compromise near
  Nyquist) — a real, exposable-or-hidden tradeoff. `getLatencyInSamples()` reports latency
  (`useIntegerLatency` flag needed since DAWs require integer plugin-wide latency). Each instance is
  fully independent, so per-lane independent factors (as the vision wants) work with zero cross-talk —
  **but** the prior research pass's oversampling/Mixer-Matrix "shared elevated-rate zone" concern
  (section A.4) stands exactly as flagged: `Oversampling` gives you the latency number per lane, but
  aligning/compensating differing latencies *across* lanes before they're summed in the matrix remains
  this project's own responsibility, not something the class solves automatically. **Strong fit**, with
  that one integration caveat unchanged.
- **MPE — confirmed a real middle path exists.** `MPEInstrument` (state-tracking only, no rendering
  pipeline) can be adopted standalone without touching the existing `OvertoneEngine`/`ActiveNote` voice
  model; `MPESynthesiserBase` (the full rendering replacement) would be an all-or-nothing swap of that
  model — a real architectural commitment, not incremental. For the specific "per-note aftertouch as a
  cheap modulation source" idea flagged in the prior research pass, the simplest path needs **no MPE at
  all**: plain `juce::MidiMessage::isAftertouch()`/`getAfterTouchValue()` (standard MIDI 1.0 polyphonic
  key pressure) works with any keyboard that sends it, independent of MPE zone/channel infrastructure.
  **Partial fit** for full MPE; **direct, simple fit** for the cheaper aftertouch-only version.
- **Undo/redo — nearly free, and half-built already.** Confirmed independently: `ParameterRegistry`
  (`ParameterRegistry.cpp:16-24`) already has *two* constructors — the one actually used takes no
  `UndoManager`, but a second, currently-unused overload already accepts
  `juce::UndoManager* undoManager` and threads it straight into the `apvts` constructor. Since every
  `AudioProcessorValueTreeState` mutation optionally routes through an attached `UndoManager`
  (`juce_UndoManager.h`), getting undo/redo for every APVTS-backed parameter in this project is: add a
  `juce::UndoManager` member to `AddictiveAudioProcessor`, switch to the already-written second
  `ParameterRegistry` constructor, and wire two commands to `undoManager.undo()`/`.redo()`. This
  strengthens the "cheap, near-term win" framing this item already had in the prior research pass (A.13's
  sibling recommendation, A.7 item 9) — the plumbing for it is already sitting unused in this exact repo,
  not merely "JUCE supports this in general." **Strong fit, concretely actionable today.**
- **Accessibility action vocabulary confirmed limited, as suspected.** `AccessibilityActionType`
  (`juce_gui_basics/accessibility/enums/juce_AccessibilityActions.h`) is exactly `press`/`toggle`/`focus`/
  `showMenu` — no compound/custom-verb action exists. This directly confirms the prior research pass's
  A.12 finding: a non-drag modulation-assignment flow cannot ride on a special accessibility action and
  must be built from ordinary keyboard-triggered `press`/`showMenu` primitives, the same ones a sighted
  mouse user's UI would also use. Separately useful: `AccessibilityValueInterface::setValueAsString()`
  already lets a keyboard/screen-reader user type an exact value into any accessible control without
  dragging — solving half of "non-drag value entry" for free, for ordinary parameters (not modulation-
  routing assignment specifically, which still needs the two-step click flow recommended in A.12).
- **Math-expression remap modulator (from `TODO.txt`'s modulator list) — two real JUCE options,
  neither audio-thread-safe as-is.** `juce::Expression` (`juce_core/maths/juce_Expression.h`) parses
  simple arithmetic C-style expressions with user-supplied symbol/function resolution (no built-in
  `sin`/`pow` etc. — you provide them via a `Scope` subclass) — lightweight but arithmetic-only. The
  heavier `juce_javascript` module (`juce_JavascriptEngine.h`, wrapping QuickJS, ES2023) offers a full
  expression/scripting engine with an execution-time cap — a much better fit for the planned Command
  System console specifically than for a per-sample modulator. **Neither is safe to invoke inside the
  audio-thread hot loop directly** (string parsing, dynamic dispatch, potential allocation) — the
  realistic integration for the "math expression remap" modulator is control-rate evaluation into a
  cached coefficient/small lookup table, the same "resolve at control-rate, read a cache on the audio
  thread" shape this project already uses elsewhere (e.g. `StateColorConfig` resolution, config-driven
  values generally) — not a new pattern to invent.
- **MSEG/freeform envelope curves — confirmed genuinely absent from JUCE, honestly.** No spline/curve-
  editor primitive exists anywhere in `juce_dsp`/`juce_audio_basics` for irregularly-spaced, user-
  editable breakpoints with per-segment curve types (an MSEG's actual requirement) — the interpolators
  that do exist (`CatmullRomInterpolator` etc., `juce_audio_basics/utilities/juce_Interpolators.h`) are
  fixed-ratio streaming resamplers for continuous audio, a different problem shape, and their actual
  curve math is a private implementation detail, not reusable public API. This is genuinely custom work
  if pursued — flagged honestly rather than forcing a fit, consistent with the prior research pass's own
  framing of this as a real, unaddressed gap (A.3).
- **Visualizer/oscilloscope — real groundwork exists but only partially.** `juce::dsp::FFT`
  (`juce_dsp/frequency/juce_FFT.h`) with `performFrequencyOnlyForwardTransform()` is genuinely usable,
  documented groundwork for a spectrum display, with `examples/Audio/SimpleFFTDemo.h` as a working
  reference. `juce::AudioVisualiserComponent` (`juce_audio_utils/gui/juce_AudioVisualiserComponent.h`)
  covers only a basic scrolling-waveform display and says so itself in its own doc comment ("only
  designed as a quick-and-dirty class for simple tasks... you'll probably want to create your own
  component" for anything more capable) — so this closes part of the "no visualizer in the vision" gap
  flagged in the prior research pass (A.3), but a real Serum/Vital-style multi-mode analyzer remains
  custom `Component::paint()` work consuming the FFT data, not something to expect off-the-shelf.

### B.9 — Net effect on the prior two research passes' recommendations

None of the above changes the *priorities* set in the prior two appendix sections (A.7's condensed
action list) — but several items are now known to be cheaper or better-grounded than assumed at the
time, worth re-reading with this in mind: the Effects Patcher (A.7 item, originally flagged as needing
its own cycle-detection/topology design) now has a strong, production-proven starting engine
(`AudioProcessorGraph`) rather than needing one designed from scratch; undo/redo (A.7 item 9, "cheap,
bundle it in") turns out to be closer to a one-line change than a design task, given the unused
`ParameterRegistry` constructor already sitting in this repo; and the parameter pre-allocation problem
(A.4/A.6, still the highest-leverage unresolved item) gains one legitimate partial mitigation
(`AudioProcessorParameterGroup`) worth adopting alongside, not instead of, the macro-exposure direction
already recommended.

### B.10 — Independent misuse-audit pass: confirms B.1, and adds three more findings

A second background agent independently audited the codebase against the real JUCE headers for API
misuse (not given my own B.1-B.7 findings in advance). It landed on **the same B.1 finding
independently** — with one extra, useful detail: it traced `apvts.getRawParameterValue()` one level
deeper into `juce_AudioProcessorValueTreeState.cpp:381-387` and confirmed the lookup is a literal
`adapterTable.find(paramID)` hash-map probe, not just "some internal resolution" — reinforcing B.1's
cost estimate rather than changing it. It also surfaced three more findings worth recording:

- **`OvertoneEngine::noteOn()`'s `activeNotes.push_back(note)` can reallocate on the audio thread, and
  nothing enforces the `maxNotes` polyphony cap.** `prepareToPlay` calls `activeNotes.reserve(maxNotes)`
  (`maxNotes = 32`, `PluginProcessor.h:65`), but `noteOn()` never checks `activeNotes.size()` against
  that cap before pushing — if more than 32 notes are ever concurrently active (stuck notes via sustain
  pedal, fast retriggering before a matching `noteOff` arrives), the vector silently reallocates,
  triggering a heap allocation plus a large memcpy of every existing multi-kilobyte `ActiveNote` (each
  ~16.4KB per the first research pass's A.4 estimate) — on the audio thread. This is a second, distinct
  instance of the same B.1 class of problem, and also a plain correctness gap: the vision's own "1-32
  voices" limit (`plugin-vision.md` §5, already confirmed matching `maxNotes` in the first research
  pass's A.14) isn't actually enforced anywhere, so it's silently violable rather than a hard ceiling.
  **Fix direction**: cap `activeNotes.size()` at `maxNotes` (stealing the oldest/quietest voice, or
  ignoring new notes past the cap) so `reserve()`'s guarantee is load-bearing, and construct in place
  (`emplace_back`, or recycle inactive slots) rather than building a temporary `ActiveNote` and copying it.
- **`getStateInformation`/`setStateInformation` being empty stubs (already flagged in the first research
  pass, section A.13, as a cheap independent win) turns out to be a stronger violation than "just
  unimplemented."** This agent read JUCE's own doc for `getStateInformation`
  (`juce_AudioProcessor.h:1122-1134`) and found it's phrased as a **contractual "must"**: *"This must
  copy any info about the processor's state into the block of memory provided, so that the host can
  store this and later restore it"* — with the header explicitly pointing at the intended helper
  functions, `copyXmlToBinary()`/`getXmlFromBinary()`, for exactly this XML/`ValueTree` round trip. This
  sharpens A.13 from "a nice-to-have not yet built" to "an explicitly-documented contract currently
  unmet outright" — same recommendation as before (pick this up as an independent, low-risk task
  whenever one's wanted), now with the exact two-line fix shape confirmed: `getStateInformation` →
  `copyXmlToBinary(*registry.getAudioProcessorValueTreeState().copyState().createXml(), destData)`;
  `setStateInformation` → parse via `getXmlFromBinary`, then `apvts.replaceState(juce::ValueTree::fromXml(*xml))`.
- **`BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent` override `juce::Slider`'s methods that
  are explicitly Doxygen-tagged `@internal`** (`paint`, `mouseDown`, `mouseDrag`, etc. — confirmed
  directly at `juce_Slider.h:990-1004`), bypassing the class's actual documented extension surface
  (`LookAndFeelMethods`, e.g. `drawLinearSlider`/`drawLinearSliderThumb`, and hooks like
  `startedDragging()`/`stoppedDragging()`). Concrete, sharp consequence found: because the project's
  `mouseDrag` override never chains to `Slider::mouseDrag`, `Slider`'s own built-in
  `setPopupDisplayEnabled()` and velocity-based drag mode are silently dead code paths on these two
  components — configuring either would have zero effect. **Assessed as non-idiomatic but currently
  harmless** (the reimplementation is careful and works) rather than an active bug — the real cost is
  future: this can't participate in a project-wide `LookAndFeel` later, and any drag/velocity/hit-testing
  edge case JUCE has already solved internally has to be independently re-solved here. Not urgent to
  change, but worth knowing before a future `LookAndFeel`-based reskinning system is ever designed —
  these two components would need to be rewritten to use the documented extension points first.

**Two items independently checked and confirmed *not* to be problems** (worth recording, since a review
that only reports issues risks looking more alarming than warranted):
- **`MenuDropdownComponent::OutsideClickWatcher`'s use of `Desktop::addGlobalMouseListener` (flagged in
  B.5 above as "more surface area than the problem needs, given `CallOutBox` exists") is independently
  confirmed to be the correct low-level JUCE pattern, not a workaround** — this agent found JUCE's own
  `PopupMenu.cpp:392-395` uses the identical call for the identical stated reason ("drags that are
  started on a button that displays a menu won't reach the menu" otherwise). **Reconciling this with
  B.5**: both findings are true simultaneously and don't actually conflict — `addGlobalMouseListener` is
  confirmed as the correct low-level primitive for "detect a click outside," and `CallOutBox` is a
  higher-level convenience class that most likely uses this same mechanism internally, just packaged
  with automatic lifetime management so a caller doesn't need to hand-write a nested watcher class.
  B.5's actual recommendation stands only at that framing: not "the current code is wrong," but "the
  next time this exact need recurs (the Effects Patcher's node-search popup is the likely next case),
  reach for `CallOutBox` first rather than re-deriving the global-listener-plus-nested-class shape by
  hand" — `MenuDropdownComponent` itself needs no change.
- **`PanelComponent::close()`'s `delete this` (reached through a header close-button's `onClick` chain)
  looked risky at first inspection but is a JUCE-supported pattern**: `juce::Button::mouseUp`/
  `sendClickMessage` (`juce_Button.cpp:410-434,484-501`) wrap the click callback in a
  `WeakReference`/`BailOutChecker` specifically so a listener is allowed to delete the button (or its
  owner) synchronously during the callback — confirmed directly from JUCE's own `Button` implementation,
  not assumed safe by convention.

### B.11 — Closing note on this third pass

Between B.1-B.9 (my own direct verification plus one feature-mapping agent) and B.10 (an independent
misuse-audit agent), every major finding either corroborated across two independent sources (B.1/noteOn,
the CallOutBox/addGlobalMouseListener reconciliation) or stood on its own with a direct, cited header
reference — nothing here rests on a single unverified claim. The two genuinely new, concrete, low-risk
fixes worth picking up independently of any larger planning session (matching the "cheap now" framing
the first two research passes already established): caching the 1,024 harmonic parameter pointers
(B.1) and enforcing the `maxNotes` polyphony cap (B.10) are both small, contained changes to
`OvertoneEngine`/`ParameterRegistry` alone, don't touch any other system, and directly remove real
audio-thread real-time-safety violations rather than being speculative future-proofing.

---

**A fourth research pass (Granular Interface Component Inventory, C.1–C.8) was run after this point and
has since been fully distributed via a grilling session (2026-07-04)** — nothing was deleted without
being reported elsewhere, per that session's ground rules. Its ~95-entry component inventory now lives
in `docs/overviews/2026-07-04_future-architecture-snapshot.md` §1 (replacing that section's prior
coarser version); its confirmed cross-cutting conventions live in `docs/conventions.md` ("Component and
config architecture" → "Shared widget shape, not independent near-duplicates") and the overview doc's
§1 intro; its one genuine existing-code fix became Phase 3.3 of the StateColorConfig plan; and its one
vision-level gap (a global key/scale concept) became a new row in `plugin-vision.md` §17. The original
research text is preserved verbatim at
`docs_old/plans/2026-07-04_interface-component-inventory-appendix.md` for historical reference.

---

## Session Findings — Testing-System Implementation & Screenshot/Font Review (2026-07-05)

Not an autonomous research pass like A/B/C above — these are bugs and open questions surfaced directly
while implementing and using `docs_old/plans/2026-07-04_testing-system.md` (now closed/archived), plus
two items the developer flagged directly after reviewing the new screenshot baselines. Recorded here,
not fixed, per the same "flag rather than derail" precedent the rest of this appendix already follows.

### D.1 — `Cordic::cos()` has a real sign bug in quadrants II and IV

**File/line**: `src/Core/Util/Cordic.cpp:22-27` (`Cordic::cos()`), root cause in
`reduceAngleForCordic()` (`Cordic.cpp:29-59`).

Caught by `CordicTests.cpp` (`src/Tests/UnitTests/CordicTests.cpp`) on its first real run — 14/64 test
points failed, all sign-flipped (matching magnitude, opposite sign), all at angles in `(pi/2, pi)`
(Quadrant II) or `(3pi/2, 2pi)` (Quadrant IV). **Root cause**: `reduceAngleForCordic`'s `r.sign` field
(`Cordic.cpp:37,43,49,55`) is derived from **sine's** per-quadrant sign (positive in QI/QII, negative in
QIII/QIV) and applied identically to both `Cordic::sin()` (`Cordic.cpp:15-20`) and `Cordic::cos()`
(`Cordic.cpp:22-27`) — correct for `sin` in all four quadrants, and correct for `cos` in QI/QIII (where
`cos`'s sign happens to coincide with `sin`'s), but **wrong for `cos` in QII/QIV** (`cos` is negative in
QII and positive in QIV — the opposite of `sin`'s sign there). `Cordic::cos()` needs its own
quadrant-sign derivation, not the shared one `reduceAngleForCordic` currently returns. Not fixed —
flagged to avoid derailing the testing-system plan when it was found; pick up as its own small fix.

### D.2 — `OvertoneEngine`'s default-preset output regularly exceeds +/-1.0

**File/line**: `src/Generators/OvertoneGenerator/OvertoneEngine.cpp` (`readSample()`/`noteOn()`);
default harmonic volumes from `ParameterConfigs::harmonicVolumeDefault()` (`ParameterConfigs.h:25-28`,
`0.67f / (index + 1)` per harmonic, summed across all 512).

Caught while calibrating the null-testing system's (§5) first baselines (2026-07-05): the default
preset's raw float render peaks around `1.23` — comfortably past full scale. This is a DSP
gain-staging matter (the engine itself, or a future limiter/normalize stage), not a testing-harness
bug — the harness itself was fixed to store baselines as 32-bit float WAV specifically so it stops
silently clipping this against its will (16-bit int WAV storage was hard-clipping the baseline to
+/-1.0, causing every fresh render to "fail" against the clipped baseline by a small but fully
deterministic amount — see `docs/lessons.md`, 2026-07-05). Not fixed here; pick up as its own task —
worth deciding whether this is intentional headroom-for-mixing behavior or wants a limiter/normalize
stage before it reaches the DAW.

### D.3 — `cmake --build <dir> --target <name>` against the Visual Studio generator can silently skip newly added source files

**File/line**: `scripts/build_debug_tests.py` (`build()`), discovered while adding
`src/Tests/NullTestRunner.cpp`/`.h`.

Building a single target directly (rather than the whole `.sln`) bypasses the `ZERO_CHECK` target that
would otherwise notice `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` picked up a newly added `.cpp`/`.h`
under `src/Tests/` and reconfigure automatically — the stale project file keeps building the old source
list, producing an unresolved-external linker error rather than a missing-file error. Fixed in
`scripts/build_debug_tests.py` (always reconfigures before building); also recorded in
`docs/conventions.md` ("Testing" section) and `docs/lessons.md` (2026-07-05) so it isn't rediscovered
the same way in a different script later.

### D.4 — Components that rely on a parent's background fill render with no visible background when screenshotted standalone

Flagged by the developer after reviewing the new screenshot baselines (`tests/screenshots/`, §6).
Confirmed by direct source read: `HeaderComponent::paint()` (`HeaderComponent.cpp:56-91`) draws only
outline lines, decorative bars, and title text — no `fillAll`/`fillRect` background call anywhere in
it. Same for `TextLabelStaticComponent::paint()` (`TextLabelStaticComponent.cpp:34-44`) — font/colour
setup and `drawText` only. By contrast, `PanelComponent::paint()` (`PanelComponent.cpp:41-53`),
`ButtonTextComponent`/`ButtonIconComponent`/`MenuItemComponent`/`MenuDropdownComponent::paint()` all
call `fillAll`/`fillRect` first.

**Not yet determined whether this is a real gap or working as designed** — in real usage,
`HeaderComponent` is always a child of a `PanelComponent` that already fills the shared background
underneath it, so a header never needs its own fill. `ScreenshotTestRunner` renders each key
standalone (§6's own registration table constructs e.g. `HeaderComponent` directly, no parent panel
underneath), so components in this "relies on parent fill" category show a transparent/blank backdrop
in their baseline PNG — which may just be an artifact of testing a child component out of its normal
composition context, or may be worth deciding that the screenshot harness should snapshot these
against a representative parent-coloured backdrop for a more readable baseline. Needs a decision, not
a code read — which of `ConfigKeys.md`'s per-key entries are genuinely meant to be self-filling
containers vs. transparent overlays isn't written down anywhere today.

### D.5 — All fonts appear visually identical across differing `FontManager::Type` configs

Flagged by the developer directly, verbatim intent preserved: **check whether there's an issue getting
fonts from `FontManager` — trace how font information flows from a component's config through to
`FontManager` before it reaches the screen, and check whether any fallback path is silently
triggering** (font-not-found, a config/key mismatch, etc.). `FontManager` (`FontManager.h:30-37`)
defines 5 types (`Main`, `Header`, `Header_italic`, `Small`, `Icon`), each config (`ButtonTextConfig`,
`HeaderConfig`, `TextLabelStaticConfig`, etc.) carries its own `FontManager::Type` field, and every
component's `paint()` resolves it via `FontManager::getInstance().get(config.getFont())...` — but the
observed symptom (every rendered label/button visually shows the same typeface regardless of which
`Type` its config actually names) suggests either `FontManager::loadFonts()` isn't correctly loading
distinct typefaces per `Type` (e.g. several `Type` entries silently mapping to the same underlying
`juce::Font`/`BinaryData` resource), or every lookup is hitting the same fallback path. Not
investigated yet — flagged for a dedicated look at `FontManager.cpp`'s `loadFonts()` implementation
next to `res/Fonts/` and the `BinaryData::*` font resources it should be loading from.

### D.6 — `UserSettingsManager` should be rechecked against `docs/conventions.md`

Flagged by the developer directly: recheck `src/Core/Settings/UserSettingsManager.h`/`.cpp` against
the conventions this project has settled since it was written (2026-07-04/05, during the testing-system
plan) — it may not fully match the established singleton/manager patterns (`ColorManager`,
`FontManager`, `ConfigFactory`) or may reveal a real ambiguity worth resolving via a `/grill-me`
session rather than a quick fix. Not investigated yet — flagged for a dedicated look, cross-referencing
`conventions.md`'s "Single owning collection per object type" section and the class's own current
`load()`-takes-a-path design (already documented as a deliberate departure from the other managers'
hardcoded-location pattern, see `docs_old/plans/2026-07-04_testing-system.md` §3).
