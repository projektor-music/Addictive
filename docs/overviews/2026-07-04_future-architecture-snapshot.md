# Future Architecture Snapshot — 2026-07-04

**This is a snapshot in time, not a committed implementation plan.** It captures how the
Addictive plugin's forward-looking architecture is currently understood, derived solely from
`docs/plugin-vision.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/structure.md`, and
`TODO.txt` as they exist on 2026-07-04. Nothing here has been decided in a planning session; it is
a synthesis pass over existing docs, produced to surface the shape of the problem before any of it
is designed in detail. Where a point is directly stated in `plugin-vision.md` (or another source
doc) that is noted; everything else is this document's own inference, flagged as such.

Throughout, **[VISION]** marks something directly stated in a source doc, and **[INFERRED]** marks
this document's own synthesis/extrapolation. Most entries are a mix, so the flag is placed at the
specific claim it covers rather than the whole paragraph.

---

## 1. Potential future UI components for the interface

Only two composite `Units/` (`PresetBrowserComponent`, `TuningComponent`) and eleven
`Components/` exist today (see `docs/structure.md`). Everything below is new surface area implied
by `plugin-vision.md` and `TODO.txt`, organized by which part of the interface it belongs to.
Each entry names the likely component family per the config-driven convention in
`docs/conventions.md` (a component resolves a `const XxxConfig&` from `ConfigFactory` by key;
composites live in `Units/`, low-level widgets in `Components/`).

### 1.1 Global header additions
- **Manual-mode / manual-PDF buttons** — **[VISION §6, TODO.txt]** Two buttons per header: one
  toggles "manual mode" (clicking any child of that header's owning component shows a
  component-specific tooltip), the other opens the plugin's manual (PDF or in-plugin `.md`
  renderer). **[INFERRED]** Likely two more `ButtonIconComponent` instances hosted by
  `HeaderConfig`, the same way `close`/`minimize` keys work today — extending `HeaderConfig`'s
  optional-key pattern rather than a new component family. The manual-mode *tooltip renderer*
  itself is more likely a new small `Components/` widget (a floating text popup) than a `Unit`.
- **Randomize button** — **[VISION §TODO.txt]** Listed alongside preset browser/menu as a
  candidate header component. **[INFERRED]** A third `ButtonIconComponent` key on `HeaderConfig`,
  no new component family needed.
- **Menu button** — **[VISION TODO.txt]** Not detailed beyond being listed. **[INFERRED]**
  Plausibly opens a `MenuDropdownComponent` (which already exists) populated with
  component-specific actions — extends the existing Menu family rather than inventing one.
- **Per-component preset browser (already partly built)** — **[VISION §7]** `PresetBrowserComponent`
  exists today (`src/Graphics/Units/PresetBrowserComponent`) but the vision doc's preset *scope
  rule* (§7: a component preset saves only what its own UI/audio code owns) and the *global*
  preset browser living in the header tab-switcher row (§6 top-level layout) are not yet
  distinguished in code. **[INFERRED]** Likely the same `PresetBrowserComponent`/`PresetBrowserConfig`
  reused at two different owner scopes (global header vs. per-oscillator/effect/modulator header),
  rather than two separate component types — consistent with "configs hold shared style, content
  is a ctor arg."

