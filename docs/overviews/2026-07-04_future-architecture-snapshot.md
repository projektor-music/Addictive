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

## ⚠ Reconciliation (2026-07-22) — read before trusting any naming/structural detail below

Since this 2026-07-04 snapshot, dedicated grilling sessions **LOCKED** much of the vision it was inferring toward, and the vision doc was reordered. The regions below have **drifted**; the current authority is `docs/plugin-vision.md` (and `docs/glossary.md` for frozen vocabulary). The rest of the snapshot — the ~95-component inventory, per-component config-scope notes, JUCE-fit notes, cross-system interactions — remains largely accurate and is **not** retired. Corrections:

- **Patcher terminology is reversed (§1.5).** This doc uses "node" = the effect box and "port" = the attachment point (`PatcherNodeComponent`, `PatcherPortComponent`, `PatcherAnchorNodeComponent`). The frozen vocabulary is the **opposite**: **Effect** = the box, **Node** = the attachment point (vision §4.3, glossary). So the box widget is an *Effect* component, the connection-point widget a *Node* component, and the anchors are Audio In/Out *effects*.
- **The patcher is now LOCKED, not OPEN (§1.5).** (a) the v1 add-effect menu is a **flat list, no categories/search** (`PatcherNodeSearchMenuComponent`'s searchable list is post-v1); (b) there is **one Audio In effect per output bus** (bus-constant-driven) + a single stereo Audio Out, not a single anchor pair; (c) the on-face **Visualizer** (parameter-driven, no audio) is now distinct from the audio-consuming **Analyzer** *effect* — this doc's `AnalyzerDisplayComponent` conflates them (vision §4.3, glossary).
- **Randomize UI (§1.1).** Randomization folds into the **preset-browser menu button** as a "Randomization" subfolder — there is **no** standalone `RandomizeButtonComponent` / `RandomizeModeMenuComponent` (vision §11, R2). `ParameterLockButtonComponent` is only the *secondary* per-parameter override; the primary lock is **per-sub-component, owned by the parent**, an always-visible padlock (R3).
- **Mixer cell model (§1.4).** Not every cell is "mode + depth." The matrix has **two column groups**: osc→osc cells carry an FM/PM/AM/RM mode + bipolar depth; osc→bus cells carry **level only, no mode**. "Pass-through" is not a mode; **PM** is added (vision §6.2, M1/M2). Cells are compact bipolar knobs; the shape is fixed **8×16**.
- **Folder tree (§4).** The `Generators/<Name>Generator/` + `Core/Mixer|Effects|Modulation` grouping is superseded by the flat per-tab section-folder convention: `src/Generate/Overtone/`, `src/Mix/`, `src/Effects/`, `src/Modulation/` (vision §17 SEP8; cleanup plan Chapter 5.1).
- **`LabelButtonComponent` rename cancelled.** The `[PROPOSED] LabelButtonComponent` entry is a phantom — the buttons already became `ButtonTextComponent` / `ButtonIconComponent`; there is no `ButtonComponent` left to rename.

---

## 1. Potential future UI components for the interface

**Rewritten 2026-07-04, superseding the [VISION]/[INFERRED]-tagged version of this section.** The
original synthesis below (kept in `docs_old/` history via git, not duplicated here) named composite
ideas at roughly one entry per tab-section. A dedicated grilling session that same day distributed a
much more granular, ~95-entry component inventory — produced by seven parallel research passes, one
per interface area, in `docs/plans/2026-07-04_state-color-config-refactor.md`'s Fourth Research Pass
appendix — across `plugin-vision.md`, this doc, and that plan. This section is where that inventory's
per-component detail landed, replacing each subsection below in place. The old entries aren't
contradicted by the new ones, only refined to the level of an actual `Components/`/`Units/` parts
list — nothing here is a correction of the prior pass, just a deeper pass over the same ground. The
**[VISION]/[INFERRED]** tagging convention isn't carried forward into the entries below, since this
pass came from a dedicated research effort cross-referencing `plugin-vision.md`, `TODO.txt`, and this
doc's own prior version directly (each entry's Notes already say what's uncertain and why), rather
than being raw extrapolation from the vision doc alone.

Every entry follows one fixed shape: description, input method, visual feedback, config scope (the
fields the component's `XxxConfig` would carry), and notes (uncertainty, JUCE fit, or dependency on a
not-yet-built backend system — nearly every entry outside §1.1/§1.2/§1.11 depends on at least one
engine that doesn't exist yet, most commonly a future `ModulationRouter` or the Mixer Matrix/Effects
Patcher engines; this inventory is deliberately UI/config-shape-only and doesn't change that).

**Confirmed cross-cutting conventions from that grilling session** (apply across the entries below):
- **`StateColorConfig::State` is the one mechanism for any per-role state-dependent color**, not just
  momentary interaction states (hover/select) — a persistent toggle-on look, a disabled look, or any
  future per-role state need gets its own additive `State` enum value + getter, following the same
  extension mechanism Phase 1 of the `StateColorConfig` refactor already designed. This resolves every
  "how does a toggle button show its persistent on-state" question below (solo/mute, mono/portamento,
  a selected waveform/shape tile, a locked tuning/routing indicator) without a new mechanism — no
  code changes needed today, since none of these widgets exist yet; whichever future plan builds the
  first one adds the state value it needs at that point. The actual conventions.md/glossary wording
  update for this is folded into Phase 2.2 of the `StateColorConfig` plan (already scheduled to touch
  that language once Phase 1 lands), not duplicated here.
- **Shared widget shape, not independent near-duplicates** (now a named convention, see
  `docs/conventions.md` → "Component and config architecture"): three separate findings below each
  independently resolved to "one shared base widget, config-driven variants" rather than several
  near-identical ones — a shared **curve-display** primitive (§1.3/§1.5/§1.7, leaning toward existing
  but not yet decided whether `Component` or `Unit`), a shared **live-meter** primitive (§1.6/§1.7,
  confirmed as Vertical/Horizontal variants mirroring the `BoxSlider*` split), and a shared
  **bipolar-slider** primitive (§1.4/§1.6/§1.9, confirmed as one base parameterized by axis +
  spring-return). Flagged alongside this: `BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent`
  (already-built, two separate files) are themselves a candidate for consolidation into one
  `BoxSliderComponent` + an axis config field under this same newly-confirmed convention — not urgent,
  no action today, but worth deciding before more new sliders (Mixer depth, the wheel) get built
  against the current two-file split.
- **A rotary knob is an acceptable exception to the filled-box slider look**, specifically where a
  box slider's footprint doesn't fit (e.g. a dense Mixer Matrix cell) — not a commitment to knobs as
  the plugin's general visual language, which stays the filled-box style by default.
- **The recurring 2D grid/assignment widget shape** (Mixer Matrix cells, a voice-assignment grid,
  the Effects Patcher's connection view) is folded into the same future "dynamic slot collection"
  design session this doc's own §3 gap analysis and the `StateColorConfig` plan's Appendix A.2/A.7
  item 4 already scheduled — a 2D grid is "N slot collections stacked," not a separate design thread.

**Two further observations from that session, recorded for completeness rather than as decisions:**
almost every entry below outside §1.1/§1.2/§1.11 is hard-blocked on at least one not-yet-built backend
system (most commonly a future `ModulationRouter`, or the Mixer Matrix/Effects Patcher engines) — a
future implementation plan working through this inventory should expect to interleave backend engine
work with UI work per-area, not treat this as a pure UI backlog buildable end-to-end before any engine
exists. Separately, a rough census puts the total distinct **new** component/config classes proposed
across this whole section at roughly 55–60 (excluding entries that just add a config key to an
existing class) — consistent with, and landing inside, this document's own earlier §1 growth
projection (30–40 more component/unit types) once each gets its typical handful of `StateColorType`
roles.

### 1.1 Global header additions

- **Manual-mode / manual-PDF buttons** — two buttons per header: one toggles "manual mode," the
  other opens the plugin's manual. `TODO.txt`, `plugin-vision.md` §6.

#### ManualModeButtonComponent (reuses `ButtonIconComponent`)
- **Description**: Header button toggling "manual mode" for the header's owning component.
- **Input method**: Click toggle. Writes a bool `manualModeActive` — likely held on the owning
  `PanelComponent`/subclass, not the button itself, per the state-lives-on-the-parent rule.
- **Visual feedback**: Pressed/active visual state on the icon — needs the `Toggled` state described
  above, not just hover.
- **Config scope**: `backgroundKey`, `outlineKey`, `iconKey` (StateColorType, base + the new toggled
  state); `font` (FontManager::Icon); `outlineWidth`, `outlineRounding` (float); `resizes` (bool). New
  key, e.g. `HeaderManualMode`.
- **Notes**: New optional `HeaderConfig` key (`manualModeButtonKey`), same optional-key-means-"show
  it" pattern as close/minimize.

#### ManualPdfButtonComponent (reuses `ButtonIconComponent`)
- **Description**: Header button opening the plugin manual (PDF or in-plugin `.md` renderer).
- **Input method**: Click; triggers an action opening an external PDF viewer or an in-plugin window.
- **Visual feedback**: Standard hover-only icon button, no persistent state.
- **Config scope**: Same shape as any `ButtonIconConfig` key. New key, e.g. `HeaderManual`.
- **Notes**: Whether the manual is a native PDF opener or an in-plugin `.md` window is a dependency
  on a not-yet-built system, genuinely undecided.

#### ManualTooltipPopupComponent (new — `Components/` or `Units/`)
- **Description**: Floating popup shown when manual mode is active and the user clicks any child of
  the owning component; displays that child's manual entry.
- **Input method**: Not directly interactive beyond dismiss-on-click-elsewhere.
- **Visual feedback**: Appears near the clicked child, shows title + description text, disappears on
  next click/Escape.
- **Config scope**: `backgroundKey`, `outlineKey`, `titleTextKey`, `bodyTextKey` (StateColorType,
  base-only); `titleFont`, `bodyFont` (FontManager::Type); `titleTextHeight`, `bodyTextHeight`,
  `padding` (int); `maxWidth` (int); `resizes` (bool).
- **Notes**: Every manual-mode-clickable child needs *some* source of "what text to show" — implies a
  not-yet-built per-component manual-content registry, which this popup only renders. `juce::CallOutBox`/
  `juce::BubbleComponent` are strong JUCE fits for floating-near-target positioning.

#### RandomizeButtonComponent (reuses `ButtonIconComponent`)
- **Description**: Header button triggering randomization using whatever mode is currently selected
  in the randomize mode menu.
- **Input method**: Click; reads current mode selection + per-parameter locks and invokes the
  not-yet-built randomization engine for that component's scope.
- **Visual feedback**: Standard hover-only icon button.
- **Config scope**: Same shape as any `ButtonIconConfig` key. New key, e.g. `HeaderRandomize`.
- **Notes**: Depends entirely on the not-yet-designed randomization engine (`plugin-vision.md` §7,
  explicitly OPEN).

#### RandomizeModeMenuComponent (reuses `MenuDropdownComponent` + `MenuItemComponent`)
- **Description**: Persistent dropdown next to (or replacing) the randomize button, letting the user
  pick which randomization mode the randomize button will execute.
- **Input method**: Click to open, click a row to select.
- **Visual feedback**: Trigger box shows the current mode name.
- **Config scope**: New `MenuDropdownType`/`MenuItemType` key set, shared-prefix naming (e.g.
  `HeaderRandomizeMode_Background`).
- **Notes**: Mode list is genuinely component-specific per `plugin-vision.md` §7 ("richer modes" for
  a modulator header vs. an oscillator header) — needs the same per-owner-scope resolution the preset
  browser already has.

#### ParameterLockButtonComponent (new — `Components/`)
- **Description**: Small toggle affordance attached to an individual parameter control, marking it
  excluded from randomization.
- **Input method**: Click to toggle lock/unlock. Writes a bool `locked` — component-held runtime
  state, read by the randomization engine before touching that parameter.
- **Visual feedback**: Icon swaps between locked/unlocked glyph — can't just be a `ButtonIconComponent`
  instance, since that component's glyph is a fixed ctor argument, not swappable at runtime.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType, base+hover); `lockedIconKey`,
  `unlockedIconKey` (StateColorType — two distinct roles since the glyph itself changes too); `font`
  (FontManager::Icon); `outlineWidth`, `outlineRounding` (float); `resizes` (bool).
- **Notes**: A candidate first consumer of the proposed `IconManager` (§2). Placement is undecided.

#### HeaderMenuButtonComponent + HeaderActionMenuComponent (reuses `ButtonIconComponent` + `MenuDropdownComponent`/`MenuItemComponent`)
- **Description**: Generic header "..." menu button opening a dropdown of component-specific actions
  (distinct from the preset browser and the randomize-mode menu).
- **Input method**: Click icon button to open; click a row to execute that action.
- **Visual feedback**: Standard hover-only icon button + standard open/closed dropdown list.
- **Config scope**: `ButtonIconConfig` new key (`HeaderMenu`) for the button; the dropdown likely
  does **not** fit `MenuDropdownConfig` as cleanly as the mode picker, since that config's trigger box
  is built to show "current selected text" and an action menu has no persistent selection to display.
- **Notes**: Genuinely uncertain whether this reuses `MenuDropdownComponent` (trigger always shows a
  static "⋯" glyph) or needs a lighter-weight action-menu variant — affects whether `MenuFolderComponent`
  (§1.2) or this becomes the base for both this and the log window's log-level picker.

#### GlobalPresetBrowserComponent (reuses `PresetBrowserComponent`)
- **Description**: The existing `PresetBrowserComponent` reused at the global-header scope
  (whole-plugin presets) rather than per-oscillator/effect/modulator scope.
- **Input method**: Identical to today's component.
- **Visual feedback**: Same as existing component.
- **Config scope**: No new class — reuses `PresetBrowserConfig` as-is (see Phase 3.3 of the
  `StateColorConfig` plan for a small independent fix to that config's field set). New
  `ConfigKeys::PresetType` entry for the global scope (e.g. `GlobalPresetBrowser`).
- **Notes**: `PresetBrowserComponent`'s ctor already takes an optional `ParameterRegistry*` (null for
  header-hosted instances) — the global instance needs a *different* registry-scope answer than a
  per-component one, since it must reach the full plugin state. Dependency on the not-yet-built
  Preset Serialization component.

### 1.2 Logging / command window

The most concretely specified not-yet-built UI cluster in the docs (`plugin-vision.md` §10,
`TODO.txt`).

#### TerminalTextDisplayComponent (new — `Components/`)
- **Description**: Scrolling read-only log output panel — the core of the logging window.
- **Input method**: Read-only; scrolling via mouse wheel/viewport.
- **Visual feedback**: Continuously appended lines of text; single color/font per `TODO.txt`.
- **Config scope**: `backgroundKey`, `outlineKey`, `textKey` (StateColorType, base-only); `font`
  (FontManager::Type); `textHeight` (int); `lineSpacing` (int); `startAtBottom` (bool); `appendBelow`
  (bool) — the "start top/bottom" + "append below/push up" pair `TODO.txt` calls out; `maxBufferedLines`
  (int, belongs in `Constants.h` once that system exists); `resizes` (bool).
- **Notes**: Depends entirely on the not-yet-built logging system (`LogManager`) as its data source.
  `juce::ListBox` with a custom row renderer fits the "buffer of discrete lines" model slightly better
  than a read-only `juce::TextEditor`.

#### TypableTextFieldComponent (new — `Components/`)
- **Description**: Single-line text input for typing commands into the logging window; shared
  verbatim with the Effects Patcher's node-search filter field (§1.5).
- **Input method**: Keyboard text entry; Enter key submits.
- **Visual feedback**: Standard text-field focus/caret; placeholder text when empty.
- **Config scope**: `backgroundKey`, `outlineKey` (incl. a focused sub-state), `textKey`,
  `placeholderTextKey` (StateColorType); `font` (FontManager::Type); `textHeight`, `textOffset` (int);
  `outlineWidth`, `outlineRounding` (float); `resizes` (bool).
- **Notes**: `juce::TextEditor` (single-line mode) is the clear JUCE fit. Command *parsing* is a
  dependency on the not-yet-built `CommandParser`.

#### LogLevelMenuComponent (reuses `MenuDropdownComponent` + `MenuItemComponent`)
- **Description**: Dropdown for filtering/setting the log window's minimum displayed log level.
- **Input method**: Click to open, click a row to select.
- **Visual feedback**: Trigger shows current level name.
- **Config scope**: New key set (e.g. `LogLevel` dropdown + item rows).
- **Notes**: Depends on the logging system defining the actual level enum before row contents can be
  finalized.

#### MenuFolderComponent (new — `Components/`)
- **Description**: Nested/grouping variant of the menu system — a row inside a dropdown that itself
  opens a submenu. `TODO.txt` marks this "not needed yet but might as well implement."
- **Input method**: Click (or hover, TBD) opens a nested list positioned relative to the folder row.
- **Visual feedback**: A trailing chevron glyph; nested list on open.
- **Config scope**: `itemKey` (child key mirroring `MenuDropdownConfig::itemKey`); `backgroundKey`,
  `outlineKey`, `textKey` (StateColorType, base/hover/select); `indicatorKey` (StateColorType, chevron
  color); `font`, `textHeight`, `textOffset`; `outlineWidth` (bottom divider); `rowHeight`;
  `submenuOffset` (int, new field); `resizes` (bool).
- **Notes**: Lowest-priority entry in this whole inventory per `TODO.txt`'s own note.

#### SendCommandButtonComponent (reuses `ButtonIconComponent`)
- **Description**: Icon button that submits whatever is currently typed in the
  `TypableTextFieldComponent`.
- **Input method**: Click, or Enter key while the text field has focus.
- **Visual feedback**: Standard hover-only icon button.
- **Config scope**: New key (e.g. `LogWindowSend`).
- **Notes**: None beyond the shared `CommandParser` dependency.

#### LogWindowComponent (new — `Units/`)
- **Description**: The composite assembling Terminal display + typable field + log-level menu + send
  button into one floating utility window.
- **Input method**: Delegates to its children.
- **Visual feedback**: Delegates to its children.
- **Config scope**: `terminalKey`, `inputFieldKey`, `logLevelDropdownKey`, `sendButtonKey` (child
  keys); `inputRowHeight`, `padding` (int); `resizes` (bool — see the structural note that
  `PresetBrowserConfig`, the one existing `Units/` config precedent, actually omits this field today;
  Phase 3.3 of the `StateColorConfig` plan fixes that specific omission, so this new config should
  follow the *documented* rule and include it).
- **Notes**: Hosted in its own floating `PanelComponent` — depends on the not-yet-built
  `floating`/`resizes` panel-behavior system (§16 priority 5). Also depends on `LogManager` and
  `CommandParser`, neither built yet.
- **Rename note**: `TODO.txt` separately asks that `ButtonComponent` (an older/legacy name) be renamed
  to `LabelButtonComponent` to disambiguate from the icon-button family now that there are multiple
  buttons — a housekeeping item on an existing component, not part of this cluster's new surface area.

### 1.3 OSC tab

Covers the oscillator lane list (vertical scroll of up to 8 lanes), the shared tuning + routing
surface every lane exposes regardless of type, the "+" type-picker slot, and the type-specific UI for
the two not-yet-built oscillator engines (Wavetable, Basic). The existing Overtone/`HarmonicEditor`
needs no new component.

#### OscillatorLaneListComponent (Unit)
- **Description**: Vertical scrolling container holding up to 8 lane slots plus the trailing "+" add
  slot.
- **Input method**: Mouse-wheel/scrollbar drag to scroll vertically.
- **Visual feedback**: Shows the current scroll window of lanes; add-slot visibility shifts as the
  registry-driven lane count (0–8) changes.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType); `laneSpacing` (int); `resizes` (bool).
- **Notes**: Probably wraps a plain `juce::Viewport`, not `ViewportHorizontalComponent`. Depends on
  the not-yet-built "how many lanes exist" registry state.

#### OscillatorLaneComponent (Unit)
- **Description**: One lane slot; owns which oscillator type is currently active and hosts that
  type's component, swapping it on type change.
- **Input method**: No direct control beyond forwarding to its hosted type component and type badge.
- **Visual feedback**: Renders whichever type component is active; a type-name/icon badge shows
  current type.
- **Config scope**: `typeBadgeBackgroundKey`, `typeBadgeTextKey` (StateColorType); `font`
  (FontManager::Type); `resizes` (bool).
- **Notes**: Genuinely uncertain whether this wrapper is a persistent architectural object or the list
  directly swaps type components in place. Also uncertain who owns `TuningComponent` across a type
  switch — today `OvertoneComponent`'s constructor builds its own internally rather than receiving
  one from a parent, so "tuning is locked across type switches" currently reads more like "the same
  parameter values reapplied to a fresh `TuningComponent`" than "one instance survives the switch."
  Worth a grilling session.

#### OscillatorAddSlotComponent (Component)
- **Description**: The trailing "+" tile at the bottom of the lane list; click opens the inline type
  picker.
- **Input method**: Plain click; no bound parameter.
- **Visual feedback**: Hover/select background; hidden/disabled once 8 lanes exist.
- **Config scope**: `backgroundKey`, `outlineKey`, `iconKey` (StateColorType); `font`
  (FontManager::Type); `outlineWidth`, `outlineRounding` (float); `resizes` (bool).
- **Notes**: Field-for-field identical to `ButtonIconConfig` — may just be a `ButtonIconComponent`
  instance with a "+" glyph.

#### OscillatorTypePickerComponent (Unit)
- **Description**: Inline popup listing the Overtone/Wavetable/Basic tiles.
- **Input method**: Click a tile to select and dismiss; click-outside dismisses.
- **Visual feedback**: Reparented overlay panel.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType); `outlineWidth`,
  `outlineRounding` (float); `tileSpacing` (int); `resizes` (bool).
- **Notes**: Could reuse `MenuDropdownComponent`'s reparented-list/outside-click machinery.

#### OscillatorTypeTileComponent (Component)
- **Description**: One selectable icon+name tile inside the type picker, one per oscillator type.
- **Input method**: Plain click to select. Icon glyph + type name are per-instance ctor args.
- **Visual feedback**: Hover on mouse-enter; no persistent select since the picker closes on click.
- **Config scope**: `backgroundKey`, `outlineKey`, `iconKey`, `textKey` (StateColorType); `font`
  (FontManager::Type, name label); `iconFont` (FontManager::Type, glyph); `outlineWidth`,
  `outlineRounding` (float); `resizes` (bool).
- **Notes**: No existing primitive combines icon + label in one clickable hit-region. Shared shape
  with §1.7's `ModulatorTypePickerComponent` tiles — worth building once.

#### TuningRoutingLockToggleComponent (Component)
- **Description**: Lock/unlock icon toggle indicating whether tuning + routing values persist
  across a type switch.
- **Input method**: Plain click toggles locked/unlocked; per-lane runtime state, not a bound
  parameter (yet).
- **Visual feedback**: Icon glyph swaps locked/unlocked — a `Toggled`-state consumer, per this
  section's cross-cutting convention note.
- **Config scope**: `backgroundKey`, `outlineKey`, `iconKey` (StateColorType); `font`
  (FontManager::Type); `outlineWidth`, `outlineRounding` (float); `resizes` (bool).
- **Notes**: Unresolved whether lock state should live in `ParameterRegistry` or stay pure UI state.

#### RoutingStripComponent (Unit)
- **Description**: Per-lane visualization of which mixer inputs the oscillator feeds, as a vertical
  strip of destination ports; reassignable directly.
- **Input method**: Click a port to toggle its connection; drag from the oscillator's output point to
  a port to connect (multi-destination).
- **Visual feedback**: Draws a connection line to each connected port; port shows connected/hover/
  drop-target state; updates whenever routing changes (control-rate UI event).
- **Config scope**: `backgroundKey`, `outlineKey`, `connectionLineKey` (StateColorType); `portSpacing`
  (int); `resizes` (bool).
- **Notes**: Fully blocked on the not-yet-built Mixer Matrix engine. May end up sharing a low-level
  "cable/port" primitive with the Effects Patcher (§1.5).

#### MixerPortIndicatorComponent (Component)
- **Description**: One destination-port dot within the routing strip.
- **Input method**: Plain click toggles this port's connection.
- **Visual feedback**: Base/hover/select maps to disconnected/hover/connected.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType); `diameter` (float); `resizes` (bool).
- **Notes**: No existing primitive covers a small connection-state dot.

