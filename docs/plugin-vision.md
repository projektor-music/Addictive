# Addictive — Full Plugin Vision
*Established 2026-07-02 via structured design grilling session*

This document is the canonical reference for all architectural decisions about the Addictive plugin. Future planning sessions should treat decisions marked **LOCKED** as settled. Decisions marked **OPEN** need a dedicated research pass before implementation begins.

---

## 1. Core Identity

**"Design your own sound design."**

Addictive is a PhasePlant-style configurable synthesiser whose primary differentiator is **UX**, not DSP. The goal is a faster path from blank canvas to finished preset than PhasePlant currently allows — through smart defaults, consistent modifier-key conventions, pre-populated starting points, and cherry-picked ergonomics from across the synth world.

The plugin does not aim to out-engineer established DSP teams. It aims to out-design them on workflow.

**Sound customization and granular control are a high development priority** — the workflow goal above is about *reaching* a sound fast, not about limiting how deep a user can go once they're there. `TuningComponent`'s five separate pitch parameters (octave/semitone/cent/coarsePitch/frequencyOffset, rather than one combined detune control) are a concrete existing example of this: granular, layered control is preferred over a simpler unified knob even where it costs more UI surface and implementation complexity. See `docs/plans/2026-07-08_overtone-engine-performance-and-pitch-modulation.md` for where this directly shapes a design decision (live, per-parameter pitch modulation instead of a coarser combined approach).

**LOCKED.** Name: **Addictive**. GUID and internal identifiers: set once, never changed.

---

## 2. Signal Chain — Top-Level Architecture

```
Oscillator Lanes (fixed 8 slots)
        ↓
Mixer Matrix (FM / AM / RM / pass-through + routing)
        ↓
Output Mixer (volume, pan, solo, mute per bus)
        ↓
Effects Patcher (free-routing canvas)
        ↓
DAW output
```

- **Oscillator lanes:** fixed maximum of 8. Lane count and topology are not user-configurable. Each oscillator routes freely to any mixer input; multiple oscillators can sum into one mixer input.
- **Mixer Matrix:** handles both audio-rate inter-oscillator modulation (FM, AM, RM, and other blend modes) and signal routing in one matrix UI. Rows = oscillators, columns = output buses. Each cell has a mode selector + depth control. Exact matrix dimensions (e.g. 8×4) settled by testing.
- **Output Mixer:** simple per-bus strip — volume, pan, solo, mute. Simple intentionally; the effects patcher follows.
- **Effects Patcher:** free-routing internally. Canvas-with-cables UI. Standard seven effects for v1 (reverb, delay, chorus/flanger, distortion/saturation, EQ, compression, filter). Much larger effects library long-term.

---

## 3. Oscillator Types

### Core (v1)
| Type | Status | Notes |
|---|---|---|
| **Overtone** (additive/harmonic) | Exists — `OvertoneGenerator` | Most complex type; already the most developed |
| **Wavetable** | Planned | Factory set (2048 curated wavecycles, existing product) + single-cycle WAV import. Late v1: multi-frame wavetable support (256 frames × 2048 or 4096 samples) with wavetable position parameter |
| **Basic** (analog + noise combined) | Planned | Waveform selector (sine, tri, saw, square + PWM), noise blend, pitch controls, built-in filter (for character), waveshaper |

### Stretch goals
| Type | Notes |
|---|---|
| **Spectral** | TBD |
| **Sampler / Drum sampler** | Possibly combined, possibly separate |
| **Glitch** | Details TBD |

### Shared oscillator elements (all types)
Every oscillator lane exposes two **locked** components shared across type switches:
- **Tuning component** — octave, coarse, fine (existing `TuningComponent`)
- **Output / routing component** — feeds the mixer matrix; visible in the right-side routing strip on the OSC tab

When the user switches an oscillator's type, the tuning and routing state is preserved (locked by default). Type-specific parameters reset to defaults.

### Stereo / mono architecture — **OPEN (needs research)**
Keeping oscillators mono until the output of the mixer matrix would reduce CPU and potentially allow higher voice limits. Stereo field control via panning in the output mixer. Risk: some sound design techniques (per-oscillator stereo spread, stereo wavetable scanning, stereo FM) may be foreclosed. Dedicated research pass required before committing.