### 1.2 Logging / command window
**[VISION §10, TODO.txt — both sources describe the same feature and list near-identical
sub-components]**. This is the most concretely specified not-yet-built UI cluster in the docs.
TODO.txt gives explicit proposed names (marked there as "think of proper names later to follow
convention" — i.e. provisional, not frozen):
- **Terminal text display** (TODO.txt: `TerminalTextDisplay`) — scrolling read-only log output,
  top-or-bottom start configurable, appends-below or pushes-up depending on that setting, single
  color/font for now. **[INFERRED]** New `Components/` family — closest existing analog is
  `TextLabelStaticComponent`, but the scrolling/appending behavior and multi-line buffer make it
  its own component, likely config-paired (`TerminalTextDisplayConfig`) per convention.
- **Typable text field** (TODO.txt: `TypableTextField`) — single-line text input for commands.
  **[INFERRED]** New `Components/` family; JUCE's `TextEditor` wrapped in the project's config
  pattern, analogous to how `TextLabelDraggableComponent` wraps a bound parameter today.
- **Log-level dropdown** — reuses the existing `MenuDropdownComponent`/`MenuItemComponent` pair
  **[INFERRED]** — TODO.txt lists `MenuDropdown`/`MenuItem` here, but those already exist in
  `src/Graphics/Components/`, so this is konfiguration (a new `MenuDropdownType`/`MenuItemType`
  key set), not a new component.
- **Menu folder** — **[VISION TODO.txt, explicitly marked "not needed yet but might as well
  implement"]** A nested/grouping variant of the menu system (e.g. submenus). New addition to the
  Menu family, likely `MenuFolderComponent` alongside `MenuDropdownComponent`/`MenuItemComponent`.
- **Send-command icon button** — reuses existing `ButtonIconComponent` **[INFERRED]**, Enter key as
  an alternate trigger (an interaction detail, not a new component).
- The whole cluster composes into a **Unit** — **[INFERRED]** e.g. a `LogWindowComponent` /
  `CommandWindowComponent` in `Graphics/Units/`, following the `PresetBrowserComponent` model of
  combining several `Components/` into one named section, likely hosted in its own floating
  `PanelComponent` (a plugin-wide utility window, not tab content).
- **Rename note** — **[VISION TODO.txt]** `ButtonComponent` (an older/legacy name) should be
  renamed to `LabelButtonComponent` to disambiguate from the icon-button family now that there are
  multiple buttons — this is a housekeeping item on an existing component, not a new one, but is
  called out since it touches the same naming-convention machinery.

### 1.3 OSC tab
- **Oscillator-type picker ("+" slot)** — **[VISION §6.1]** Clicking the trailing "+" slot in the
  vertical oscillator scroll list opens an inline picker (Overtone / Wavetable / Basic).
  **[INFERRED]** Likely a small popup/inline menu — could reuse `MenuDropdownComponent`'s
  reparented-list-on-click pattern, or a new lightweight `Components/` picker if the visual design
  (icon tiles per type, per PhasePlant-style UX) doesn't fit a text dropdown.
- **Right-side routing strip** — **[VISION §6.1]** Interactive visualization of which mixer inputs
  the current oscillator feeds; reassignable and multi-destination from the strip itself, not
  read-only. **[INFERRED]** New `Units/` composite — needs to render a small graph/connection view
  and accept drag gestures, closer in spirit to the Effects Patcher's connection concept (§1.4)
  than to any existing widget; may end up sharing a low-level "cable/port" `Components/` primitive
  with the patcher if that's built first.
- **Wavetable and Basic oscillator UIs** — **[VISION §3]** Wavetable needs a waveform/frame
  position display and single-cycle import UI; Basic needs a waveform selector (sine/tri/saw/
  square + PWM), noise blend, pitch controls, filter, waveshaper. **[INFERRED]** Each is a new
  `PanelComponent` subclass under a new `src/Generators/WavetableGenerator/` and
  `src/Generators/BasicGenerator/` (mirroring `OvertoneGenerator/OvertoneComponent`), built from
  a mix of existing primitives (`BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent` for
  continuous params, `TextLabelDraggableComponent` for numeric fields) plus a genuinely new
  **waveform-selector** widget (a small icon-button row bound to an enum parameter) and a new
  **wavetable position/frame scrubber** widget — no existing component covers either.
- **Shared tuning/routing lock indicator** — **[VISION §3]** Tuning and routing are "locked" and
  preserved across oscillator type switches. **[INFERRED]** Possibly a small lock-icon affordance
  on `TuningComponent`/the routing strip — extends `TuningComponent`, not a new family.

### 1.4 Mixer tab
- **FM/AM/RM routing matrix** — **[VISION §2, §4.2]** Grid UI, rows = oscillators, columns =
  output buses, each cell has a mode selector (FM/AM/RM/pass-through) + depth control.
  **[INFERRED]** A genuinely new `Units/` composite (e.g. `MixerMatrixComponent`) — no existing
  grid/matrix widget exists in `Graphics/`. Each cell is plausibly its own small composite (a
  `MenuDropdownComponent` for mode + a `BoxSliderVerticalComponent`/knob for depth), repeated in
  a grid layout the matrix component owns.
- **Output mixer strip** — **[VISION §2, §6.2]** Per-bus volume, pan, solo, mute.
  **[INFERRED]** Composable from existing primitives: `BoxSliderVerticalComponent` (volume),
  a new **pan control** (no existing widget bends to this — likely a new small `Components/`
  widget, a horizontal center-anchored slider variant), and two `ButtonIconComponent`s (solo/mute)
  per bus strip, wrapped in a `Units/OutputMixerStripComponent`.

### 1.5 Effects tab (Patcher)
**[VISION §6.3, explicitly marked OPEN — "needs additional design passes"]**, so this section is
the least settled of all:
- **Canvas-with-cables surface** — **[VISION §6.3]** Free-form node canvas; right-click or a
  dedicated "+" button opens a searchable node-creation menu; drag between ports to connect;
  drag a cable end off a port to delete. **[INFERRED]** A wholly new component family — nothing in
  `Graphics/Components/` today handles freeform positioning, cable/bezier drawing, or zoom. Likely
  a new top-level grouping (`Graphics/Patcher/` or `Graphics/Units/Patcher...`) with at least: a
  **canvas/viewport** component (zoom + pan, keyboard-navigable per §14's accessibility mandate),
  a **node** component (reusing the "standard panel format" described in §6.3: header + preset
  browser + key params + small analyzer — i.e. `PanelComponent` + `HeaderComponent` +
  `PresetBrowserComponent` composed together, so effect nodes may not need a new component family
  at the node level, only at the canvas/cable level), and a **port/cable** primitive.
- **Node search/context menu** — **[INFERRED]** Reuses `MenuDropdownComponent`/`MenuItemComponent`
  with a text-filter field (pairing with the same `TypableTextField` needed for the command
  window in §1.2 — a candidate for a single shared filterable-list pattern).
- **Effect-specific visual analyzer** — **[VISION §6.3]** "small effect-specific visual analyzer"
  on each node's face. **[INFERRED]** A new rendering-only `Components/` widget family (e.g. a
  generic `AnalyzerDisplayComponent` parameterized per effect type) — not implied to be config-driven
  in the same way as static widgets, since its content is live audio data, but the frame/border
  chrome around it would still follow the config pattern.
- **Audio In / Audio Out anchor nodes** — **[VISION §6.3]** Always present, always visible
  regardless of zoom, for keyboard navigation. **[INFERRED]** Special-cased instances of the node
  component above, not a new type.

### 1.6 Mod Matrix tab
- **Vertical modulation strips** — **[VISION §6.4]** Serum-style, but strips read top-to-bottom
  instead of Serum's horizontal layout; direct assignment + depth editing + real-time metering
  inline. **[INFERRED]** A new `Units/` composite (e.g. `ModMatrixComponent`), likely built from a
  vertical stack of per-parameter strip widgets, each combining a small meter (new primitive,
  shared with the analyzer need above) with drag-to-assign depth controls.

### 1.7 Modulator panel (persistent, lower third)
- **Modulator card** — **[VISION §6.5]** Square card, key params visible on the face, reorderable
  by drag (except the anchored Global ADSR card, which has no header and isn't reorderable).
  **[INFERRED]** Likely a `PanelComponent` subclass (parallel to `OvertoneComponent` as the
  reference example in `conventions.md`), optionally hosting a `HeaderComponent` — the "no header,
  not reorderable" Global ADSR card maps directly onto `PanelConfig`'s existing
  `std::optional<HeaderType>` being `std::nullopt`.
- **Drag-to-assign gesture** — **[VISION §6.5]** Dragging a modulator card onto any parameter
  control assigns modulation. **[INFERRED]** A cross-cutting drag/drop interaction rather than a
  component — likely implemented as a JUCE `DragAndDropContainer`/`DragAndDropTarget` pair added
  to the modulator card and to whichever parameter-control components (sliders, draggable labels)
  need to become drop targets — an *addition to existing* components' behavior, not new components
  themselves.
- **Horizontal scroll container** — **[VISION §6.5]** Panel scrolls horizontally when full.
  **[INFERRED]** Reuses `ViewportHorizontalComponent`, which already remaps vertical scroll to
  horizontal — a strong existing-component fit, not a new one.
- **Overflow floating window** — **[VISION §6.5]** Clicking a full card when its full parameter
  set is needed opens a secondary floating window. **[INFERRED]** Depends on the planned
  `PanelComponent` floating/detach behavior (`TODO.txt`, `docs/plugin-vision.md` §16 priority 5) —
  not a new component, but a consumer of the `floating`/`resizes` groundwork already threaded
  through every config today.

### 1.8 Modulation display on parameter controls
- **Modulation arc overlay** — **[VISION §6.6]** Every parameter control shows one modulation arc
  (from the currently globally-focused modulator). **[INFERRED]** Not a standalone component —
  most likely a rendering addition to existing controls (`BoxSliderVerticalComponent`,
  `BoxSliderHorizontalComponent`, `TextLabelDraggableComponent`) via a shared piece of paint logic
  or a small mixin/helper, since the arc must be drawn identically across otherwise-unrelated
  control types.
- **Modulation-depth editing popup** — **[VISION §6.6]** Click opens a popup showing mod depth as
  %, in parameter-native units, start point, end point. **[INFERRED]** A new small floating
  `Units/` composite (numeric fields + a mini range visualization), analogous in spirit to
  `TuningComponent`'s cluster of `TextLabelDraggableComponent`s.

### 1.9 Built-in keyboard strip
**[VISION §6.7, explicitly marked OPEN — "full research pass... before finalising"]**
- **On-screen keyboard** — mouse-Y-driven velocity, hold+drag aftertouch, scale-highlight dimming
  of out-of-scale keys. **[INFERRED]** A wholly new `Components/` (or `Units/`) family — no
  existing widget models a piano-key strip; likely its own `KeyboardStripComponent` with a config
  carrying colors for natural/sharp/highlighted/dimmed key states (a natural `StateColorType`
  consumer).
- **Pitch/mod wheels** — vertical draggable strips, MIDI-assignable and automatable.
  **[INFERRED]** Could extend `BoxSliderVerticalComponent` (it's already a vertical 0..1 slider)
  with wheel-specific behavior (spring-return-to-center for pitch bend), or warrant a dedicated
  `WheelComponent` if the spring-return physics don't fit the box-slider drag model cleanly.
- **Glide/portamento/mono/voice-count controls** — **[INFERRED]** Likely composed from existing
  primitives (`BoxSliderHorizontalComponent`, `TextLabelDraggableComponent`, a toggle button)
  rather than needing new component types.

### 1.10 Configurable-constants editor
**[VISION §16 priority 4 lists this as a system; TODO.txt describes the UI angle]** — an in-plugin
menu/editor to adjust values currently hardcoded in `Constants.h` at runtime, then export a
`.json` for release. **[INFERRED]** Likely a `Units/` composite listing name/value pairs (reusing
`TextLabelDraggableComponent` or a new plain numeric-entry field) inside a `PanelComponent`,
possibly hosted inside the logging/command window (§1.2) rather than as its own tab, since
`plugin-vision.md` §10's command syntax (`config.get`, `config.Xxx = value`) already provides a
text-command path to the same data — the editor UI may be a convenience layer over that command
system rather than a separate mechanism. **[INFERRED — not stated whether both will coexist.]**

---

## 2. Potential future systems needed outside the interface

Only two non-UI systems exist in `src/Core/` and `src/Generators/` today: `ColorManager`,
`FontManager`, `GraphicsImporter`, `ParameterRegistry`/`ParameterConfigs`, `Constants.h`,
`Cordic`, and `OvertoneEngine`. Everything below is implied future work.

- **Oscillator engines (Wavetable, Basic)** — **[VISION §3]** Two more oscillator DSP engines
  alongside the existing `OvertoneEngine`. Wavetable needs curated-wavecycle playback plus later
  multi-frame morphing; Basic needs classic analog waveform generation + noise + a character
  filter + waveshaper. **[INFERRED]** Each would live in its own `src/Generators/<Name>Generator/`
  folder mirroring `OvertoneGenerator/`, each exposing an `Engine` (DSP) + `Component` (UI) pair
  per the existing structural convention.
- **Mixer Matrix engine** — **[VISION §2, §4.2]** The audio-rate routing/modulation core: sums
  oscillator outputs per FM/AM/RM/pass-through mode into mixer inputs, then into output buses.
  **[INFERRED]** Sits directly between the oscillator lanes and the Output Mixer in the signal
  chain (§2's diagram) — likely a new `Core/` or `Generators/`-sibling system, e.g.
  `src/Core/Mixer/MixerMatrixEngine`, since it isn't itself an "oscillator type."
- **Output Mixer engine** — **[VISION §2, §6.2]** Per-bus volume/pan/solo/mute processing,
  positioned after the Mixer Matrix and before the Effects Patcher.
- **Effects Patcher engine** — **[VISION §2, §6.3]** Free-routing DSP graph executor for the
  seven v1 effects (reverb, delay, chorus/flanger, distortion/saturation, EQ, compression,
  filter) plus a much larger long-term library. **[INFERRED]** Needs a generic "audio node with N
  in/out ports, arbitrary connection graph, topologically sorted per-block processing" engine —
  a nontrivial new system, separate from and downstream of the Mixer Matrix engine, and the DSP
  counterpart to the UI patcher in §1.5.
- **Modulation Panel engine (control-rate)** — **[VISION §4.1]** AHDSR, LFO, step sequencer, and
  the Arpeggillator (§4.1.1) as modulation *sources*; each source is either per-voice or shared
  depending on a per-source toggle. **[INFERRED]** A distinct system from the Mixer Matrix's
  audio-rate modulation (§4.2) — the vision doc is explicit these are "two distinct systems."
  Likely lives under a new `src/Core/Modulation/` with one engine class per source type
  (`AhdsrEngine`, `LfoEngine`, `StepSequencerEngine`, `ArpeggillatorEngine`) plus a
  `ModulationRouter`/matrix that owns assignments (which source feeds which destination parameter,
  at what depth) and evaluates per audio block or per control-rate tick.
- **Arpeggillator sub-engine** — **[VISION §4.1.1]** Explicitly its own conceptual unit: triggered
  by MIDI/free-run/DAW-sync, outputs three simultaneous signals (gate, pitch-offset, modulation),
  each independently assignable, plus a quick-action pre-wiring shortcut to master amp/pitch.
  **[INFERRED]** A specialization of the general modulation-source engine above, but complex
  enough (three parallel outputs) that it's likely its own class rather than fitting the same
  shape as a plain LFO.
- **Voice/polyphony manager** — **[VISION §5]** Dynamic 1–32 voice polyphony; per-modulation-source
  per-voice-vs-shared toggle; MPE as a later layer. **[INFERRED]** A voice-allocation system that
  every oscillator engine and every per-voice modulation source must consult — sits "above" the
  oscillator lanes in the signal chain, deciding how many independent copies of per-voice state
  exist at any moment.
- **Parameter Registry scaling / pre-allocation** — **[VISION §12, explicitly OPEN]** The existing
  `ParameterRegistry` needs to scale to a pre-allocated maximum (8 osc slots × all params, 32
  modulator slots × all params, 64 effect slots × all params), with a frozen per-slot naming
  convention (e.g. `OSC1_Overtone_Harmonic3_Volume`) and verified DAW parameter-count tolerance
  before being built out. **[INFERRED]** This is an *extension* of the existing system
  (`src/Core/Parameters/ParameterRegistry`, `ParameterConfigs.h`), not a new one — but the vision
  doc flags it as needing a dedicated research pass, so its final shape is unresolved.
- **Preset serialization component** — **[VISION §7, §8, §16 priority 2]** One dedicated component
  owning the JSON (dev) / possibly-binary (release) format, so format choice is encapsulated and
  invisible to consumers. Two scopes: global preset (entire plugin state — lanes, routing, patch,
  mod assignments) and component presets (scoped strictly to what one component's own UI/audio
  code owns, portable across lanes). **[INFERRED]** Likely a new `src/Core/Serialization/` (or
  `Core/Presets/`) system, consumed by both the audio engine (to restore DSP state) and the
  Config-driven UI (to restore control values) — see §3 below for the interaction detail.
- **Skin / config validator** — **[VISION §9]** A shared validator (modeled on a Python validation
  project from the developer's workplace) applied to both skin-file loading and command parsing,
  catching malformed values (negative sizes, missing required keys). **[INFERRED]** Extends
  `GraphicsImporter` (which currently just parses skin JSON into `ColorManager`) into a full
  config-surface importer/exporter, since §9 states skins must expose the *entire* config surface
  (sizes, padding, fonts, layout flags, icon sets), not just colors — a substantial widening of
  today's `GraphicsImporter` scope.
- **IconManager** — **[DEV IDEA, captured 2026-07-04 during Graphics human-documentation grilling —
  not in plugin-vision.md]** `ButtonIconComponent` currently takes its icon as a raw `juce::String`
  glyph literal (a Phosphor-font private-use-area codepoint, e.g.
  `juce::String::charToString((juce::juce_wchar) 0xE138)`) hardcoded at each construction site —
  the same "scattered raw values" shape that `ColorManager`/`FontManager`/`ConfigFactory` were each
  built to collapse for colors, fonts, and configs respectively. **[CONFIRMED 2026-07-04]** This
  is now a named, general convention (`docs/conventions.md` → "Single owning collection per object
  type (the Manager/Factory pattern)"), not just an observed analogy — `IconManager` would be a
  third-plus instance of a deliberate, ongoing design strategy, not a one-off idea modeled loosely
  on existing managers. Proposed: a `Core/Managers/`
  singleton (matching the existing `getInstance()` pattern) that resolves icons by a named key
  instead, internally fetching the actual glyph/codepoint from `FontManager`'s icon typeface — a
  single interface for every icon fetch in the codebase, rather than hundreds of individual
  codepoint literals scattered across construction sites. Explicitly designed so it *could* later
  wire into the Config system (an icon key living on a config, resolved the same way a
  `StateColorType` key is today) if that turns out to be needed, without that being required from
  day one. **Status: an idea the developer likes for the general pattern it represents (many
  scattered individual assets → one manager + reference key), not yet studied as a concrete
  redesign** — no decision yet on exact key type, where the key enum would live, or migration order
  for existing `ButtonIconComponent` call sites.
- **Command system / parser** — **[VISION §10]** Parses the dot-path command syntax
  (`config.HeaderConfig.backgroundColor = #1A1A2E`, `skin.load "dark.json"`,
  `test.play "..."`, `repaint`) typed into the logging window. **[VISION §10, explicit
  implementation note]** Requires adding a string→config-name registry to `ConfigFactory`, since
  it currently vends configs by enum key only, not by string name.
- **Logging system** — **[VISION §16 priority 1 — top of the dev priority stack; TODO.txt]** Tracks
  plugin activity/errors for in-DAW debugging; feeds the Terminal text display UI (§1.2) and
  doubles as the transport for the command system above.
- **Null testing system** — **[VISION §11, §16 priority 3]** A separate binary, batch-runs JSON
  test cases (`{preset, tests: [{note, duration, baseline}]}`) against baselines, no manual
  intervention. **[VISION §11]** Explicitly reuses the preset serialization format as the test
  input format — no separate test-file format. **[INFERRED]** Depends on both the preset
  serialization component and a working audio-rendering entry point into whichever oscillator/
  mixer/effects engines exist at the time.
- **Configurable-constants system** — **[VISION §16 priority 4; TODO.txt]** Promotes today's
  hardcoded `Constants.h` values to runtime-editable + exportable-to-`.json`. **[INFERRED]**
  Likely layers on top of the command system (§10) and/or a small dedicated `Core/Constants`
  loader that can override the compiled-in defaults from a loaded JSON file at startup.
- **`resizes` / `floating` / `detach` panel behavior system** — **[VISION §16 priority 5; TODO.txt]**
  Not itself DSP, but a cross-cutting UI-infrastructure system: makes the already-threaded
  `resizable` config flag actually drive `resized()` logic, adds `floating`/drag-anywhere and a
  **`minimizeDirection`** concept to `PanelComponent`, and a possible "detach into own OS window"
  feature if JUCE supports it cleanly. **[VISION §16]** explicitly slotted to happen "while
  component count is still low" — i.e. deliberately sequenced early relative to the UI buildout in
  §1. **[CONFIRMED 2026-07-04, during Graphics human-documentation grilling]** This is no longer
  speculative: `PanelComponent::minimize()` today always anchors to the header and shrinks height,
  which is visibly wrong for `ModulationPanel` — it minimizes with its header in place, leaving
  empty space below rather than collapsing and snapping to the bottom of its assigned space. A
  `minimizeDirection` (or equivalent per-panel setting) is a concrete, identified requirement, not
  just an inferred extension of the `resizes`/`floating` priority-5 item. **[CONFIRMED 2026-07-04,
  same grilling session]** A second, related gap in the same area: `PanelComponent::minimize()` and
  `resized()` currently assume a header always exists, but are meant to tolerate headerless panels
  too — this isn't leftover dead logic, it's driven by a decision that panel state fields
  (`floating`, `minimized`) may end up being driven from outside the panel itself (not only from the
  header's own close/minimize buttons), so a headerless panel still needs to support being minimized
  programmatically. The code doesn't fully handle that case yet (see the in-code "Needs attention"
  comment on `minimize()`, and `docs/human documentation/src/Graphics/Components/PanelComponent.md`).
  Both this and `minimizeDirection` belong to the same future implementation pass on this system.
- **Oversampling per element** — **[VISION §13]** Each aliasing-prone oscillator type (Basic,
  Wavetable) and aliasing-prone effect type (distortion, saturation, waveshaper) gets its own
  user-selectable oversampling factor (1–16×); Overtone is exempt (additive synthesis, no
  aliasing). **[INFERRED]** A shared oversampling utility/wrapper consumed by multiple engines
  rather than a single system with one owner — conceptually closer to a DSP utility library
  function than a standalone engine.
- **MIDI learn** — **[VISION §15]** Planned, explicitly deferred until the parameter registry is
  stable; DAW automation is sufficient for v1.
- **Accessibility / screen-reader wiring** — **[VISION §14]** Uses JUCE's built-in accessibility
  API directly; high-contrast is just a hardcoded skin loaded via the normal `skin.load` path (not
  a separate system) — notable because it means §1's components don't need bespoke a11y code
  beyond correct JUCE accessibility handler wiring, and high-contrast needs no new system beyond
  the skin/config validator above.

---

## 3. How these systems interact with each other

**[INFERRED throughout this section]** — `plugin-vision.md` describes each system individually;
the cross-system wiring below is this document's synthesis from the signal-chain diagram (§2), the
config architecture (`conventions.md`), and the preset scope rule (§7).

**Signal-chain data flow (audio-rate):**
`Oscillator engines → Mixer Matrix engine → Output Mixer engine → Effects Patcher engine → DAW output`
This is stated directly in `plugin-vision.md` §2. Each stage's engine is a pure audio-processing
unit; the corresponding tab UI (§1.3–§1.5) is a view onto that stage's parameters, not onto the
next stage's — e.g. the OSC tab's routing strip visualizes (and can edit) *where* an oscillator
feeds into the Mixer Matrix, but the routing decision itself is Mixer Matrix engine state, not OSC
engine state.

**Modulation, two parallel systems feeding the same destinations:**
- The **Modulation Panel engine** (AHDSR/LFO/step-seq/Arpeggillator, control-rate) and the **Mixer
  Matrix's audio-rate modulation** are separate per §4, but both ultimately write "this parameter's
  effective value is base value + modulation" into whatever the audio engine reads each block.
- The **Modulator card** UI (§1.7) is the front end for creating/configuring Modulation Panel
  sources; **drag-and-drop onto a parameter control** is the UI action that creates an assignment
  the Modulation Panel engine then evaluates every block/tick.
- The **modulation arc overlay + depth-editing popup** (§1.8) reads the *current* assignment/depth
  for whichever modulator has "global focus" and writes back depth/range edits — i.e. it's a
  read/write view onto the same assignment data the Mod Matrix tab (§1.6) also edits. The Mod
  Matrix tab and the on-control arc are two different UIs over one shared modulation-assignment
  data structure, not two independent stores — implied by both needing to display the "current"
  assignment consistently.
- The **Arpeggillator's** three outputs (gate, pitch-offset, modulation) are each independently
  assignable exactly like a normal LFO's single output, so the modulation-assignment engine has to
  treat "modulation source" as potentially multi-output, not always single-output.

**Preset system spans engine and UI, split by the scope rule:**
- **[VISION §7]** A component preset saves exactly what its own UI + audio code owns; nothing that
  crosses a boundary. So an oscillator-lane preset (Overtone/Wavetable/Basic) is written and read
  by that oscillator's own engine + component pair, and is portable across lanes because it never
  references mixer routing or modulation assignments.
  - **[INFERRED]** The header-hosted per-component `PresetBrowserComponent` (§1.1) triggers the
    Preset Serialization component's save/load for that owner's scope only; it must ask the owning
    engine (e.g. `OvertoneEngine`) and the owning UI component (e.g. `OvertoneComponent`/its
    `HarmonicEditor`) each for their own serializable state — the preset system doesn't reach into
    the engine's internals directly, it goes through whatever save/load interface each engine and
    component expose.
- **Global preset** (§7) is the union of all lane presets, all mixer routing, the effects patch,
  and all modulation assignments — i.e. the Preset Serialization component's "global" mode has to
  walk oscillator lanes, the Mixer Matrix engine, the Effects Patcher engine, and the Modulation
  Panel engine, collecting each one's state, rather than owning that state itself.
- **Null testing** (§11) consumes the *same* preset format as its test-case input, so it depends on
  the Preset Serialization component existing and stable before it can be built — this ordering is
  explicit in `plugin-vision.md` §16's priority stack (serialization is priority 2, null testing is
  priority 3).

**Config/skin system and the command window are two authoring surfaces over one config store:**
- **[VISION §9]** Skin files and the command system (§10) expose the *same* config surface — a
  skin file is data, `config.Xxx.field = value` commands mutate the same data live. Both funnel
  through the shared validator (§9) before being applied.
- The **command window's Terminal/TypableTextField UI** (§1.2) is the interactive front end for
  the command parser (§10 system), which is the interactive front end for `ConfigFactory` (today's
  singleton, already the single owner of every config instance) — so building the command system
  is mostly about adding a string-keyed lookup path into `ConfigFactory` alongside its existing
  enum-keyed one **[VISION §10, explicit implementation note]**, not about building a new config
  store.
- The **configurable-constants editor** (§1.10) is plausibly a thin UI layer that also talks
  through the command system rather than a third independent path to the same underlying values —
  this is this document's own inference, not stated as decided in the source docs.
- **Logging system → Terminal text display**: the logging system is the data source, the Terminal
  text display component (§1.2) is purely a renderer of whatever the logging system appends —
  a one-directional feed, separate from the command parser's own (bidirectional) channel that
  happens to share the same window.

**Effects Patcher UI and engine share one graph model:**
- The canvas-with-cables UI (§1.5) is a direct visual editor for the Effects Patcher engine's
  connection graph (§2 above) — every cable drawn/deleted in the UI is a connection add/remove in
  the engine's graph, and the "Audio In/Out" anchor nodes in the UI correspond to the patcher
  engine's fixed entry/exit points from the Output Mixer and to the DAW.
- The "standard panel format" for effect nodes (header + preset browser + key params + analyzer,
  §6.3) means each patcher node is likely still a `PanelComponent`-based composite reading its
  effect's live parameter values — i.e. the patcher's *nodes* reuse the same
  Config/Component/ParameterRegistry wiring as every other panel in the plugin; only the *canvas*
  (freeform position + cables) is genuinely new UI infrastructure.

**Voice/polyphony manager sits underneath, not beside, the signal chain:**
- **[INFERRED]** Because per-voice vs. shared is a per-modulation-source toggle (§5), the voice
  manager has to be consulted by both the oscillator engines (how many independent oscillator
  instances exist) and the Modulation Panel engine (whether a given source's state is duplicated
  per voice or shared across all voices) — it's a shared substrate both systems query, not a stage
  in the top-to-bottom signal-chain diagram.

**Parameter Registry is the shared spine DAW automation, presets, and modulation all touch:**
- **[INFERRED]** Every user-adjustable value that needs DAW automation (§15) must exist as a
  pre-allocated `ParameterRegistry` slot (§12); the Preset Serialization component's global preset
  save/load and the Modulation Panel engine's "which destination does this assignment target" both
  need to resolve to the *same* stable per-slot parameter identity (§12's frozen naming
  convention, still OPEN) — meaning the naming-convention research item blocks clean handoff
  between presets, modulation assignment, and DAW automation simultaneously, not just one of them.

---

## 4. A potential final folder structure for the whole project

Annotated ASCII tree extending the real current structure (`docs/structure.md`, verified against
the actual `src/` tree on 2026-07-04). Every line is tagged:

- `[EXISTS]` — real today, unchanged from `docs/structure.md`.
- `[PROPOSED]` — this document's inference of where a not-yet-built system/component would
  plausibly live, following the project's own conventions (config mirrors component, `Configs/`
  subfolders mirror `Components/`/`Units/` subfolders, `ConfigFactory`/`ConfigKeys` stay
  centralized, `Core/` holds non-graphical engine code, `Generators/<Name>Generator/` holds one
  oscillator type's engine+UI pair).

```
Addictive/
├── CLAUDE.md, CMakeLists.txt, .clang-tidy, .editorconfig, .gitmodules, ...   [EXISTS]
│
├── docs/                                                                     [EXISTS]
│   └── structure.md, lessons.md, plugin-vision.md, conventions.md,
│       glossary.md, plans/, overviews/, "clang tidy check/",
│       "human documentation/"
│
├── docs_old/                                                                 [EXISTS]
│
├── lib/JUCE/                                                                 [EXISTS]
│
├── res/                                                                      [EXISTS — Fonts/, Skins/]
│   └── (future skin files exercising the full config surface per Vision §9  [PROPOSED — no new folder,
│        would just be more .json under Skins/)                               just more files]
│
├── scripts/                                                                  [EXISTS]
│   └── (a future null-testing batch-runner script or binary entry point,     [PROPOSED — Vision §11 says
│        language TBD per Vision §11 — may not even be Python/live here)      "C++ or Python, whichever is
│                                                                               faster"; location unresolved]
│
└── src/
    ├── PluginProcessor.h/.cpp, PluginEditor.h/.cpp                           [EXISTS]
    │
    ├── Core/                                                                 [EXISTS]
    │   ├── Importers/
    │   │   └── GraphicsImporter                                              [EXISTS — scope likely widens
    │   │                                                                       to full config surface, Vision §9]
    │   ├── Managers/
    │   │   ├── ColorManager, FontManager                                     [EXISTS]
    │   │   ├── LogManager                                                    [PROPOSED — logging system,
    │   │   │                                                                   Vision §16 priority 1 /
    │   │   │                                                                   TODO.txt; singleton, matches
    │   │   │                                                                   ColorManager/FontManager pattern]
    │   │   └── IconManager                                                   [PROPOSED — dev idea, not in
    │   │                                                                       Vision; collapses hardcoded
    │   │                                                                       per-site icon glyph literals
    │   │                                                                       into one keyed manager over
    │   │                                                                       FontManager, same pattern as
    │   │                                                                       ColorManager/FontManager]
    │   ├── Parameters/
    │   │   ├── ParameterConfigs.h, ParameterRegistry                         [EXISTS — extended to the
    │   │   │                                                                   pre-allocated 8/32/64-slot
    │   │   │                                                                   model, Vision §12]
    │   │   └── ParameterNaming.h                                             [PROPOSED — frozen per-slot
    │   │                                                                       naming convention once
    │   │                                                                       Vision §12's OPEN item
    │   │                                                                       is resolved]
    │   ├── Util/
    │   │   ├── Constants.h, Cordic                                           [EXISTS]
    │   │   └── ConstantsLoader                                               [PROPOSED — configurable-
    │   │                                                                       constants system, Vision
    │   │                                                                       §16 priority 4 / TODO.txt]
    │   ├── Voices/
    │   │   └── VoiceManager                                                  [PROPOSED — polyphony /
    │   │                                                                       per-voice-vs-shared
    │   │                                                                       substrate, Vision §5]
    │   ├── Mixer/
    │   │   ├── MixerMatrixEngine                                             [PROPOSED — Vision §2, §4.2]
    │   │   └── OutputMixerEngine                                             [PROPOSED — Vision §2, §6.2]
    │   ├── Effects/
    │   │   ├── EffectsPatcherEngine                                          [PROPOSED — Vision §2, §6.3;
    │   │   │                                                                   graph executor]
    │   │   └── Effects/ (Reverb, Delay, ChorusFlanger, DistortionSaturation, [PROPOSED — the seven v1
    │   │       Eq, Compression, Filter — one DSP class per v1 effect)          effect DSP units, Vision §2]
    │   ├── Modulation/
    │   │   ├── ModulationRouter                                              [PROPOSED — shared assignment
    │   │   │                                                                   data structure + evaluator,
    │   │   │                                                                   Vision §4.1, §6.5, §6.6]
    │   │   ├── AhdsrEngine, LfoEngine, StepSequencerEngine                   [PROPOSED — Vision §4.1]
    │   │   └── ArpeggillatorEngine                                           [PROPOSED — Vision §4.1.1;
    │   │                                                                       3-output source]
    │   ├── Serialization/
    │   │   └── PresetSerializer                                              [PROPOSED — Vision §7, §8,
    │   │                                                                       §16 priority 2; single
    │   │                                                                       component encapsulating
    │   │                                                                       JSON-vs-binary format choice]
    │   ├── Commands/
    │   │   └── CommandParser                                                 [PROPOSED — Vision §10; needs
    │   │                                                                       ConfigFactory string→name
    │   │                                                                       registry addition]
    │   └── Oversampling/
    │       └── OversamplingWrapper                                          [PROPOSED — Vision §13; shared
    │                                                                          utility, not per-engine copy]
    │
    ├── Generators/                                                          [EXISTS — OvertoneGenerator/]
    │   ├── OvertoneGenerator/                                               [EXISTS — OvertoneEngine,
    │   │   └── ...                                                            OvertoneComponent, Units/
    │   │                                                                       HarmonicEditor]
    │   ├── WavetableGenerator/                                              [PROPOSED — Vision §3]
    │   │   ├── WavetableEngine
    │   │   ├── WavetableComponent
    │   │   └── Units/
    │   │       └── WavetableFrameScrubberComponent (or similar)
    │   └── BasicGenerator/                                                  [PROPOSED — Vision §3]
    │       ├── BasicEngine
    │       ├── BasicComponent
    │       └── Units/
    │           └── WaveformSelectorComponent (or similar)
    │
    ├── Null Testing binary/                                                 [PROPOSED — Vision §11; may be
    │   (or a separate top-level target outside src/ entirely — location       a wholly separate CMake target,
    │    genuinely undecided per the vision doc's own C++-or-Python hedge)      not necessarily under src/]
    │
    └── Graphics/
        ├── Components/                                                      [EXISTS — 11 components today]
        │   ├── (existing 11: BoxSliderHorizontal/Vertical, ButtonIcon/Text, [EXISTS]
        │   │    Header, MenuDropdown/Item, Panel, TextLabelDraggable/Static,
        │   │    ViewportHorizontal)
        │   ├── LabelButtonComponent                                         [PROPOSED — TODO.txt rename
        │   │                                                                   of a legacy ButtonComponent]
        │   ├── TerminalTextDisplayComponent                                 [PROPOSED — TODO.txt, §1.2]
        │   ├── TypableTextFieldComponent                                    [PROPOSED — TODO.txt, §1.2]
        │   ├── MenuFolderComponent                                          [PROPOSED — TODO.txt, §1.2]
        │   ├── WaveformSelectorComponent                                    [PROPOSED — §1.3, Basic osc]
        │   ├── PanControlComponent                                          [PROPOSED — §1.4, output mixer]
        │   ├── CablePortComponent                                           [PROPOSED — §1.3 routing strip
        │   │                                                                   / §1.5 patcher, shared primitive]
        │   ├── AnalyzerDisplayComponent                                     [PROPOSED — §1.5, §1.6 metering]
        │   ├── KeyboardStripComponent                                       [PROPOSED — §1.9]
        │   └── WheelComponent                                               [PROPOSED — §1.9, pitch/mod wheel]
        │
        ├── Configs/                                                        [EXISTS]
        │   ├── ConfigKeys, ConfigFactory                                    [EXISTS — ConfigFactory gains
        │   │                                                                   a string→name registry,
        │   │                                                                   Vision §10]
        │   ├── Components/                                                  [EXISTS — mirrors Components/;
        │   │   └── (one <Name>Config.h per new component above)                gains one file per proposed
        │   │                                                                   component listed above]
        │   ├── Units/                                                       [EXISTS — mirrors Units/;
        │   │   └── (one config per new Unit below)                            gains one per proposed unit]
        │   └── Shared/                                                      [EXISTS — StateColorConfig]
        │
        ├── Units/                                                          [EXISTS — PresetBrowser,
        │   │                                                                  Tuning]
        │   ├── LogWindowComponent (or CommandWindowComponent)                [PROPOSED — §1.2]
        │   ├── OutputMixerStripComponent                                    [PROPOSED — §1.4]
        │   ├── MixerMatrixComponent                                         [PROPOSED — §1.4]
        │   ├── RoutingStripComponent                                        [PROPOSED — §1.3]
        │   ├── ModMatrixComponent                                           [PROPOSED — §1.6]
        │   ├── ModulatorCardComponent                                       [PROPOSED — §1.7]
        │   ├── ModulationDepthPopupComponent                                [PROPOSED — §1.8]
        │   └── ConstantsEditorComponent                                     [PROPOSED — §1.10]
        │
        └── Patcher/                                                        [PROPOSED — new top-level
            ├── PatcherCanvasComponent                                        grouping alongside Components/
            ├── PatcherNodeComponent                                          and Units/, since the canvas
            └── PatcherCableComponent                                         + cable model doesn't fit
                                                                                either existing family cleanly
                                                                                per §1.5's analysis; naming/
                                                                                placement is this document's
                                                                                own guess, not vision-doc text
```

**Notes on the tree above:**
- Folder names under `[PROPOSED]` (`Mixer/`, `Effects/`, `Modulation/`, `Serialization/`,
  `Commands/`, `Oversampling/`, `Voices/`, `Patcher/`) are this document's own invention for
  grouping — `plugin-vision.md` never names folders, only systems. They follow the existing
  `Core/<Category>/<System>` and `Graphics/<Family>/<Component>` shapes already used by
  `Core/Managers/`, `Core/Parameters/`, `Core/Importers/`, and `Graphics/Components/` /
  `Graphics/Units/`, but should be treated as a starting suggestion, not a naming decision.
- Per `docs/conventions.md`, every `[PROPOSED]` component/unit above would need a matching
  `<Name>Config.h` under the mirrored `Configs/Components/` or `Configs/Units/` path, plus a
  `ConfigKeys.h` enum entry and a `ConfigFactory` map + getter — omitted from the tree above for
  brevity but implied by the existing 1-to-1 coverage rule.
- The **Effects Patcher** and **Mixer Matrix** UI vs. engine split (`Graphics/Patcher/` and
  `Graphics/Units/MixerMatrixComponent` vs. `Core/Effects/EffectsPatcherEngine` and
  `Core/Mixer/MixerMatrixEngine`) follows the existing pattern already established by
  `OvertoneGenerator/` (engine + component side by side) — scaled up to systems too large to fit
  in one generator-style folder.

---

## 5. Open design questions surfaced during the Graphics human-documentation grilling (2026-07-04)

Everything below was flagged in a per-file "Open questions / friction with Plugin-vision" section
while writing `docs/human documentation/src/Graphics/`. Unlike §§1–4 above (forward synthesis from
`plugin-vision.md`), these are gaps or undecided patterns in *existing* code, surfaced by writing
its design-reasoning docs. Each needs a decision, a prototype, or research before it's plan-ready —
the two items from that same session that already had a decision made are implemented as Phase 3 of
`docs/plans/2026-07-04_state-color-config-refactor.md` instead of listed here.

- **Accumulated input/behavior hardcodes — deliberately deferred, not forgotten.** Several small
  gaps are individually tolerable today and are being left to accumulate on purpose, per a decision
  confirmed during this documentation session: once enough is known about the project's
  accessibility and input-device support needs (Vision §14), design one consistent set of
  behavioral rules and apply it across every affected element in a single pass, rather than patching
  each hardcoded value ad hoc as it's noticed. The accumulated list so far:
  - Label/icon font size hardcoded via `.withHeight(14.0f)` (or `18.0f`) instead of a config field,
    in `ButtonTextComponent`, `ButtonIconComponent`, `TextLabelDraggableComponent`, and
    `MenuDropdownComponent`'s `paint()` — plus the inverse gap on `HeaderComponent`, whose
    `HeaderConfig` *does* have a `textHeight` field but `paint()` doesn't use it to size the title
    font (only for the `drawText()` bounding box). This is the concrete motivating case for
    `docs/conventions.md`'s "Standardized behavioral config fields" convention — a `textHeight`-style
    field should drive actual rendered font size consistently, the way `resizable` already is.
  - `TextLabelDraggableComponent`'s missing Ctrl-for-finer-control support — `conventions.md`'s
    modifier-key convention says Ctrl should give finer/higher-resolution dragging (and bypass value
    snapping) "where a control can sensibly support it," and this component's drag gesture doesn't
    read `ModifierKeys::getCurrentModifiersRealtime()` at all. Confirmed as an unimplemented gap, not
    a deliberate exception for this component.
  - `TextLabelDraggableComponent`'s missing hover feedback — unlike buttons/menu items, there's no
    visual change on mouse-enter signaling the field is draggable. Confirmed as a planned addition,
    not a deliberate omission.
  - `ViewportHorizontalComponent`'s hardcoded scroll amount and its mouse-wheel-to-horizontal remap
    (see its own doc for detail) — same "individually tolerable, batch later" treatment.
- **No settled pattern for "drag to change a value" widgets.** `BoxSliderHorizontalComponent`
  subclasses `juce::Slider` and reuses its drag machinery; `TextLabelDraggableComponent` subclasses
  plain `juce::Component` and reimplements the entire drag gesture from scratch. Confirmed
  unintentional — the two were written at different phases with no shared pattern ever established
  for this widget category. Worth deciding on one approach (or documenting when each applies) the
  next time a new drag-to-edit widget is added.
- **`PanelComponent` uses inheritance; `Units/` achieves reuse through composition, and this split
  was never deliberately decided.** `PanelComponent` is built to be subclassed
  (`OvertoneComponent : public PanelComponent`), a fundamentally different extension mechanism from
  how `Units/` reuses Components — by composing them as members. This mismatch surfaced during this
  documentation session and had gone unnoticed before it; no settled reasoning exists for why
  `Panel` gets inheritance while everything else gets composition. Needs one deliberate pattern
  decided ("how does a Component get extended with more specific behavior"), then `PanelComponent`
  and its subclasses refactored to match — a design decision before it's plan-ready, not a
  mechanical fix.
- **`PanelComponent::close()`'s "avoid the host's window chrome" branch may be obsolete.** Needs
  revisiting once it's confirmed which hosts actually require a native host window around the
  plugin editor — if none do, the `DocumentWindow`/standalone-quit special-casing in `close()` may
  simplify to a plain `removeChildComponent` + delete path. Blocked on host research, not a design
  decision.
- **`MenuDropdownComponent`'s outside-click detection: global listener vs. a backdrop component.**
  Today it uses `Desktop::addGlobalMouseListener` (`OutsideClickWatcher`, a private nested
  `MouseListener`); worth prototyping the alternative (a full-screen invisible backdrop component
  behind the open list that closes it on click) to compare before committing further widgets to
  either pattern.
- **`ConfigKeys`' strict alphabetical key ordering may not survive the future command system.**
  Typing `config.HeaderConfig...` interactively (Vision §10) might benefit from a different key
  ordering than strict alphabetical (e.g. grouped by usage frequency or subsystem). Alphabetical is
  confirmed useful today for lookup speed and cross-file sync, but isn't guaranteed to be the final
  answer once the command system exists — revisit once that system is actually being built.
- **No decided mechanism for turning a single-field command edit into a whole-config-replacing
  setter call.** Every `ConfigFactory::setXxxConfig(key, const XxxConfig&)` replaces the *entire*
  stored config for that key — there's no per-field setter. Vision §10's command syntax edits one
  field at a time (`config.HeaderConfig.backgroundColor = ...`). How a parsed single-field edit
  becomes a call to a whole-object setter (read current config, copy-construct a new one with one
  field changed, call the setter?) is unresolved — genuinely open, not a settled plan, as of this
  documentation session. (Related, already an explicit Vision §10 implementation note: `ConfigFactory`
  currently vends configs by enum key only, not by string name — see the Command system entry in §2
  above.)
- **Effects Patcher (node/cable graph canvas) doesn't obviously fit the current
  Components/Configs/Units three-way split.** Vision describes a future patcher UI built from
  freeform, draggable nodes connected by cables — a different interaction paradigm from today's
  discrete widgets and their compositions. Not decided whether patcher nodes/cables can be modeled
  as ordinary new Components + Units within the existing split, or whether that graph-canvas
  paradigm eventually needs a fourth top-level category (see the tentative `Graphics/Patcher/` in
  §4's tree, itself just a guess). Left open rather than answered: the patcher sits far down the dev
  priority stack and no design work has happened on it yet.