#### WaveformSelectorComponent (Unit)
- **Description**: Basic oscillator's waveform-type picker — a row of mutually-exclusive icon
  buttons (sine/triangle/saw/square+PWM).
- **Input method**: Click one child button; writes the waveform-type enum parameter.
- **Visual feedback**: Currently-selected shape shows the `Toggled`/select state; others base/hover.
- **Config scope**: `spacing` (int); `resizes` (bool) — per-button style lives on the child's own config.
- **Notes**: Blocked on the Basic engine being scoped. Same shape as §1.7's `LfoShapeSelectorComponent`
  — likely one shared primitive bound to different enums via config key.

#### WaveformIconButtonComponent (Component)
- **Description**: One icon button within the waveform selector.
- **Input method**: Plain click selects this shape.
- **Visual feedback**: Base/hover/select — select = "currently active waveform."
- **Config scope**: `backgroundKey`, `outlineKey`, `iconKey` (StateColorType); `font`
  (FontManager::Type); `outlineWidth`, `outlineRounding` (float); `resizes` (bool).
- **Notes**: Needs the `Toggled` state (this section's cross-cutting note) rather than conflating
  "currently selected" with momentary click feedback.

#### WavetableFrameScrubberComponent (Component)
- **Description**: Wavetable oscillator's frame-position control — horizontal scrubber.
- **Input method**: Click-and-drag horizontally; Ctrl for finer control.
- **Visual feedback**: Position marker/handle along the frame range, optionally per-frame tick marks
  (256 frames, per vision §3); a future modulation-arc overlay (§1.8) would apply here too.
- **Config scope**: `backgroundKey`, `outlineKey`, `valueDisplayKey`, `tickMarkKey` (StateColorType);
  `modulatable` (bool); `dragSensitivity` (int); `resizes` (bool).
- **Notes**: Shape closely mirrors `BoxSliderHorizontalConfig` but needs frame-count-aware tick
  rendering. Depends on the not-yet-built Wavetable engine.

#### WavetableDisplayComponent (Component)
- **Description**: Live single-cycle waveform display for the currently-selected wavetable frame.
- **Input method**: Read-only.
- **Visual feedback**: Redraws on frame-position/import change (control-rate, not per-audio-block).
- **Config scope**: `backgroundKey`, `outlineKey`, `waveformLineKey` (StateColorType); `lineThickness`
  (float); `resizes` (bool).
- **Notes**: Candidate consumer of the shared curve-display primitive (this section's cross-cutting
  note). Depends on the Wavetable engine exposing sample data.

#### WaveshaperCurveDisplayComponent (Component)
- **Description**: Live transfer-curve preview for the Basic oscillator's built-in waveshaper stage.
- **Input method**: Read-only.
- **Visual feedback**: Redraws on the bound drive/shape parameter's change (control-rate).
- **Config scope**: `backgroundKey`, `outlineKey`, `curveLineKey` (StateColorType); `lineThickness`
  (float); `resizes` (bool).
- **Notes**: Candidate consumer of the shared curve-display primitive alongside §1.5's
  `AnalyzerDisplayComponent` and §1.7's `EnvelopeCurveDisplayComponent`/`RemapCurveEditorComponent`.

*(Not itemized separately: PWM depth, noise blend, and Basic's filter cutoff/resonance are plain
reuses of `BoxSliderVerticalComponent`/`BoxSliderHorizontalComponent`; a filter-type selector would
reuse `WaveformSelectorComponent`'s icon-row pattern.)*

### 1.4 Mixer tab

Covers the FM/AM/RM/pass-through routing matrix (rows = oscillators, columns = output buses, each
cell a mode selector + depth control) stacked above the Output Mixer (per-bus volume/pan/solo/mute).
No rotary/knob primitive and no bipolar/pan-style slider exist anywhere in the codebase today — see
this section's cross-cutting conventions for how both are resolved.

#### MixerModeSelectorComponent (Component)
- **Description**: Per-cell control that picks the matrix cell's routing mode (FM/AM/RM/pass-through).
- **Input method**: Click-to-cycle through a fixed 4-state enum, OR a compact `MenuDropdownComponent`
  reuse — genuinely undecided.
- **Visual feedback**: A distinct glyph/short label per mode; hover/select tint.
- **Config scope**: `backgroundKey`, `outlineKey`, `glyphKey` (StateColorType); `font`
  (FontManager::Type, icon font); `outlineWidth`, `outlineRounding` (float); `resizes` (bool).
- **Notes**: Depends on the not-yet-built Mixer Matrix engine.

#### MixerDepthKnobComponent (Component)
- **Description**: Per-cell rotary depth control — the confirmed exception to the filled-box slider
  default (this section's cross-cutting note), since a full-height box slider doesn't fit a matrix
  cell.
- **Input method**: Rotary knob drag (vertical drag convention); Ctrl for fine adjustment.
- **Visual feedback**: Arc/pointer position at paint-time. No live audio-rate meter — depth is a
  static parameter value.
- **Config scope**: `backgroundKey`, `outlineKey`, `valueDisplayKey` (StateColorType); `modulatable`
  (bool); `dragSensitivity` (int); `resizes` (bool).
- **Notes**: The first rotary/knob widget in the project.

#### Mixer matrix axis labels (reuses `TextLabelStaticComponent`, new keys only)
- **Description**: Row headers (oscillator names) and column headers (bus names) framing the grid.
- **Input method**: None — read-only.
- **Visual feedback**: Static text only.
- **Config scope**: `textKey` (StateColorType); `font` (FontManager::Type); `textHeight` (int);
  `isItalic` (bool); `justification` (juce::Justification); `resizable` (bool).
- **Notes**: Row/column labels likely need two separate keys (different justification, possibly
  column-header rotation, which `TextLabelStaticComponent` doesn't currently support).

#### MixerMatrixCellComponent (Unit)
- **Description**: One grid cell, composing a mode selector and a depth knob for one
  (oscillator, bus) pair.
- **Input method**: Delegates to its two children.
- **Visual feedback**: Whatever the two children show; may need its own "has any routing" tint.
- **Config scope**: `selectorKey`, `knobKey` (child keys); `internalPadding` (int); `resizable` (bool).
- **Notes**: Direct realization of "cell = mode selector + depth control."

#### MixerMatrixComponent (Unit)
- **Description**: The full routing grid — repeating `MixerMatrixCellComponent` in a 2D layout with
  axis labels.
- **Input method**: No direct input; owns and lays out N×M cell children.
- **Visual feedback**: Grid line/divider rendering, if any.
- **Config scope**: `gridLineKey`, `backgroundKey` (StateColorType); `rowLabelKey`, `columnLabelKey`,
  `cellKey` (child keys); `cellSpacing`/`rowHeight`/`columnWidth` (int); `resizable` (bool).
- **Notes**: Exact matrix dimensions not yet settled per `plugin-vision.md` §4.2 ("settled by
  testing"). This is a concrete instance of the "2D grid" pattern folded into the future dynamic-slot-
  collection session (this section's cross-cutting note).

#### PanControlComponent (Component)
- **Description**: Bipolar pan control for one output bus strip, centered at 0. A concrete instance
  of the confirmed shared bipolar-slider primitive (this section's cross-cutting note).
- **Input method**: Horizontal drag from a center-anchored handle/fill; Ctrl for fine adjustment.
- **Visual feedback**: Fill/handle position relative to a visible center mark.
- **Config scope**: `backgroundKey`, `outlineKey`, `valueDisplayKey`, `centerMarkKey` (StateColorType);
  `modulatable` (bool); `dragSensitivity` (int); `resizes` (bool).
- **Notes**: Depends on the not-yet-built Output Mixer engine.

#### Output-mixer volume fader (reuses `BoxSliderVerticalComponent`, new key only)
- **Description**: Per-bus volume control.
- **Input method**: Vertical drag (existing behavior verbatim).
- **Visual feedback**: Existing fill-bar-vs-box behavior.
- **Config scope**: Standard `BoxSliderVerticalConfig` fields, new key.
- **Notes**: `BoxSliderVerticalComponent`'s ctor takes only a key today (no bound-parameter arg yet)
  — wiring a real per-bus volume parameter is separate unbuilt work.

#### Solo/mute bus buttons (reuses `ButtonIconComponent`, new keys + new component state)
- **Description**: Two per-bus toggle buttons (solo, mute).
- **Input method**: Click, toggling a persistent boolean.
- **Visual feedback**: Needs the `Toggled` state (this section's cross-cutting note) — `ButtonIconComponent`
  currently only tracks `hovering`.
- **Config scope**: `backgroundKey`, `outlineKey`, `iconKey` (StateColorType); `font`
  (FontManager::Type); `outlineWidth`, `outlineRounding` (float); `resizable` (bool). Two new keys:
  `MixerSoloButton`, `MixerMuteButton`.
- **Notes**: Depends on the Output Mixer engine for solo-exclusivity semantics.

#### OutputMixerStripComponent (Unit)
- **Description**: One bus's full control strip: label, volume fader, pan control, solo, mute.
- **Input method**: Delegates to its five children.
- **Visual feedback**: Possibly a strip-level highlight when soloed/muted, pushed down from child
  state.
- **Config scope**: `labelKey`, `volumeKey`, `panKey`, `soloKey`, `muteKey` (child keys);
  `internalSpacing` (int); `resizable` (bool).
- **Notes**: Direct analogue of `TuningComponent`'s composite-of-primitives pattern.

#### OutputMixerComponent (Unit)
- **Description**: Houses one `OutputMixerStripComponent` per output bus, laid out horizontally.
- **Input method**: No direct input; owns/lays out N strip children.
- **Visual feedback**: Purely a layout owner; possibly a shared divider between strips.
- **Config scope**: `backgroundKey`, `dividerKey` (StateColorType); `stripKey` (child key);
  `stripSpacing` (int); `resizable` (bool).
- **Notes**: Bus count must match `MixerMatrixComponent`'s column count for the two sections to read
  as one structure — open coordination question. Depends on the Output Mixer engine.

### 1.5 Effects tab (Patcher)

**[Explicitly marked OPEN in `plugin-vision.md` §6.3]** — the least settled area. A direct read of
`lib/JUCE/extras/AudioPluginHost/Source/UI/GraphEditorPanel.h` confirms JUCE's own reference splits
into node/cable/port sibling components (the same three-way split below) but has **no zoom/pan of its
own** — the zoom+pan+"always keyboard-targetable regardless of zoom" requirement (§14) is genuinely
new work JUCE's reference doesn't cover.

#### PatcherCanvasComponent (tentative new `Graphics/Patcher/` family)
- **Description**: The zoomable/pannable surface owning all node/cable components and tracking
  keyboard focus.
- **Input method**: Click-drag pans; wheel zooms; right-click or a "+" button opens the node-search
  menu; Tab/arrows move keyboard focus.
- **Visual feedback**: Background grid scaling with zoom; a focus-ring drawn at a **constant
  screen-space width regardless of zoom** (counter-scaled at paint-time).
- **Config scope**: `backgroundKey`, `gridLineKey`, `focusRingKey` (StateColorType); `gridSpacing`
  (float, at 1.0 zoom); `focusRingWidth` (float); `minZoom`/`maxZoom` (float); `zoomSensitivity`
  (float); `resizes` (bool).
- **Notes**: `ViewportHorizontalComponent` only remaps 1D scroll — no existing primitive does 2D
  pan+zoom. Depends on the not-yet-built `EffectsPatcherEngine`.

#### PatcherNodeComponent (Unit — likely reuses `PanelComponent`+`HeaderComponent`+`PresetBrowserComponent`)
- **Description**: One effect node box, freely positioned on the canvas, in the standard panel
  format.
- **Input method**: Click-drag on the header repositions it; click selects.
- **Visual feedback**: Selected/keyboard-focused outline; attached cables recompute every drag frame.
- **Config scope**: Plausibly no new config — reuses `PanelConfig`/`HeaderConfig`, plus optionally
  `selectedOutlineKey` (StateColorType); `resizes` (bool).
- **Notes**: Genuinely open whether a distinct config is needed. Depends on `EffectsPatcherEngine`.

#### PatcherAnchorNodeComponent (Unit — variant of `PatcherNodeComponent`)
- **Description**: The always-present Audio In/Out nodes, fixed to the engine's true entry/exit
  points, exempt from drag/delete.
- **Input method**: Click-to-select/keyboard-focus only.
- **Visual feedback**: Must stay visible **and** keyboard-targetable regardless of pan/zoom — likely
  needs a different render mode than ordinary nodes.
- **Config scope**: `anchoredOutlineKey` (StateColorType); `resizes` (bool).
- **Notes**: The single most technically uncertain widget in this area — "always visible regardless
  of zoom" is a hard constraint with no described mechanism anywhere; no existing primitive or JUCE
  reference covers it.

#### PatcherPortComponent (Component)
- **Description**: One input/output connection point on a node's edge.
- **Input method**: Click-drag starting on a port begins a new cable; dragging an existing cable's
  end off its port deletes it.
- **Visual feedback**: Empty vs. connected fill state; hover highlight when a valid drop target.
- **Config scope**: `fillKey`, `connectedFillKey`, `validTargetKey`, `invalidTargetKey`
  (StateColorType); `radius` (float); `resizes` (bool).
- **Notes**: JUCE's `PinComponent` (`GraphEditorPanel.h`) is the direct structural analog.

#### PatcherCableComponent (Component)
- **Description**: The bezier curve connecting two ports.
- **Input method**: Not directly clicked to create; dragging an endpoint off its anchor and
  releasing in empty space deletes the connection.
- **Visual feedback**: Path recomputed whenever either endpoint moves or the canvas transform
  changes; a distinct "about to delete" visual while detaching.
- **Config scope**: `cableKey` (StateColorType, base/hover); `deletePreviewKey` (StateColorType);
  `cableWidth` (float); `curveTension` (float); `resizes` (bool).
- **Notes**: No existing primitive draws a curved connector — `juce::Path`'s `cubicTo`/`quadraticTo`
  is the likely mechanism.

#### AnalyzerDisplayComponent (Component — `Graphics/Components/`, shared with §1.6)
- **Description**: Small live visual analyzer on a node's face (EQ curve, gain-reduction meter,
  waveform).
- **Input method**: Primarily read-only.
- **Visual feedback**: Live-updating render from audio-rate analysis data, read on a `juce::Timer`-
  driven repaint (not per-sample).
- **Config scope**: `backgroundKey`, `traceKey`, `gridKey` (StateColorType); `refreshRateHz` (int);
  `resizes` (bool).
- **Notes**: Its metering modes are a candidate consumer of the shared meter primitive; its curve
  modes are a candidate consumer of the shared curve-display primitive (both this section's
  cross-cutting notes). Depends on each not-yet-built effect DSP engine exposing analysis data.

#### PatcherNodeSearchMenuComponent (Unit)
- **Description**: The searchable/filterable effect-type list shown on right-click or the "+" button.
- **Input method**: Composes a `TypableTextFieldComponent` (§1.2) above scrollable `MenuItemComponent`
  rows; keyboard up/down+Enter as the accessible alternative.
- **Visual feedback**: Row list live-filters on every keystroke.
- **Config scope**: Child key reference to a `TypableTextFieldConfig`; `resizes` (bool).
- **Notes**: If the ~7 v1 effects end up grouped by category, this pulls in `MenuFolderComponent`
  (§1.2).

#### PatcherZoomControlComponent (Component or Unit)
- **Description**: A small persistent on-canvas affordance to change zoom without a scroll gesture.
- **Input method**: Two zoom in/out clicks, or a draggable percentage readout.
- **Visual feedback**: Live percentage readout tracking current zoom.
- **Config scope**: `backgroundKey`, `outlineKey`, `textKey` (StateColorType); `font`
  (FontManager::Type); `zoomStep` (float); `resizes` (bool).
- **Notes**: Inferred from §14's accessibility mandate, not explicitly named in `plugin-vision.md`.

### 1.6 Mod Matrix tab

Serum-style, but strips read top-to-bottom instead of horizontally; direct assignment + depth editing
+ real-time metering inline (`plugin-vision.md` §6.4).

#### ModSignalMeterComponent (Component)
- **Description**: Live fill/needle readout of a single modulation source's instantaneous output
  value — a concrete instance of the confirmed shared meter primitive (this section's cross-cutting
  note), likely `ModSignalMeterVerticalComponent` for this strip layout.
- **Input method**: None — read-only.
- **Visual feedback**: Repaints at **control rate**, driven by a `Timer` reading a lock-free-published
  value from the audio thread — never per-sample, never painted directly from the audio thread.
- **Config scope**: `backgroundKey`, `outlineKey`, `signalFillKey` (StateColorType); `needleWidth`
  (float); `resizes` (bool).
- **Notes**: Shares its shape with §1.7's `ModOutputMeterComponent` and the metering half of §1.5's
  `AnalyzerDisplayComponent`.

#### ModDepthHandleComponent (Component)
- **Description**: Bipolar draggable puck setting a signed modulation depth (−100%…+100%) for one
  assignment cell — a concrete instance of the confirmed shared bipolar-slider primitive.
- **Input method**: Drag gesture (along the strip's own axis) directly on the puck/track.
- **Visual feedback**: Track fills from a center zero-point in either direction; distinct positive/
  negative colour; an unassigned cell shows the track with no handle/fill.
- **Config scope**: `trackBackgroundKey`, `trackOutlineKey` (StateColorType); `depthFillPositiveKey`,
  `depthFillNegativeKey` (StateColorType); `handleKey` (StateColorType, base/hover/select);
  `dragSensitivity` (int); `resizes` (bool).
- **Notes**: Same new-primitive category as §1.4's `PanControlComponent`.

#### ModMatrixCellComponent (Unit)
- **Description**: One row inside a modulator's strip — pairs a destination label with its
  `ModDepthHandleComponent` and `ModSignalMeterComponent`.
- **Input method**: Composes children's inputs; clicking the destination label likely jumps UI focus
  to that parameter's control.
- **Visual feedback**: Composite of its children; row may highlight when its destination is being
  edited elsewhere.
- **Config scope**: `destinationLabelKey`, `depthHandleKey`, `meterKey` (child keys);
  `rowBackgroundKey` (StateColorType, base/select); `rowHeight` (float); `resizes` (bool).
- **Notes**: Straightforward composite once the two primitives above exist.

#### ModMatrixStripComponent (Unit)
- **Description**: Vertical stack of `ModMatrixCellComponent`s for one modulator's assignments,
  topped by a column header — the "vertical modulation strip."
- **Input method**: Hosts children.
- **Visual feedback**: Outline/background highlight when its modulator holds "global focus."
- **Config scope**: `headerKey`, `cellKey` (child keys); `backgroundKey`, `outlineKey`
  (StateColorType, base/select); `stripWidth` (float); `resizes` (bool).
- **Notes**: If a strip exceeds vertical space it may need its own vertical scroll — no
  `ViewportVerticalComponent` exists yet (only horizontal).

#### ModMatrixColumnHeaderComponent (Component)
- **Description**: Small header block identifying a strip's owning modulator.
- **Input method**: Click likely sets this modulator as globally-focused; possible drag-to-reorder.
- **Visual feedback**: Select-state highlight when currently focused.
- **Config scope**: `backgroundKey`, `outlineKey`, `textKey` (StateColorType, base/hover/select);
  `font` (FontManager::Type); `resizes` (bool).
- **Notes**: A modulator's own identity colour (if any) is per-instance content, not config.

#### ModMatrixComponent (Unit)
- **Description**: The whole tab — a horizontally-scrolling row of per-modulator
  `ModMatrixStripComponent`s.
- **Input method**: Horizontal scroll via `ViewportHorizontalComponent`.
- **Visual feedback**: Strips appear/disappear as modulators are added/removed (max 32).
- **Config scope**: `viewportKey`, `stripKey` (child keys); `backgroundKey` (StateColorType);
  `resizes` (bool).
- **Notes**: Add/remove reuses `ButtonIconComponent` — no new component needed.

### 1.7 Modulator panel (persistent, lower third)

The largest area — the persistent card container plus per-type face UI for all 8 modulator types
named in `TODO.txt` (AHDSR/Global ADSR, Arpeggillator, LFO, X&Y pad, Remap, math-expression remap,
random gater, random signals, random pitcher).

#### ModulatorPanelComponent (Unit)
- **Description**: The persistent lower-third container laying out modulator cards, anchoring the
  Global ADSR card, and owning reorder-drag state.
- **Input method**: Receives drag gestures bubbled from each card's drag handle; click on the "+"
  slot.
- **Visual feedback**: Renders the current reorder insertion point during a drag; hides "+" at the
  32-cap.
- **Config scope**: `headerKey` (`std::optional<HeaderType>`, likely `std::nullopt`); `backgroundKey`,
  `outlineMainKey`, `outlineAccentKey` (StateColorType); `cardWidth`/`cardHeight` (int); `cardSpacing`
  (int); `addSlotKey` (child key); `resizes` (bool).
- **Notes**: Almost certainly a `PanelComponent` subclass. Horizontal scroll reuses
  `ViewportHorizontalComponent`. Depends on the not-yet-built `ModulationRouter`.

#### ModulatorCardComponent (Unit)
- **Description**: The generic reusable card shell every one of the 8 per-type cards is built from,
  parallel to `OvertoneComponent`/`PanelComponent`.
- **Input method**: Hosts a swappable per-type face; header close/minimize + a drag-handle region.
- **Visual feedback**: Highlight ring when holding "global modulation focus" (§1.8); a distinct
  visual state for the anchored Global ADSR card (no header, not draggable).
- **Config scope**: `headerKey` (`std::optional<HeaderType>`); `backgroundKey`/`outlineMainKey`/
  `outlineAccentKey`/`selectedKey`/`backgroundHoverKey` (StateColorType, mirrors `PanelConfig`);
  `focusHighlightKey` (StateColorType, new role); `resizes` (bool).
- **Notes**: `reorderable`/`anchored` are component state, not config, pushed down the same way
  `PanelComponent::setFloating()` pushes to `HeaderComponent`.

#### ModulatorReorderIndicatorComponent (Component)
- **Description**: The insertion-point bar/ghost shown between two cards during a drag-reorder.
- **Input method**: None directly.
- **Visual feedback**: A bar or translucent card-shaped silhouette.
- **Config scope**: `colorKey` (StateColorType); `width` (int); `resizes` (bool).
- **Notes**: Could plausibly be a private nested class of `ModulatorPanelComponent` rather than a
  standalone config-driven component.

#### ModulatorTypePickerComponent (Unit)
- **Description**: The picker opened by the "+" slot, choosing one of the 8 modulator types.
- **Input method**: Click one of 8 icon tiles.
- **Visual feedback**: Hover/select highlight per tile.
- **Config scope**: `tileKey` (child key, shared for all 8 tiles); `backgroundKey`, `outlineKey`
  (StateColorType); `columns` (int); `resizes` (bool).
- **Notes**: Same conceptual slot as §1.3's OSC-tab "+" picker — the two likely share one new
  tile-picker primitive (`OscillatorTypeTileComponent`).

#### ModOutputMeterComponent (Component)
- **Description**: A small live-value readout on every card's face (LFO phase, random signal's
  current sample, gate on/off, envelope stage progress) — a concrete instance of the shared meter
  primitive.
- **Input method**: Read-only.
- **Visual feedback**: A moving needle/bar/dot reflecting live control-rate data.
- **Config scope**: `backgroundKey`, `fillKey` (StateColorType); `resizes` (bool).
- **Notes**: Hard-blocked on the not-yet-built `ModulationRouter`/per-source engines.

#### EnvelopeStageComponent (Component)
- **Description**: One draggable stage/breakpoint handle on the AHDSR envelope graph (Attack, Hold,
  Decay, Sustain, Release each reuse this one widget).
- **Input method**: Click-and-drag the point within the time/level graph.
- **Visual feedback**: Hover/select on the handle; a readout of the exact value while dragging.
- **Config scope**: `handleKey` (StateColorType, base/hover/select); `lineKey` (StateColorType);
  `radius` (float); `resizes` (bool).
- **Notes**: No existing primitive covers a 2D point-on-a-graph drag (closest analog,
  `TextLabelDraggableComponent`, is 1D). Should read Ctrl-for-fine-control.

#### EnvelopeCurveDisplayComponent (Component)
- **Description**: The background curve behind the 5 `EnvelopeStageComponent` handles — a concrete
  instance of the shared curve-display primitive.
- **Input method**: None directly (read-only).
- **Visual feedback**: The envelope shape, redrawn live as handles move.
- **Config scope**: `curveKey` (StateColorType); `fillKey` (StateColorType, optional); `lineWidth`
  (float); `resizes` (bool).
- **Notes**: Built on `juce::Path`.

#### AhdsrCardComponent (Unit)
- **Description**: The full per-modulator AHDSR card face: 5× `EnvelopeStageComponent` + one
  `EnvelopeCurveDisplayComponent`, plus an ms/note-length input toggle.
- **Input method**: Drag the 5 stage handles; a mode toggle/menu for ms vs. note-length entry.
- **Visual feedback**: Live envelope shape; Sustain as % (per-modulator) or dB (Global ADSR).
- **Config scope**: `sustainUnit` (enum: Percent/Decibel — Global ADSR and per-modulator ADSR are
  **not** co-located per convention rule 7, so they stay two distinct config keys); `noteLengthMenuKey`
  (child key); `backgroundKey`, `outlineKey` (StateColorType); `resizes` (bool).
- **Notes**: The Global ADSR card is this same component, built from a separate `GlobalAdsrCard`
  config key plus the `anchored`/non-reorderable state flag on the hosting card shell.

#### ModulationTimingControlComponent (Component)
- **Description**: A shared internal-clock control (sync-to-DAW / free-running rate) reused by the
  LFO card and the Random Signals card.
- **Input method**: A mode selector (Sync/Free/Envelope-N-times) plus a note-division dropdown or a
  rate box slider.
- **Visual feedback**: Which mode is active; in Envelope mode, a step-count readout.
- **Config scope**: `modeMenuKey`, `rateSliderKey`, `stepCountFieldKey` (child keys); `resizes` (bool).
- **Notes**: Genuinely shared across 2+ modulator types — build once.

#### LfoShapeSelectorComponent (Component)
- **Description**: An icon-button row bound to the LFO's waveform shape enum (sine/tri/saw/square —
  explicitly without random/sample-and-hold, per `TODO.txt`).
- **Input method**: Click one icon to select.
- **Visual feedback**: Selected-state highlight (needs the `Toggled` state).
- **Config scope**: `tileKey` (child key); `spacing` (int); `resizes` (bool).
- **Notes**: Same shape as §1.3's `WaveformSelectorComponent`.

#### LfoCardComponent (Unit)
- **Description**: The LFO card face: shape selector + timing control + a curve/phase preview.
- **Input method**: Shape row, rate/sync control, depth/offset sliders.
- **Visual feedback**: A small live waveform preview (likely reuses `ModOutputMeterComponent`).
- **Config scope**: `backgroundKey`, `outlineKey`, `previewKey` (StateColorType); `resizes` (bool).
- **Notes**: Mostly composition of existing + already-listed new primitives.

#### XYPadComponent (Component)
- **Description**: A 2D touch/drag surface producing two independent output values simultaneously.
- **Input method**: Click-and-drag a puck anywhere within a square bounds.
- **Visual feedback**: The puck's current position; optionally a trail or gridlines.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType); `puckKey` (StateColorType,
  base/hover/select); `gridKey` (StateColorType, optional); `resizes` (bool).
- **Notes**: No existing primitive covers simultaneous independent 2-axis drag output.

#### XYPadCardComponent (Unit)
- **Description**: The card wrapper hosting one `XYPadComponent` plus two independent output-
  assignment affordances.
- **Input method**: Delegates to the pad; adds per-axis drag-and-drop source handles.
- **Visual feedback**: Which axis is currently being dragged for assignment.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType); `resizes` (bool).
- **Notes**: Breaks the "one output per source" assumption — needs the drag-and-drop assignment
  plumbing extended to >1 output per card, shared with the Arpeggillator's 3 outputs.

#### RemapCurveEditorComponent (Component)
- **Description**: A user-drawable X/Y curve mapping an input modulation signal to a remapped output
  — both symmetric and asymmetric variants for bipolar modulation. The one *editable* extension of
  the shared curve-display primitive (this section's cross-cutting note).
- **Input method**: Click to add/remove control points; drag a point to reposition; drag a segment to
  bend its curve.
- **Visual feedback**: The live curve shape; a moving marker showing where the current input value
  maps to.
- **Config scope**: `backgroundKey`, `outlineKey`, `curveKey` (StateColorType); `pointKey`
  (StateColorType, base/hover/select); `liveMarkerKey` (StateColorType); `symmetric` (bool); `resizes`
  (bool).
- **Notes**: The most novel widget in this whole inventory — JUCE has no built-in spline/curve editor;
  `juce::Path` supports rendering but authoring/editing points is entirely custom code.

#### RemapCardComponent (Unit)
- **Description**: The Remap card: curve editor plus an input-source selector.
- **Input method**: The curve editor, plus a menu dropdown to pick the input source.
- **Visual feedback**: Same as the curve editor; selected input's name in the dropdown trigger.
- **Config scope**: `inputMenuKey` (child key); `backgroundKey`, `outlineKey` (StateColorType);
  `resizes` (bool).
- **Notes**: Input-source selection foreshadows the same question the math-expression remap needs.

#### MathExpressionFieldComponent (Component)
- **Description**: A text field where the user types a mathematical expression mapping input to
  output.
- **Input method**: Free-text typing (`juce::TextEditor`-backed, same base as `TypableTextFieldComponent`).
- **Visual feedback**: An invalid-expression state — resolved by this section's `StateColorConfig::State`
  broadening note (an `Error`-type state added when this widget is actually built, same additive
  mechanism as `Toggled`).
- **Config scope**: `backgroundKey`, `outlineKey`, `textKey` (StateColorType, incl. the error state);
  `font` (FontManager::Type); `resizes` (bool).
- **Notes**: Likely shares its base text-input machinery with `TypableTextFieldComponent` (§1.2/§1.5).
  `TODO.txt` also floats a "sidechain input"/settable input-number option.

#### MathExpressionCardComponent (Unit)
- **Description**: The math-expression remap card: field + input-source picker.
- **Input method**: Type expression; pick input source.
- **Visual feedback**: Live evaluated-output preview.
- **Config scope**: `inputMenuKey` (child key); `backgroundKey`, `outlineKey` (StateColorType);
  `resizes` (bool).
- **Notes**: Depends on a not-yet-designed expression parser/evaluator (`Core/`-side).

#### StepProbabilityGridComponent (Component)
- **Description**: A clickable grid of steps/cells for the Random Gater's sequencing modes.
- **Input method**: Click/drag across cells to toggle or set a per-step probability/gate value;
  likely one grid per output (×3).
- **Visual feedback**: Filled/shaded cells showing probability; a moving playhead column.
- **Config scope**: `cellOnKey`, `cellOffKey`, `playheadKey`, `gridLineKey` (StateColorType); `steps`
  (int); `resizes` (bool).
- **Notes**: Exact interaction model per mode is unresolved — `TODO.txt`'s "multiple different modes"
  needs a design pass before implementation.

#### RandomGaterCardComponent (Unit)
- **Description**: The Random Gater card: 3× `StepProbabilityGridComponent` plus a mode dropdown.
- **Input method**: Grid(s) plus mode menu; feeds `ModulationTimingControlComponent`.
- **Visual feedback**: 3 simultaneous `ModOutputMeterComponent` indicators.
- **Config scope**: `modeMenuKey` (child key); `backgroundKey`, `outlineKey` (StateColorType);
  `resizes` (bool).
- **Notes**: Highest-uncertainty card of the 8 — modes are unenumerated anywhere in the source docs.

#### RandomSignalCardComponent (Unit)
- **Description**: 3 outputs, each a selectable algorithm from a list, timed by
  `ModulationTimingControlComponent` or externally triggered.
- **Input method**: Per-output algorithm menu (×3), shared timing control, trigger-source selector.
- **Visual feedback**: 3× `ModOutputMeterComponent`.
- **Config scope**: `algorithmMenuKey`, `triggerMenuKey` (child keys); `backgroundKey`, `outlineKey`
  (StateColorType); `resizes` (bool).
- **Notes**: "List of algorithms" is unenumerated. External-trigger creates a cross-modulator
  dependency `ModulationRouter` needs to support generally.

#### VoiceAssignmentMatrixComponent (Component)
- **Description**: A grid mapping the Random Pitcher's random-pitch outputs to specific oscillator
  voices. A concrete instance of the recurring 2D grid shape (this section's cross-cutting note).
- **Input method**: Click/toggle cells (or drag) to assign.
- **Visual feedback**: Filled cells for active assignments.
- **Config scope**: `cellOnKey`, `cellOffKey`, `gridLineKey` (StateColorType); `resizes` (bool).
- **Notes**: Same "no grid/matrix widget exists yet" gap as §1.4/§1.5.

#### ScaleLockSelectorComponent (reuses `MenuDropdownComponent`, config-key-only)
- **Description**: A scale picker constraining the Random Pitcher's output. Depends on the
  global key/scale concept now added to `plugin-vision.md` §17.
- **Input method**: Menu dropdown selecting root + scale type.
- **Visual feedback**: Currently selected scale name.
- **Config scope**: New `MenuDropdownType`/`MenuItemType` entries — not a new component/config class.
- **Notes**: Flagged so it doesn't get accidentally over-built as a new class.

#### RandomPitcherCardComponent (Unit)
- **Description**: `VoiceAssignmentMatrixComponent` + `ScaleLockSelectorComponent` + chord-spread
  controls.
- **Input method**: The matrix, the scale dropdown, plus existing sliders.
- **Visual feedback**: Live pitch values per assigned voice.
- **Config scope**: `backgroundKey`, `outlineKey` (StateColorType); `resizes` (bool).
- **Notes**: Depends on the not-yet-built voice/polyphony manager (`plugin-vision.md` §5).

#### ArpeggillatorCardComponent (Unit)
- **Description**: The Arpeggillator's card face — behavior detailed in `plugin-vision.md` §4.1.1.
- **Input method**: Trigger-mode selector plus a "quick-action" pre-wiring button.
- **Visual feedback**: 3× `ModOutputMeterComponent` (gate, pitch-offset, modulation) — same 3-output
  pattern as `XYPadCardComponent`.
- **Config scope**: `triggerModeMenuKey`, `quickActionButtonKey` (child keys); `backgroundKey`,
  `outlineKey` (StateColorType); `resizes` (bool).
- **Notes**: Reinforces designing the drag-and-drop assignment system generically for "1..N outputs
  per card" from the start.

### 1.8 Modulation display on parameter controls

#### ModulationArcOverlay (shared helper/mixin — NOT a standalone Component; style in `Configs/Shared/`)
- **Description**: Paint-logic drawing one modulation-depth arc on top of a host control, reflecting
  the globally-focused modulator's assignment.
- **Input method**: None of its own — reads host bounds + assignment data each repaint; forwards a
  click hit-test to open the depth popup.
- **Visual feedback**: Arc sweep proportional to depth/range (two-tone positive/negative), optionally
  a live control-rate indicator dot.
- **Config scope** (`ModulationArcStyleConfig`, `Configs/Shared/`, one shared instance like
  `StateColorConfig`): `arcTrackKey`, `arcDepthPositiveKey`, `arcDepthNegativeKey`,
  `arcLiveIndicatorKey` (StateColorType); `arcThickness`, `arcInset` (float); `resizes` (bool —
  questionable fit since this tracks host bounds, kept for consistency, flagged as the kind of
  exception `resizable`'s own doc comment anticipates).
- **Notes**: Must be a shared helper/mixin, not a standalone component — `BoxSliderVertical/Horizontal`
  and `TextLabelDraggableComponent` have unrelated bounds. Hard-depends on `ModulationRouter`.

#### ModulationDepthPopupComponent (Unit)
- **Description**: Floating popup opened by clicking a control's arc; shows/edits depth as %, in
  parameter-native units, plus start/end points.
- **Input method**: Draggable/type-to-edit fields for percent depth, native-unit depth, start/end.
- **Visual feedback**: Numeric readouts plus an embedded `ModRangeVisualizerComponent`.
- **Config scope**: `percentFieldKey`, `nativeUnitFieldKey`, `startFieldKey`, `endFieldKey` (child
  keys); `descriptorKey`, `rangeVisualizerKey` (child keys); `backgroundKey`, `outlineKey`
  (StateColorType); `resizes` (bool).
- **Notes**: `TextLabelDraggableConfig` has no unit-suffix/`%`-display field yet — needs either a new
  field or a light wrapper.

#### ModRangeVisualizerComponent (Component)
- **Description**: Mini bar depicting the parameter's full range with modulated start/end points and
  a live position marker.
- **Input method**: Two independent draggable markers (start, end).
- **Visual feedback**: Filled span between start/end; a moving live-position tick at control rate.
- **Config scope**: `trackBackgroundKey`, `trackOutlineKey`, `spanFillKey` (StateColorType);
  `startMarkerKey`, `endMarkerKey` (StateColorType, base/hover/select each); `liveIndicatorKey`
  (StateColorType); `markerWidth` (float); `resizes` (bool).
- **Notes**: No existing primitive covers a two-handle range-span control.

### 1.9 Built-in keyboard strip

A direct read of `lib/JUCE/modules/juce_audio_utils/gui/juce_MidiKeyboardComponent.h/.cpp` confirms
JUCE ships mouse-position-driven velocity already proven out, but no aftertouch, no scale-highlight
concept, and a raw `ColourIds`/`LookAndFeel` color model that doesn't fit this project's
`StateColorType`/`ConfigFactory` architecture — building fresh is the recommended direction, at most
borrowing its key-geometry math.

#### KeyboardStripComponent (Component)
- **Description**: The piano-key strip itself — one primitive drawing the full visible key range.
- **Input method**: Mouse-down → note-on with velocity from mouse Y; mouse-drag while held →
  aftertouch. Reads current scale/highlight state and visible note range.
- **Visual feedback**: Pressed-key highlight, scale-highlight dimming of out-of-scale keys,
  natural/sharp rendering.
- **Config scope**: `naturalKeyKey`, `sharpKeyKey`, `naturalKeyDimmedKey`, `sharpKeyDimmedKey`,
  `pressedKeyKey`, `outlineKey` (StateColorType — 6 roles, a genuinely rich need vs. the usual 1-3);
  `blackKeyWidthRatio`, `blackKeyHeightRatio` (float); `aftertouchEnabled` (bool); `resizes` (bool).
- **Notes**: `juce::MidiKeyboardState` (a state container, not a UI class) is a reasonable underlying
  note-bookkeeping helper even if rendering is built fresh. Where the scale itself is selected depends
  on the global key/scale concept now in `plugin-vision.md` §17.

#### WheelComponent (Component, covers both pitch and mod wheel)
- **Description**: A single vertical-drag wheel used for both pitch and mod wheels — a concrete
  instance of the confirmed shared bipolar-slider primitive (axis=Vertical, springReturn differs).
- **Input method**: Vertical drag sets a bipolar (pitch) or unipolar (mod) value; springs back to
  center on release only if `springReturn` is set.
- **Visual feedback**: Current wheel position; a center-line marker when bipolar.
- **Config scope**: `trackKey`, `outlineKey`, `fillKey`, `centerLineKey` (StateColorType); `bipolar`
  (bool); `springReturn` (bool); `springReturnSpeed` (float); `dragSensitivity` (int); `resizes`
  (bool). Two keys off one class: `Wheel_Pitch` (bipolar=true, springReturn=true), `Wheel_Mod`
  (bipolar=false, springReturn=false).
- **Notes**: Genuinely debatable vs. a `BoxSliderVerticalComponent` reuse for the mod wheel alone —
  the shared-base decision favors one matched-pair primitive.

#### OctaveShiftComponent (reuses `ButtonIconComponent`)
- **Description**: Left/right icon buttons shifting the keyboard strip's visible note range.
- **Input method**: Two icon-button clicks, writing to `KeyboardStripComponent`'s visible-range state.
- **Visual feedback**: Current octave/range readout, or buttons showing enabled/disabled at limits.
- **Config scope**: Two new keys against `ButtonIconConfig` (e.g. `_Left`/`_Right`).
- **Notes**: Whether a current-octave readout needs its own `TextLabelStaticComponent` is open.

#### GlideTimeComponent (reuses `TextLabelDraggableComponent`)
- **Description**: The glide (portamento) time value, editable as a draggable numeric field.
- **Input method**: Vertical-drag-to-adjust, same interaction as the existing tuning fields.
- **Visual feedback**: Current numeric value as text.
- **Config scope**: New key against `TextLabelDraggableConfig`.
- **Notes**: Clean reuse case.

#### PortamentoToggleComponent / MonoToggleComponent (Components/, reuse candidates)
- **Description**: On/off toggles for glide-between-notes and mono/poly voice mode.
- **Input method**: Click to toggle a persistent boolean.
- **Visual feedback**: Needs the `Toggled` state (this section's cross-cutting note) — reusing an
  existing button as-is would conflate "currently being clicked" with "currently on."
- **Config scope**: Same shape as `ButtonTextConfig`/`ButtonIconConfig` once the `Toggled` state
  exists on the relevant `StateColorConfig` entries.
- **Notes**: This exact gap was independently confirmed by three areas (here, §1.3's waveform
  selector, §1.4's solo/mute) — resolved by this section's cross-cutting `StateColorConfig::State`
  note, no separate mechanism needed.

#### VoiceCountComponent (reuses `TextLabelDraggableComponent`)
- **Description**: Numeric voice-count/polyphony-limit control.
- **Input method**: Draggable numeric field, integer-snapped, bounded range.
- **Visual feedback**: Current voice count as text.
- **Config scope**: New key against `TextLabelDraggableConfig`.
- **Notes**: Only relevant in poly mode — cross-component behavior with `MonoToggleComponent`.

#### PitchBendRangeComponent (input method uncertain)
- **Description**: Sets the pitch wheel's bend range in semitones (default ±2, per vision §6.7).
- **Input method**: Uncertain — a dropdown of common ranges, a free-entry field, or a popup reached
  by right-clicking the wheel.
- **Visual feedback**: Current range value.
- **Config scope**: Whichever existing component is chosen, new key.
- **Notes**: The vision doc doesn't specify placement/input method.

#### ScaleSelectorComponent (candidate — uncertain whether in-scope for this area at all)
- **Description**: Root note + scale-type picker driving `KeyboardStripComponent`'s dimming.
  Directly answers the global key/scale concept flagged in `plugin-vision.md` §17.
- **Input method**: Likely two `MenuDropdownComponent` instances or one combined dropdown.
- **Visual feedback**: Current root/scale selection.
- **Config scope**: Reuses `MenuDropdownConfig`/`MenuItemConfig` with new keys if built here.
- **Notes**: Whether this control lives in the keyboard strip or is a plugin-wide setting sourced
  elsewhere is exactly what `plugin-vision.md` §17's new OPEN item needs to resolve.

#### KeyboardControlStripUnit (Unit)
- **Description**: The composite laying out the wheels, glide/portamento, mono/voice-count, and
  pitch-bend-range controls together as one row.
- **Input method**: N/A — pure composition/layout.
- **Visual feedback**: N/A directly.
- **Config scope**: Child keys for each control, spacing/padding fields, `resizes` trailing.
- **Notes**: Matches the existing `Units/` pattern.

#### BuiltInKeyboardUnit (Unit, candidate top-level wrapper)
- **Description**: The outermost composite matching §6.7 as a whole.
- **Input method**: N/A — composition only.
- **Visual feedback**: N/A directly.
- **Config scope**: Child keys (`KeyboardStripType`, `KeyboardControlStripType`, optional
  `PanelType`/`HeaderType`), `resizes` trailing.
- **Notes**: Whether it's worth having versus placing its two children directly in `PluginEditor` is
  a genuine judgment call.

### 1.10 Configurable-constants editor

#### ConstantsEditorComponent (Unit)
- **Description**: Lists every registered configurable constant by name with a live-editable value,
  plus an export-to-JSON action.
- **Input method**: Scrollable list; delegates editing to its row components.
- **Visual feedback**: Delegates to rows; possibly a "modified since export" indicator.
- **Config scope**: `rowKey`, `exportButtonKey` (child keys); viewport/scroll fields (mirrors
  `ViewportHorizontalConfig`'s pattern, vertical variant); `resizes` (bool).
- **Notes**: Depends on a not-yet-built `Core/Util/ConstantsLoader`. Plausibly hosted inside the log
  window (§1.2) rather than its own top-level panel.

#### ConstantsRowComponent (Components/ or Units/)
- **Description**: One name+value pair — e.g. `MaxOscillatorSlots = 8`.
- **Input method**: Click the value field to type an exact replacement number.
- **Visual feedback**: Name label (static), value field; a plausible "differs from compiled default"
  highlight.
- **Config scope**: `nameTextKey` (StateColorType, base-only); `valueBackgroundKey`,
  `valueOutlineKey`, `valueTextKey` (StateColorType); `font` (FontManager::Type); `nameTextHeight`,
  `valueTextHeight`, `rowHeight` (int); `resizes` (bool).
- **Notes**: Closer to a numeric variant of `TypableTextFieldComponent` than to
  `TextLabelDraggableComponent` (which is built around a bound `RangedAudioParameter&`, not a POD
  constant).

#### ConstantsExportButtonComponent (reuses `ButtonTextComponent` or `ButtonIconComponent`)
- **Description**: Exports the current constants set to a `.json` file for release.
- **Input method**: Click; opens a `juce::FileChooser` save dialog.
- **Visual feedback**: Standard hover-only button; success/failure reports through §1.11's
  notification system.
- **Config scope**: New key against `ButtonTextConfig`/`ButtonIconConfig`.
- **Notes**: A natural first consumer of §1.11.

### 1.11 Notification system

**New subsection** — not present in the prior version of this doc. Covers the bottom-right toast/
notification area (`TODO.txt`: command failures, settings/preset/skin load failures, element-limit
reached).

#### NotificationToastComponent (Component)
- **Description**: One dismissable message box reporting a failure or event.
- **Input method**: No required input; click-to-dismiss early is plausible. Auto-dismisses after a
  timeout.
- **Visual feedback**: Appears, stays visible for N seconds, fades out, is removed.
- **Config scope**: Per convention rule 5, plausibly one config **per severity**
  (`NotificationToastError`/`Warning`/`Info`): `backgroundKey`, `outlineKey`, `textKey`, `iconKey`
  (StateColorType, base-only); `font` (FontManager::Type); `textHeight` (int); `displaySeconds`
  (float/int); `fadeOutMs` (int); `resizes` (bool).
- **Notes**: `juce::Timer` + `juce::ComponentAnimator` (or a manual alpha lerp) are strong JUCE fits.
  Message text is per-instance content, only severity-driven look is config.

#### NotificationStackComponent (Unit)
- **Description**: Owns the bottom-right notification area — receives new toast requests, stacks
  active toasts, reflows on dismiss.
- **Input method**: No direct input; a queue/push API (`pushNotification(severity, text)`).
- **Visual feedback**: Multiple toasts stacked bottom-right, reflowing as older ones fade out.
- **Config scope**: `toastSpacing` (int); `maxVisible` (int); `marginRight`, `marginBottom` (int);
  `resizes` (bool).
- **Notes**: Lives at the `PluginEditor` level (one instance, anchored to the window corner), not
  owned by any one panel. Depends on every failure-reporting call site (skin loader, preset loader,
  command parser, element-limit checks) actually calling into it — none exist yet, so this is
  presently a receiver with no confirmed senders.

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
  comment on `minimize()`, and `docs/human-documentation/src/Graphics/Components/PanelComponent.md`).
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
while writing `docs/human-documentation/src/Graphics/`. Unlike §§1–4 above (forward synthesis from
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

**Two further watch-items below, added 2026-07-09/12 out of the `resizes` implementation plan's own
grilling (`docs/plans/2026-07-06_resizes-implementation.md`, Chapter 7) rather than the 2026-07-04
session this section is titled after — the developer asked for both to live here, as future-facing
items, rather than in that plan's own (session-scoped) Known Issues section:**

- **`layoutRow()` has no per-child weighting — every resizable sibling gets an even split.**
  Confirmed unnecessary for the resizes plan's own real row when this was first written
  (`OvertoneComponent`'s `TuningPanelComponent` + `HarmonicEditor` — only one resizable sibling,
  nothing to split unevenly), but the row now (as of a 2026-07-12 follow-up exercising the resize
  system's own behavior) has a *second* resizable sibling: `waveformDisplayPanel`, an outline-only
  dummy placeholder standing in for the eventual real waveform viewer, sitting between
  `TuningPanelComponent` and a new fixed-width dummy `outputSectionPanel`. Both dummies are
  explicitly throwaway visual scaffolding (transparent background, outline-only, no real content)
  — not the real future widgets — but the even-split behavior they exercise is real: today
  `HarmonicEditor` and `waveformDisplayPanel` split whatever's left 50/50, which is almost
  certainly wrong once a real waveform viewer replaces the dummy (it very likely wants a smaller,
  fixed-ish share next to the much larger harmonic editor grid). A proportional per-child weight
  (`layoutRow()` accepting an optional weight per child, defaulting to an even split) is the
  natural shape once that's needed — not designed yet, but no longer purely hypothetical.
- **`PanelConfig` is accumulating per-instance-optional fields that most panel instances don't
  use.** The resizes plan's `fixedWidth`/`fixedHeight` optional fields apply to 2 of the panel
  instances that exist today (`TuningPanel`, and the new dummy `OutputSectionPanel` mentioned
  above); most others still pass `std::nullopt`. Consistent with existing precedent (`resizable`
  itself already ships on every config, and configs deliberately accept per-config duplication
  over a shared base per `docs/conventions.md`), but `floating`, `minimizeDirection`, and the
  modulation-arc overlay's own already-flagged "questionable fit" `resizable` field (§1.8 above)
  are all heading toward the same shape. Worth watching for whether
  `PanelConfig` eventually wants a different pattern (e.g. a small variant/behavior-bundle type)
  rather than an ever-growing flat field list — not blocking anything today.