---

## 4. Modulation — Two Distinct Systems

### 4.1 Modulation Panel (control-rate)
Sources: AHDSR, LFO, step sequencer, arpeggiator (see §4.1.1).

- **In oscillator / mixer section:** per-voice operation. Each modulation source has a toggle: *per-voice* (each voice runs its own modulation state) vs. *shared* (all voices use one state, unison/mono behaviour).
- **In effects section:** global operation (not per-voice).
- **Future:** possibly audio-rate sources added here later.

#### 4.1.1 Arpeggillator (intentional mix up between arpeggiator & the Oscillator in LFO)
Not a traditional MIDI arpeggiator. Treated as a **semi-intelligent LFO**:
- Triggered either by MIDI note on/off (starts and stops), free running, or synced to DAW
- Internally outputs three modulation signals: **gate** (rhythmic pattern) + **pitch offset** (stepped sequence) + **modulation signal** (traditional drawable LFO)
- All three signals are freely assignable like any other modulation sources
- A **quick-action shortcut** pre-wires them to master amplitude and master pitch for the classic arp feel or to the equivalent parameters of any of the active oscillators
- Real MIDI arpeggiator (retriggers note events) is a stretch goal with its own separate panel

### 4.2 Mixer Matrix (audio-rate)
Audio-rate inter-oscillator modulation — FM, AM, RM, and other blend modes — handled inside the Mixer Matrix UI (§2). This is a separate domain from the Modulation Panel. The matrix handles both routing and audio-rate modulation in one interface.

---

## 5. Voice Model

- **Dynamic polyphony:** user-selectable 1–32 voices. **LOCKED.**
- **Per-voice vs. shared toggle:** per modulation source, not global.
- **MPE:** planned as a future layer on top of the polyphony system, not v1.

---

## 6. Interface Layout

```
┌────────────────────────────────────────────────────────────────┐
│  Global Header: [Preset Browser]  [OSC | Mixer | FX | Mod Matrix]  [future: menu, docs]  │
├────────────────────────────────────────────────────────────────┤
│                                                                │
│                    Tab content (~2/3 height)                   │
│                                                                │
├────────────────────────────────────────────────────────────────┤
│         Modulator Panel — persistent (~1/3 height)             │
│              (+ optional built-in keyboard strip)              │
└────────────────────────────────────────────────────────────────┘
```

**Base size: 1300 × 700. Freely resizable.** Aspect-ratio locking considered fallback if free resize creates layout problems; the `resizes` flag system is the preferred solution.

### 6.1 OSC Tab
- One oscillator fills most of the screen at a time
- **Right strip:** routing visualisation showing which mixer inputs the oscillator feeds — **interactive** (reassignable from the strip, multi-destination allowed), not read-only
- **Vertical scrolling** to move between oscillators
- **"+" slot** at the bottom of the scroll list — clicking opens an inline type picker (Overtone / Wavetable / Basic); after picking, the new lane is added with locked defaults for tuning and routing
- **Smart default on launch / init preset:** one OvertoneGenerator pre-wired to mixer input 1

### 6.2 Mixer Tab
Two sections stacked vertically:
- **Top:** FM/AM/RM routing matrix (see §2)
- **Bottom:** Output Mixer (volume, pan, solo, mute per bus)

### 6.3 Effects Tab (Patcher)
- Canvas-with-cables UI
- **Adding nodes:** right-click canvas → context menu with search filter; dedicated "+" button for keyboard access
- **Connections:** drag from output port to input port; drag cable end off port to delete
- **Audio In / Audio Out nodes:** always present and anchored visibly — important for keyboard navigation
- **Keyboard design principle:** every node must always be keyboard-targetable; zooming may be needed for complex patches; cable routing must handle zoom correctly
- **Effect nodes:** standard panel format (header + preset browser + key parameters on face + small effect-specific visual analyzer). Expand to a larger window when full parameter set is needed.
- **OPEN:** Detailed patcher design needs additional design passes before the architecture is locked.

### 6.4 Mod Matrix Tab
Serum-style modulation assignment matrix with **vertical modulation strips** (not horizontal) — modulation signal direction reads intuitively as up/down, real-time metering visible. Direct assignment and depth editing from this view.

### 6.5 Modulator Panel (persistent, lower third)
- Square card representations of each modulator
- Key parameters visible on the card face
- **Global ADSR card:** visually anchored, always present, no header, not reorderable — the pre-wired default
- **Other modulator cards:** panels with headers, reorderable by drag
- **Drag & drop assignment:** drag a modulator card onto any parameter control to assign modulation
- **Horizontal scroll** when the panel is full
- **Maximum:** 32 modulators
- **Overflow:** clicking a card when full parameter set is needed opens a secondary floating window

### 6.6 Modulation display on parameter controls
- Each parameter control shows **one modulation arc at a time** (the last-touched modulator)
- **Global modulation focus state:** one active modulator drives which arc all controls display
- Active modulator card highlighted to show the connection visually
- **Editing popup** on click: mod depth as %, mod depth in parameter-native units (e.g. semitones for pitch), start point, end point

### 6.7 Built-in Keyboard Strip (optional, below modulator panel)
- Note input with velocity from mouse Y position, aftertouch from hold + drag
- Scale highlight (keys outside selected scale dimmed)
- Adjacent control strip: pitch wheel (configurable range, standard MIDI pitch bend, default ±2 semitones), mod wheel (CC1 by default), glide, portamento, mono toggle, voice count, other global params
- Both wheels automatable and MIDI-assignable; standard MIDI defaults applied out of the box
- Chord feature lives in the arpeggiator, not the keyboard
- **OPEN:** full research pass on keyboard + wheel behaviour in other plugins before finalising

---

## 7. Preset System

### Scope rule
A component preset saves exactly what its own UI and audio code owns — nothing that crosses a boundary. Modulation assignments and mixer routing are relational and belong to the global scope only.

This rule applies universally: oscillator presets, effect presets, and modulator presets all follow it.

### Global preset
Saves the full plugin state: all lanes, mixer routing, effects patch, modulation assignments. Lives in the global header preset browser.

### Component presets
Accessible from the header preset browser of each individual component (oscillator, effect, modulator). Portable — loading an oscillator preset into any lane works without broken references.

### Randomization (OPEN — captured 2026-07-04, needs a full design pass)
A randomize button is already planned per-header (`TODO.txt`), alongside the preset browser and manual buttons, but the actual randomization behavior was never designed beyond "there should be a button." Captured here so the idea isn't lost before that design pass happens:

- **Intelligent, mode-based randomization per component**, not a single flat "randomize everything" action. Candidate modes for a typical component: a blank randomize-all-parameters (respecting per-parameter locks that prevent specific parameters from being touched), and loading a random existing preset for that component.
- **Locks**: some parameters should be lockable against randomization, so a user can randomize "around" values they've deliberately set.
- **Component-specific randomization vocab for structurally different components.** A global modulator header, for example, needs richer modes than a simple oscillator: e.g. "replace all modulators randomly but keep assignments," "randomly reassign modulators (keep the modulators, shuffle what they're assigned to)," "randomize both modulators and assignments," "load random presets for all modulators," and "randomize all parameters (except locked)." The exact mode set is a candidate list, not a locked decision.
- **Possible tie-in to parameter randomization "reach"**: a randomize-all-parameters mode may need a way to bound how far a randomization nudges each value from its current position, rather than always drawing from the full range — mechanism TBD.
- **OPEN:** this needs its own full design pass (mode list per component type, UI for locks, how "nudge distance" would work if built) before any implementation. Not scheduled against the dev priority stack below yet.

---

## 8. Serialization

- **Presets:** JUCE's standard XML serialization, not JSON — decided during the testing-system
  grilling session (`docs/plans/2026-07-04_testing-system.md` §2) once `getStateInformation`/
  `setStateInformation`'s natural, already-idiomatic mechanism (`apvts.copyState()`/`replaceState()`
  via `copyXmlToBinary`/`getXmlFromBinary`) turned out to be a better fit than inventing a JSON
  round-trip. Two container flavors of the same underlying data: **packed binary XML** for real
  user-facing persistence (DAW session save/reload, and eventual factory/user-saved presets — opaque
  is fine, nobody hand-edits these) and **plain-text XML** for test fixtures specifically (needs to
  stay human-readable/git-diffable for a developer authoring test cases by hand — the same reasoning
  that originally motivated JSON here, just realized through XML instead).
- **Release:** presets already use the binary-flavored path above at dev time; no format switch
  needed at release the way a separate dev/release split would imply.
- **Test files:** the *test-case* JSON (`{tests: [...]}` — see §11) stays JSON; only the *preset*
  each test case references is XML (see above).
- **Skin files:** JSON (same format, same validator)
- **Command syntax** (see §10): dot-path config edits produce the same JSON a skin file would contain

**Resolved (2026-07-05):** skins/commands staying JSON while presets use XML is fine as two separate,
deliberate answers, not an inconsistency to reconcile — §9/§10 don't need changes. If a JSON-based
preset format is ever wanted later after all (e.g. to unify with the skin/command surface), the
`PresetSerializer` (`docs/plans/2026-07-04_testing-system.md` §2) already exists specifically to
encapsulate the format behind its own interface — adding a third read/write pair alongside the
packed-binary and plain-XML ones is additive, not a rearchitecture.

---

## 9. Skin / Config System

- Skins expose the **full config surface** — not just colors, but all config fields (sizes, padding, fonts, layout flags, icon sets)
- The skin file format and the command system (§10) expose the **same surface** — authoring a skin manually produces the same result as typing commands live
- A **shared validator** catches obviously broken values (negative sizes, missing required keys) and is applied to both skin file loading and command parsing. Reference: a Python validation project from the developer's workplace.
- **High contrast mode** = a hardcoded skin loaded via the standard skin load function — not a separate system

---

## 10. Command System (Logging Window)

The logging window includes a text input for commands. Syntax:

```
# Config edits
config.HeaderConfig.backgroundColor = #1A1A2E
config.get HeaderConfig.backgroundColor
repaint

# Skin management
skin.load "dark.json"
skin.save "dark.json"
skin.reload

# Test runner
test.play   "tests/overtone_c4_2sec.json"
test.render "tests/overtone_c4_2sec.json" (renders to hard coded folder, in the same folder that stores factory presets & skins, probably in documents folder)
```

**Implementation note:** `ConfigFactory` currently vends configs by enum key, not string name. A string→config name registry needs to be added to `ConfigFactory` to support the command parser.

---

## 11. Null Testing System

Separate binary from the plugin. Batch automated — runs all tests in sequence without manual intervention.

**Test case format (JSON) — updated per the testing-system grilling session
(`docs/plans/2026-07-04_testing-system.md` §5), see that plan for the full rationale:**
```json
{
  "tests": [
    {
      "name": "C4 sustain, default oversampling",
      "preset": "tests/presets/init_overtone.xml",
      "settings": "tests/settings/default.json",
      "note": 60,
      "duration": 2.0,
      "diffWindowSize": "auto",
      "baseline": "tests/audio/baselines/C4_2sec.wav"
    }
  ]
}
```

Each test now references a **plain-text XML preset** (not JSON — see §8) and a separate **JSON
user-settings file** (oversampling factor and similar user-scoped, non-preset state), rather than
one shared top-level `"preset"` field for the whole file. This also enables an `--all` bulk mode
that matrix-expands every preset against every settings file, beyond hand-authored explicit cases.

Implementation language: C++, as part of the shared `Addictive_Tests.exe` console app (see the
testing-system plan) — not a separate Python-only tool.

---

## 12. Parameter Pre-allocation Strategy

**Problem:** dynamic signal chains can't expose parameters to the DAW because the host needs parameter counts at plugin instantiation.

**Solution:** pre-allocate all parameters at launch based on fixed maximums.
- Oscillators: **8 slots** × (all parameter types for each oscillator type)
- Modulators: **32 slots** × (all parameter types for each modulator type)
- Effects: **64 slots** × (all parameter types for each effect type)

All limits are driven by **single constants** defined in one place (`Constants.h`). Changing a constant propagates everywhere; nothing is hardcoded in multiple spots.

Inactive slots register parameters with the DAW but hide them from automation views until populated. (this last bit needs to be checked, I believe the parameter just registers once and is always visible to the DAW)

**OPEN (research required before building):**
1. DAW parameter count limits — verify that major DAWs (Ableton, Logic, Cubase) can handle the resulting parameter count
2. Per-slot parameter naming convention — stable unique names like `OSC1_Overtone_Harmonic3_Volume` need to be designed once and frozen
3. Verify `ParameterRegistry` can scale to this model before building the full skeleton

---

## 13. Oversampling

Per-element-type, user-selectable (1× / 2× / 4× / 8×/ 16x):
- Each **oscillator type** that generates aliasing-prone waveforms (Basic, Wavetable) has its own oversampling setting
- Each **effect type** that generates aliasing (distortion, saturation, waveshaper) has its own oversampling setting
- **Overtone** is exempt — additive synthesis computes partials directly, no aliasing

---

## 14. Accessibility

| Feature | Approach |
|---|---|
| High contrast | Hardcoded skin loaded via the standard `skin.load` function |
| Keyboard navigation | All parameter controls and panels keyboard-targetable; patcher keyboard routing is a far-future experiment |
| Screen reader / readback | JUCE built-in accessibility API, used directly |

**Design principle for the patcher:** every input & output node must always be visible & keyboard-targetable regardless of zoom level. This constrains the patcher layout and cable routing design.

---

## 15. Technical Constraints

- **Platform:** VST3 only during active development. Cross-platform code from day one — no Windows API calls; use JUCE cross-platform alternatives for all file I/O, dialogs, etc.
- **Open source:** GPL v3, triggered when the null testing system is in place and the main vision is settled
- **MIDI learn:** planned, deferred until the parameter registry is stable. DAW automation sufficient for v1.
- **Window size:** 1300 × 700, freely resizable
- **Serialization boundary:** one dedicated component owns the format; swapping JSON → binary is internal to that component (needs more clarification/research if best option, IDK what this means)

---

## 16. Development Priority Stack

| Priority | System | Unblocks |
|---|---|---|
| 1 | **Logging + command window** | UI testing, live config editing, DAW debugging |
| 2 | **Preset serialization component** | Null testing, preset browser, audio processing testing |
| 3 | **Null testing system** | DSP regression testing, documentation videos |
| 4 | **Configurable constants** | Dev convenience |
| 5 | **`resizes` + `floating` implementation** | Stable layout at scale; do while component count is still low |

---

## 17. Open Questions (dedicated research sessions needed)

| Topic | Why it matters |
|---|---|
| Stereo/mono oscillator architecture | Foreclosing stereo sound design techniques vs. CPU gains |
| DAW parameter count limits | Validates the pre-allocation strategy |
| Per-slot parameter naming convention | Must be frozen before any automation is wired |
| Effects patcher detailed design | Canvas behaviour, zoom handling, cable routing at scale |
| Built-in keyboard + wheel behaviour | Research other plugins before finalising interaction model |
| Real MIDI arpeggiator | Stretch goal — needs separate design if added |
| Global key/scale concept | Needed independently by the built-in keyboard strip's out-of-scale dimming (§6.7) and the Random Pitcher modulator's scale lock (`TODO.txt`) — currently no shared source of truth for "the current musical scale/key" is described anywhere. Surfaced 2026-07-04 while distributing a granular interface-component inventory across this doc, the future-architecture overview, and the active `StateColorConfig` plan — two independent consumers needing the same data is the signal this belongs here as a named concept, not duplicated per-widget. |

---

## 18. Demo Scope

To prove out the architecture and reach a testable baseline, a demo milestone should target:

1. **Global header** with tab switcher and placeholder preset browser
2. **OSC tab** with one OvertoneGenerator lane, routing strip, and "+" slot (type picker stubbed)
3. **Logging + command window** with config dot-path editing and `repaint`
4. **Preset serialization** — save and load a full plugin state as JSON
5. **Null testing binary** — batch runner against at least two test cases for the OvertoneGenerator

This demo establishes the config system, the serialization format, the command interface, and the first regression test baseline — all before any additional oscillator types are built.
