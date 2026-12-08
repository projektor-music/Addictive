# Addictive — Full Plugin Vision
*Established 2026-07-02 via structured design grilling session*

This document is the canonical reference for all architectural decisions about the Addictive plugin. Future planning sessions should treat decisions marked **LOCKED** as settled — settled to build against, but not immune to revision if user testing shows a pattern to be ineffective; empirical user testing outranks a priori design commitment (§1). Decisions marked **OPEN** need a dedicated research pass before implementation begins.

---

## Index

*Chapter map — jump to any section. Per-chapter reasoning is recorded inline; decisions marked **LOCKED** in a chapter are settled to build against (§1's empirical-testing caveat still applies).*

| § | Chapter |
|---|---|
| 1 | Core Identity |
| 2 | Roadmap (milestone staging) |
| 3 | Signal Chain — Top-Level Architecture |
| 4 | Interface Layout |
| 5 | Oscillator Types |
| 6 | Modulation — Two Distinct Systems |
| 7 | Voice Model |
| 8 | Global Scale System |
| 9 | Manual System |
| 10 | Accessibility |
| 11 | Preset System |
| 12 | Serialization |
| 13 | Skin / Config System |
| 14 | Command System (Logging Window) |
| 15 | Null Testing System |
| 16 | Parameter Pre-allocation Strategy |
| 17 | Section Separability |
| 18 | Oversampling |
| 19 | Technical Constraints |
| 20 | Development Priority Stack |
| 21 | Demo Scope |
| 22 | Backlog & Staging |
| 23 | Open Questions |

---

## 1. Core Identity

**"Design your own sound design."**

Addictive is a configurable synthesiser whose primary differentiator is **UX**, not DSP. The goal is the fastest possible path from blank canvas to finished preset — through smart defaults, consistent modifier-key conventions, pre-populated starting points, and cherry-picked ergonomics from across the synth world.

The plugin does not aim to out-engineer established DSP teams. It aims to out-design them on workflow.

**Why UX is the bet, not DSP.** The differentiator that matters is **how fast the interface lets a user shape the sound they're imagining into something half-decent** — the *feeling of control* comes from that speed, not from how many parameters sit on screen. It is the axis a solo developer with deep *producer* domain knowledge can win on, where out-engineering an established DSP team is neither realistic nor the point. So the DSP is deliberately **"good enough," not best-in-class** — no reference-grade reverb, no FabFilter-depth EQ or compressor — because engine depth is explicitly not where the value lives. The value is workflow.

**Sound customization and granular control are a high development priority** — the workflow goal above is about *reaching* a sound fast, not about limiting how deep a user can go once they're there. `TuningComponent`'s five separate pitch parameters (octave/semitone/cent/coarsePitch/frequencyOffset, rather than one combined detune control) are a concrete existing example of this: granular, layered control is preferred over a simpler unified knob even where it costs more UI surface and implementation complexity. The now-shipped **live, per-parameter pitch modulation** in the Overtone engine — each of those pitch parameters independently modulatable at audio rate, rather than a coarser combined-detune approach — is where this principle directly shaped a concrete DSP decision.

**Depth is not removed, it is layered by access-cost.** A fast path and deep control coexist because an element's *placement* is weighed against **how often it is used × the expertise needed to use it well × how long it takes to reach** — frequent, low-expertise controls sit in the fast path; rare, expert controls are tucked deeper. The five pitch params and per-parameter modulation above are exactly this **reachable hidden depth**: available to whoever digs for it, never in the beginner's way. *These are factors to weigh, not a formula* — real placement is case-by-case design judgment validated by **a large amount of user testing** (a first-class commitment, later dovetailing with the manual system's harvest of real sound-design use-cases, §21 MAN14); there is deliberately no single rule that outputs where a control goes.

**Every tier of user must be able to be effective** — a beginner never overwhelmed, an expert never limited. The mid-tier is unified by **"batch operations"**: randomization, presets (both §11), the global-scale broadcast (§8), and future kin — accelerators that set up or transform many things at once, the systems an intermediate user gets good at. *Soft pattern, not a guideline:* this loosely echoes the manual's three tiers (§21) — the visible interface + basic shortcuts (copy/paste/undo) ≈ Beginner; menus, complex effect modes/toggles, and the batch-op systems ≈ Intermediate; the console/command system (§14), the configurable-constants system (§16), and config-driven interface editing (§13) ≈ Expert. But the tiers describe *users*, not *locations*: a visible control a beginner underuses, an expert-only menu item, or a beginner comfortable enough to jump straight to the command window all break any hard map. Hence non-binding — intelligent design plus user testing, never a tier-to-location rule.

**Accessibility is the same axis as workflow, not a separate compliance track.** Because the interface renders through a config/skin surface and is fully keyboard-targetable, access features fall out of the *same* design that makes the plugin fast and flexible — and each **doubles as a workflow win**: high-contrast is just a skin (the very surface an expert uses to re-theme, §13); full keyboard navigation serves a screen-reader user and a mouse-avoiding power user alike (§10); and the plugin actively seeks more such dual-purpose optimizations. This is the "every tier effective" principle extended from *expertise* to *ability*. Mechanics live in §10.

**Adopt the industry-standard common language where it exists.** Where synths share an established convention — mono/legato/glide behavior, chord-capable defaults, standard MIDI mappings, common modifier keys — Addictive **follows it rather than reinventing**, acknowledging the vocabulary producers already know. This is the operational form of "cherry-picked ergonomics from across the synth world" above: it lowers the learning curve (every-tier-effective) and spends the plugin's originality budget on *workflow*, not on making users relearn basics they already own.

**User testing is the ultimate arbiter — even over this document.** A large amount of user testing is a first-class commitment, not a finishing polish; where empirical evidence and a priori design disagree, the evidence wins, and no decision is too established to revisit. It is *why* placement is factors-not-a-formula (above), why several decisions defer their final form to testing, and how this doc's **LOCKED** markers should be read: settled to build against, revisable by evidence.

**Development methodology — vision-first, deep-technical-decisions-later, with the demo as the checkpoint.** The developer works from the plugin *vision* outward and settles the deep technical/architectural decisions as development reaches them — self-described "a bit of a go & fix later guy," deliberately *not* producing a full technical design up front, and "slowly closing the gap between my vision for the plugin & the deep technical decisions that need to be made." This is the single fact that most explains *why* many current architectural choices look the way they do: they were pattern-matched to what already existed (the singleton managers, the config-factory shape, the inheritance model) rather than weighed against alternatives at the time. Each such choice is therefore held **provisional-pending-demo, not asserted-final** — **the finished demo is the designated checkpoint** to evaluate which systems actually work and how much must be adapted ("it might happen to the `ConfigFactory` being a singleton, or the inheritance-vs-composition, or whatever else"). This coexists with, not contradicts, choosing the more extensible option *within* a given decision — the decision's *internals* favor growth-room while the decision *itself* stays open to demo-time revision. (Recorded so a future session reads a stated rationale-with-a-known-revisit-point, not a false claim of finality.)

**LOCKED.** Name: **Addictive**. GUID and internal identifiers: set once, never changed — a plugin's identity must stay byte-stable so DAW sessions and saved presets re-locate it across every future version (§22 applies this rule *per derived plugin*).

---

## 2. Roadmap (milestone staging)

*Date-less, milestone-based staging of the whole vision — the "where is this going" overview. This is a **summary that links down**: each milestone points to the detailed chapters that own it. Milestone tags are **indicative, not committed** (same caveat as §22) — they get sharpened by future grilling, not treated as a schedule. Three tracks run in parallel:*
- ***Infrastructure track*** *— the dev-tooling/architecture systems of §20's priority stack (logging/command, serialization, null-testing, configurable constants, `resizes`/`floating`). Front-loads because it unblocks everything after it.*
- ***Build-early substrate track (RD4)*** *— per-component substrates that must be **born into every component** rather than retrofitted, because bolting them onto a large component surface later is miserable (the anti-retrofit principle, §10): **accessibility / keyboard-nav (§10)**, the **modulation-target contract (§6/§4)**, and **config-live-edit (§13/§14)**. Conceptually front-loaded like infrastructure, but distinct from both §20's dev tooling and the feature library — these are contracts each new component must honor from birth. This is why the Demo is deliberately **substrate-heavy rather than feature-heavy**: it proves every born-in substrate end-to-end on one generator before the component count grows.*
- ***Feature track*** *— the audible plugin (oscillators, effects, modulators, the signal chain).*

### Demo — prove the architecture end-to-end
The smallest slice that exercises config → serialization → command → regression baseline — *plus each born-in substrate* — before any second oscillator type exists. Full detail in **§21**.
- Global header + tab switcher + placeholder preset browser; OSC tab with **one** OvertoneGenerator lane, routing strip, stubbed "+" type picker; Effects tab with the seven V1 effects; Mod-Matrix tab; Mix tab as a text placeholder; logging + command window; preset serialization; null-testing binary against ≥2 Overtone cases.
- Scoped-down generator: a **single** harmonic-effect insert (not the full five) — see the demo/scope reconciliation flag in **§22.8**.
- **Born-in substrates (RD4):** **keyboard-navigation** (a §10 demo deliverable) and **config-live-edit** are exercised on the demo's one generator, so the very first component is designed against them rather than retrofitted.
- **Modulation slice (RD1/RD5) — no component born modulation-blind.** Two **hardcoded** modulator sources (no device picker / modulator library yet): a simplified **"demo LFO"** built *with* a reduced editor card (so the wide modulator panel §4.5 I9 appears in reduced form, not just the compact bar) + the **protected global anchor AHDSR** amp envelope (§7/RD2). The **real assignment system** ships from the demo — **armed-drag onto a param (§4.5 I1)**, **most params modulatable** (a few opt-outs for deep technical reasons). Demo presentations = compact target bar + armed-drag + on-control arc + the I5 per-parameter popup, plus the **§4.4 Mod-Matrix tab** (pulled into the demo 2026-09-30, see §21 item 10). **Null-testing must support modulation from the demo onward** (demo-LFO phase-deterministic, AHDSR deterministic — see §21). *Rationale:* a flaw in the assign→serialize→null-test path must surface in the demo, not V1.
- **Formats:** VST3 (the built + null-tested target) plus **CLAP early** via `clap-juce-extensions` — CLAP is Windows-buildable, so it establishes the multi-format build path without needing Mac hardware (§19). AU/AAX come later, gated (§19).

### V1 — the first complete, shippable instrument
The full signal chain playable end-to-end with the core feature set locked in this document.
- **Infrastructure (§20):** logging + command window (P1), configurable constants (P4), and the `floating` half of P5 remain; P2 (preset serialization), P3 (null testing), and `resizes` already shipped.
- **Oscillators (§5):** Overtone (with the per-oscillator harmonic-effects chain, §22.8), Wavetable (factory set + single-cycle import; multi-frame support lands late-V1), Basic (analog + noise).
- **Signal chain (§3, §6.2, §4.2):** Mixer Matrix (8×16, FM/PM/AM/RM) + Output Mixer (8 buses).
- **Effects Patcher (§4.3):** the frozen seven — reverb, delay, chorus/flanger, distortion/saturation, EQ, compression, filter. *(Granular delay/filter breakdown in §22.5 still needs reconciling against this seven-effect list.)*
- **Modulation (§6.1, §4.4–§4.6, §22.6):** AHDSR, LFO, Remap; Mod-Matrix tab; persistent Modulator Panel.
- **Cross-cutting locked systems:** Global Scale (12-TET, §8), Manual System (§9), Randomization (§11), voice model 1–32 (§7), preset system + version-gating (§11/§12), per-element oversampling (§18), built-in keyboard strip (§4.7).

### V2 — deeper library, more modulation
Broadens the effect and modulator libraries once the V1 frame is stable. From §22.5/§22.6's V2 tags.
- **Effects:** LFO-shaper, bit-crusher, downsampler, ring-mod, basic spectral effects, glitch effects (buffer shuffler/repeater/pitcher, scale repeater), rhythmic trans-gate, main utilities (volume/pan/width/basic-filter/polarity/sample-delay), stereo-width generators.
- **Modulators:** random-gater (seedable, trigger/gate/S&H), Note-information source.

### post-V1 / later — stretch surface
Larger systems and stretch-goal oscillator/effect/modulator types, deferred until the core proves out. From §5's stretch goals and §22.5/§22.6's post-V1 tags.
- **Oscillators (§5):** Spectral, Sampler / Drum sampler, Glitch.
- **Effects (§22.5):** tape-delay, patcher feedback-loop utilities (unlocks user-drawn cycles, §4.3), complex spectral/glitch, a deep filter module (own naming, deliberately not cloning existing lineups).
- **Modulators (§22.6):** the Arpeggillator multi-output unit (§6.1.1), X/Y pad, math-expression remap, random-signals generator, random-pitcher.
- **Analyzer effects** (audio-consuming, §4.3); **multi-out mode** (separate DAW outs, §4.3); **MPE** (§7); **real MIDI arpeggiator** (§6.1.1); **custom scales / microtonality** + Scala `.scl`/`.kbm` import (§8); **MIDI learn** (§19); **AU format** (§19, gated on Mac testers) and **AAX** (§19, deferred).

### Cross-version architectural principle (not a milestone)
**Section separability (§17)** runs *underneath* the whole roadmap: v1 and the next several stages ship **one** plugin, but no convention may be introduced that makes later carving the Generate / Mix / Effects sections into standalone plugins needlessly hard. "Prepare, don't build." **Cross-module modulation routing is a combined-plugin-only capability (RD3):** a modulation route that crosses the section boundary (e.g. RD2's amp envelope reaching from a Generate-side send to a Mix-side bus) exists only in the main plugin — the direct generalization of FM/PM's severable cross-link (§17 SEP3). Each separated plugin exposes only the modulation targets **within its own module**; a separated Generate plugin keeps a per-voice AHDSR but loses the Mix-side target.

---

## 3. Signal Chain — Top-Level Architecture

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

**Why this shape — freedom is local, structure is global.** The macro-topology is *fixed and staged*: the stage order can't be rewired and the lane count can't be exceeded; freedom is offered only *within* stages (the matrix cells, the effects canvas). Two independent reasons hold this:

- **Staging is craft-alignment, not a beginner concession.** Good sound design *thinks in distinct steps* — shape the oscillator, then route/mix, then process — and compartmentalizing the work into stages makes patches easier to reason about and more effective to build (developer-workflow-validated), for every tier of user. The overwhelm a single all-at-once canvas causes a beginner is a bonus avoided, not the core reason. The signal-chain stages therefore *are* the interface tabs (§4): stage = compartment = tab, the same principle at the architecture and UI levels. The topology is *fixed* partly so the compartments stay predictable — a rewireable macro-order would break "OSC always precedes FX" as a reliable mental model and cost compartmentalization its value. (This principle has a concrete origin — see §5: it was born from abandoning a monolithic, all-on-one-panel additive design.)
- **Boundedness (the fixed 8) is technical, in service of workflow.** The parameter pre-allocation model (§16) needs a fixed anchor to exist at all — that's the *primary* driver. It's worth imposing because of what it buys: the 1:1 tab↔stage mapping becomes an honest *communication device* (the interface visibly shows what's happening to the signal, and signals how automation works and where its limits are), and every parameter being pre-allocated means **automation is always live — no "right-click → enable automation" step**, a real friction removed. *8 is not welded to the param ceiling* — the model only requires *some* fixed maximum; 8 is a taste-chosen, `Constants.h`-driven bound (generous for the target sounds without bloating the matrix), growable across versions behind preset version-gating (§12).

**The per-voice → global boundary is the sum into the Effects Patcher — not the Output Mixer.** Oscillators, Mixer Matrix, *and* Output Mixer are all **per-voice** (the voice system). The Mixer Matrix is per-voice *by necessity*: FM/PM feed back into the oscillators' own phase accumulators, which are per-voice state, so the matrix cannot be lifted out to a global stage. Only after the buses **sum** into the effects patcher are you *"just treating individual audio signals"* — no per-voice state left to preserve — which is exactly what *lets* the back half be free-routing and global (§4.3 voice model). So the front/back asymmetry is not an inconsistency but two different problems: **the front is structured because it is live per-voice state that must stay coherent and automatable; the back is free because it is plain post-mix audio.**

- **Oscillator lanes:** fixed maximum of 8. Lane count and topology are not user-configurable. Each oscillator routes freely to any mixer input; multiple oscillators can sum into one mixer input.
- **Mixer Matrix:** an FL-Sytrus-style grid handling both audio-rate inter-oscillator modulation and osc→bus routing in one surface. **Rows = source oscillators.** **Columns split into two groups:** *oscillator-modulation* destinations (cell = a bipolar depth + an **FM/PM/AM/RM** mode) and *output-bus* destinations (cell = a bipolar level, no mode). Fixed **8 × (8 osc-mod + 8 output) = 8×16** for v1, the output-bus count driven by a single `Constants.h` value. Feedback and self-modulation are allowed, resolved by topological evaluation with a one-sample delay on cycle edges. Full detail in §6.2 / §4.2.
- **Output Mixer:** the voice system's **final** per-bus stage — per-bus volume/pan/solo/mute **plus minimal per-voice processing**. It is *not* a pure level strip: because the oscillator front-end is (currently) mono, per-voice **unison / stereo width** is the concrete candidate to live here, applied before the buses sum into the effects patcher. *Both the mono-oscillator premise and the exact placement of unison are a lean, not settled — they point to §5's still-**OPEN** stereo/mono research item, not resolved here.*
- **Effects Patcher:** free-routing internally. Canvas-with-cables UI. Standard seven effects for v1 (reverb, delay, chorus/flanger, distortion/saturation, EQ, compression, filter). Much larger effects library long-term. **Also the plugin's output/mixdown stage:** it receives the Output Mixer's per-bus outputs (one Audio In effect per bus), routes them through the effect graph, and sums to the single stereo DAW output. Processes the **summed mix globally**, not per-voice (§4.3 voice model, §6.1).

---

## 4. Interface Layout — **LOCKED (I1–I17, 2026-07-22)**
*The remaining §4 sub-sections (4.1/4.2/4.4/4.5/4.6/4.7 — 4.3 was settled earlier) were grilled 2026-07-22 (records I1–I17 in `docs/plans/2026-07-17_codebase-cleanup.md` Chapter 1). Much of the pass was reconciling the layout against already-locked systems (the Mixer Matrix §6.2, the modulation router §6, the §8 scale family), but it also surfaced two NEW plugin-wide features — **modulator type-color identity (I10)** and an **Onboarding system (I16, documented in §10)** — and revised the layout itself: an **always-on keyboard strip (I17)** and a **second compact modulator bar (I1/I2)**.*

```
┌────────────────────────────────────────────────────────────────┐
│ [OSC|Mixer|FX|Mod]         [Undo/Redo] [Preset Browser + Menu] │
├────────────────────────────────────────────────────────────────┤
│                                                                │
│                    Tab content (~2/3 height)                   │
│                                                                │
├────────────────────────────────────────────────────────────────┤
│ Compact modulator bar — title-only cards, always reachable (I2)│
│ Modulator Panel — persistent wide device cards (I9)            │
├────────────────────────────────────────────────────────────────┤
│  Keyboard Strip — always visible, pinned to the bottom (I17)   │
└────────────────────────────────────────────────────────────────┘
```

**Base size: 1300 × 720, freely resizable above that minimum (settled 2026-11-09)** — the reference the tab content is designed against. The always-on keyboard strip (§4.7, revising the earlier "optional strip") is pinned below the modulator panel and **extends the total window height beyond the 1300 × 700 tab reference**, rather than eating into it. Aspect-ratio locking is a considered fallback if free resize creates layout problems; the `resizes` flag system is the preferred solution. The base size was raised to 1300 × 746 on 2026-12-06 so the Mix tab's whole matrix shows, and to 1300 × 754 on 2026-12-07 to fit its 1.5× taller headers (developer).

**Control shape follows the data and the user's existing mental model (plugin-wide input-control principle).** The *type* of control chosen for a parameter is matched to the underlying data and the mental model users already carry for it, not applied uniformly. Concrete examples the developer gave: a **harmonic's volume → a vertical slider**, because that's how additive synths (Vital, Harmor) train users to expect it; an **oscillator's output gain → a rotary knob with a draggable value label just below**. This is why the widget set is split by function (§13 / `conventions.md`'s primary-function-first naming) rather than one configurable mega-control — and it's the reason `Knob`/`Switch` are *deferred, not abandoned* (§5), to be built when a parameter whose mental model wants them arrives (likely the output component first). The specific control-to-parameter mappings are the developer's *current* mental model, not locked choices; the durable part is the principle — control shape is a data-plus-expectation decision, revisited per parameter under the demo-is-the-checkpoint posture (§1).

### 4.1 OSC Tab
- One oscillator fills most of the screen at a time; **vertical scrolling** moves between oscillators.
- **Right routing strip — replaced 2026-10-31 by the editable cable strip in §4.2 "Demo slice"; the rest of this bullet is the superseded I12.** A visual **arrow** runs from the oscillator's output → 90° down → a **labeled channel box** ("Mixer 1") showing which mixer input the oscillator feeds. **Clicking it switches to the Mix tab and briefly (~1 s) glow-highlights that oscillator's matrix row** for wayfinding. Routing is *edited* in the Mixer tab (§4.2/§6.2), not here — the strip's v1 job is orientation, so the single source of routing truth stays the matrix, avoiding two editors of the same state. *Why not editable in v1:* an interactive strip that pre-sums signals before use as an FM/PM/AM/RM source is a tentative **V3+** idea (may drop), not worth the second-editor complexity now.
- **"+" slot** at the bottom of the scroll list — clicking opens an inline type picker (Overtone / Wavetable / Basic); after picking, the new lane is added with locked defaults for tuning and routing.
- **Oscillator count = one `Constants.h` value (I13).** The lane cap equals the Mixer Matrix source-row count — a **single constant** (8 for v1), driving both surfaces so they can never disagree, with constant-driven UI that rebuilds when it changes (the same pattern as §6.2 M6's bus constant; the constant itself lives alongside M6's in §16).
- **Smart default on launch / init preset:** one OvertoneGenerator pre-wired to mixer input 1.

### 4.2 Mixer Tab
Two sections stacked vertically:
- **Top:** the **Mixer Matrix** (§6.2) — the 8×16 Sytrus-style grid of osc→osc FM/PM/AM/RM modulation and osc→bus routing.
- **Bottom — Output Mixer (I14):** a **standard console strip** per bus, **8 buses** driven by the single `Constants.h` bus value (§6.2 M6). Each bus feeds one **Audio In effect** in the Effects Patcher (§4.3), where the buses are ultimately summed to the single stereo DAW output. Flow: matrix output cells → per-bus sum → strip → the bus's Audio In effect.
  - **Binding:** per-bus **volume + pan are APVTS params (automatable + modulatable)**; per-bus **mute + solo are modulatable-only domain state** (the automatable-vs-modulatable-only tier split, glossary "parameter tiers").
  - **Solo is additive/standard** (multiple buses can be soloed at once) — **deliberately unlike the Effects Patcher's exclusive single-cable solo (§4.3)**: a mixer strip is the familiar console idiom where additive solo is expected, whereas the patcher's per-cable solo is a routing gesture.

**No beginner "main filter" module (I15).** The mixer strip carries **no** dedicated filter/waveshaper — dropped, because the patcher already processes each bus through its Audio In effect, so a second fixed filter stage would duplicate that. Familiarity is instead handled by content: the **default patch ships a pre-placed filter + minimal effect chain** already wired in the patcher (familiar-by-default on the surface, fully modular underneath — the §1 "modular but not intimidating" stance). Whether first-run starts from that minimal chain or a pure init is an **onboarding option (I16, §10)**.

### Demo slice: multiple generators and the mixer — grilled 2026-10-31

**Scope**
- The demo gets the whole 8×16 matrix and the 8 mixer strips, built with routing and AM/RM first and FM/PM with their new kernel as the last plans; *rejected:* FM/PM from the first plan, a matrix without FM/PM, and an Output Mixer alone.
- The §5 stereo research ran first and settled mono generators with stereo from the output cell; *rejected:* deciding that inside this grill without the research.

**Generators**
- '+' at the end of the list opens the inline picker holding Overtone alone, so later types slot in.
- A generator's header menu removes it after the dimmed confirm, dropping its assignments and its cables, and the last generator cannot be removed.
- A generator keeps its slot number, a new one takes the lowest free slot, and the demo has no reordering.
- All generators share one voice allocator, so voice N of every generator is the same note and per-voice modulators and the per-voice matrix line up.
- The anchor amp envelope applies to every generator by default, and each output module gets an Amp Env toggle so a modulator can be taken off it and shaped by an added envelope; *rejected:* no way out, closing the VCA seam now, and one protected envelope per generator.
- A note still ends when the anchor's release ends.

**Cable strip on the OSC tab**
- From left to right: generators each with an output node (scroll), cables (bridge the gap), slots M1 to M8 (no scroll), then the scroll bar.
- The eight slots stay put while the generators scroll, and only the cables redraw to stay attached; the scroll bar stays at the far right, leaving a small non-scrolling gap between it and the generators.
- Slots are spaced apart vertically and look like the Effects tab's Audio Out with its connection dots, narrower because the label is short.
- Generators get narrower if the strip needs the room.
- Cables work like the Effects tab's and are drawn and removed with the same gestures; the developer wants routing the user can choose, rather than the navigational strip of I12.
- Generator N cables into slot MN by default, and the user can rewire it, for example every generator into M1.
- An output node can carry several cables, each at unity with no gain, mute or solo, because levels live in the output module and the matrix; an uncabled generator is silent.
- Clicking a slot still switches to the Mix tab and glows its matrix row, the part of I12 that stands.

**Matrix**
- Rows are the eight fixed slots M1 to M8, the inputs; columns are the outputs, so the matrix reads horizontally as one 8×16 grid with a slight colour difference between its two halves.
- The first eight columns modulate between slots, so a source is the sum of whatever is cabled to its slot and a destination reaches every generator cabled to its slot.
- A modulation cell holds a mode dropdown and an amount; FM and PM move each partial by its own ratio, the same time-shift rule `OvertoneEngine::rotatedPhaseCycles` states.
- A full PM cell is 20 radians and a full FM cell deviates by four fundamentals, because 5 radians at 100% sounded like half of Serum 2's range and the developer wants large ranges (2026-11-09); *rejected:* 2x to match Serum 2, 8x, and a ±400% amount on the old scale.
- *Revised 2026-12-07:* a full PM cell is Serum 2's measured 16π radians and a full FM cell deviates by 16π fundamentals, the same index for a modulator at the note's pitch, because at 20 radians and four fundamentals a sine modulating a saw changed nothing below 80 % and was not the range other synths have (developer).
- Self-modulation stays feedback through a one-sample delay with the DX7 two-sample average (M4), so a sine modulating itself sounds unlike a second identical sine modulating it.
- PM and FM reach their full depth on the fourth power of the amount, the curve Serum 2's PD was measured to use at C0 (2026-12-05); *rejected:* Vital's square curve at 20 radians, Vital's square curve at its own 38 radians, and the linear scale.
- *Revised 2026-12-07:* PM and FM reach their full depth on the square of the amount, because on a saw the quartic left the sound nearly unchanged below 64 % and too little of the knob above it (developer); *rejected:* the cubic curve.
- A self cell reaches 1.2π radians on the square of the amount, as Serum 2's PD (Self) was measured to (2026-12-05).
- A self cell offers PM, AM and RM but not FM, because FM feeding itself stalls into DC, and an older patch's diagonal FM runs as PM (2026-12-05); *rejected:* FM on the diagonal acting as PM feedback, and true FM capped below one fundamental.
- The second eight columns feed the eight mixer channels, and every slot feeds channel 1 by default.
- An output cell shows a bipolar level and a unison count from 1 to 16 (raised from 8 on 2026-11-09), default 1, and clicking it opens a popup for detune, spacing, blend, spread and style; *rejected:* no level, unison on the strip, and a taller scrolling matrix.
- Unison copies render per cell, so each copy re-renders every generator on that slot.
- The matrix is one card headed Modulation and Unison/Output with a divider and an arrow per row, its divider lining up with a widened gap between the channel strips, which cast the card shadow (developer, 2026-12-06).
- Unison has two styles per cell, Standard by default and Tight for the original sound, because the developer liked the original but wanted the default to sound like Serum 2 and Vital (2026-12-05).
- Standard pans neighbouring copies hard to opposite sides at Spread 100, as Serum 2 and Vital were measured to (2026-12-05), and Tight pans flat left to sharp right on the balance law, restored 2026-12-06 because the developer heard the new Tight as essentially identical to Standard.
- Standard's Blend runs as in Serum 2 and Vital, 0 the middle copy or pair alone and 100 every copy equal, default 80, and Tight's runs its original way, 0 every copy equal and 100 the outermost copies silent (restored 2026-12-06); *rejected:* resetting Blend to 0 when switching to Tight.
- Detune is a percentage of a per-cell Range of 1 to 48 semitones, default 1, on a square-law control as Serum 2 and Vital use (developer, 2026-12-06); *rejected:* detune in cents and a dropdown of fixed ranges.
- Neither Serum 2 nor Vital normalizes level for more notes, and of the two only Vital holds unison level constant as ours does, so no normalization option is added (developer, 2026-12-06); *rejected:* a Normalize toggle in the unison popup.
- Spacing offers Linear, Exponential, Inv. Exponential and Random, from Serum 2's detune modes, because the developer wanted them (2026-12-05); *rejected:* Vital's power curve alone, and Serum 2's even spacing alone.
- At Randomize 0 every unison copy starts in phase, because the developer expects a retrigger there, and above it each copy rolls its own phase (2026-12-05).

**Mixer strips and the patcher**
- A strip holds volume, pan, width, mute, solo and a level meter; I15 stands, with no EQ or filter, and volume, pan and width are automatable.
- Each mixer channel feeds its own Audio In, and all eight Audio Ins are always on the canvas with only the first cabled; *rejected:* showing them on first use, raising Audio Out's cable cap, and a hidden summed path.
- `Constants::outputBusCount` becomes 8.

### 4.3 Effects Tab (Patcher) — **LOCKED**
*Structural design settled 2026-07-17/18 via grilling. The full branch-by-branch record (22 branches) lives in `docs/plans/2026-07-17_codebase-cleanup.md` Chapter 1; this section is the canonical summary.*

A free-routing canvas where **Effects** (boxes) are wired together with **cables**. It is also the plugin's **final output stage**: it receives the Output Mixer's buses, routes them through the effect graph, and sums down to the single stereo DAW output (§3).

**Terminology (frozen — also in `docs/glossary.md`):**
- **Effect** — the device/box placed on the canvas.
- **Node** — a single input or output attachment point on an effect's edge (what a cable connects to). Nodes carry built-in per-cable functionality (gain/mute/solo, below). An effect declares its own nodes; users never add/remove them.
- **Visualizer** — a *parameter-driven* diagram on an effect's face showing its inner workings (no audio input).
- **Analyzer** — a dedicated *audio-consuming* effect (spectrum/scope/etc.), distinct from a Visualizer.

#### Topology & channels
- **DAG only for v1.** User-drawn feedback/cycles deferred post-v1. *Why:* audio feedback needs explicit delay/latency handling the graph-reconciliation path isn't ready for, so it's deferred rather than half-built (contrast the Mixer Matrix §6.2, which *does* allow cycles because its z⁻¹-on-cycle-edge model is scoped to fixed osc→osc links, not an open user-drawn canvas).
- **Cables/nodes are stereo by default.** Mono handled via deferred **Split/Merge utility effects**. Every node carries a channel-format tag (v1 always `Stereo`); connection validity checks it.

#### Audio In / Audio Out & the output/mixdown role
- **One Audio In effect per output bus** (count driven by the output-bus constant, not hardcoded), and a **single stereo Audio Out**. Both always present, anchored, visible (keyboard nav).
- The Audio In effects are fed by the Output Mixer's per-bus outputs (§4.2); Audio Out is where the graph sums to the **single stereo DAW output** — the mixdown stage of the whole signal chain (§3).
- Future multi-out mode (Kontakt-style separate DAW outs) deferred post-v1.

#### Connections & per-cable controls
- **Multi-connection:** output nodes fan out to many inputs; input nodes **auto-sum** multiple incoming cables. **Max 8 cables per node** (bounds the pre-allocated per-cable params).
- **Per-cable gain, two-point:** an **output volume** (source-node side) × an **input gain** (dest-node side); total cable gain = product. Edited in the node popup.
- **Auto gain-compensation:** equal-power (−3 dB/doubling), applied at the input node, **default off**, **fixed at cable creation** (not live-toggleable per connection); recomputed across the set of compensated cables at a node; uncompensated cables pass at unity. *Why default-off and fixed-at-creation:* most patches want the raw summed level, not a silent auto-drop on every fan-in; and a live per-cable toggle would make the compensation set recompute unpredictably as the user wires, so it's decided once when the cable is drawn.

#### Effect face, expand & the Visualizer
- **Compact face** = `PanelComponent`/`HeaderComponent`, input nodes on the left, output nodes on the right; **fixed-size**; carries per-effect curated key params + a **Visualizer**. A **header pop-out button** opens the full parameter UI in a **floating window** (reuses the planned `floating` system). One effect, two presentations.
- **Visualizer** — always present, a **parameter-driven** (no audio) diagram of the effect's inner workings (EQ response curve, compressor transfer diagram, distortion ±remap graph, filter response). Standardized *surface* (fixed footprint, config-driven frame) with **bespoke per-effect `paint()` content** (base class e.g. `EffectVisualizerComponent : BaseComponent`, same foundation as `HarmonicEditor`). Where no legible diagram exists (e.g. chorus — honest options are a shifting comb-filter notch response or an LFO/voice-offset view, but hard to read) the window shows a **static image** instead — never empty.
- **OPEN:** utility effects (splitters) and **Analyzer** effects may use a different face layout — no key-params section, content rendered as large as possible. Leaning yes; decide when building.

#### Analyzer effects (audio-consuming)
- Real analytic tools placed inline (spectrum, oscilloscope, goniometer, LUFS). **Slot-free** (utility class — tap/pass-through, don't alter signal). **Post-v1** (v1's seven effects are all processors). Named here so they aren't conflated with the param-driven Visualizer.

#### Canvas navigation & editing
- **Nav:** drag-background pan; **scroll = zoom-to-cursor** (~25–200%) + zoom-to-fit/reset; new effect spawns at click-point (right-click) or centered+focused (`+`/keyboard). Free placement + optional grid snap + optional **auto-tidy** (topological L→R, never automatic).
- **Editing:** copy/paste/cut/delete on standard shortcuts; **Ctrl+click toggles** multi-select; **marquee = Alt-drag** (conventions: Alt = alternate tool; Shift reserved for modulation).

#### Keyboard model (modal)
- *Effect-select mode* — arrows jump between effects spatially.
- *Node-select mode* (dedicated shortcut) — cycles a node's in/out points; the **same shortcut arms a node as cable source** → returns to effect-select with an armed indicator → selecting a **target effect auto-attaches if exactly one valid node**, else one more node-select round on the target. Valid = format match + no cycle. Invalid target → **non-blocking auto-fading text popup** beside it.
- Dedicated keyboard buttons for open-floating-window, add-effect, start-cable (`+` stays a mouse alt).
- Selection **auto-pans/zooms** the canvas to keep the target visible (satisfies §10's "keyboard-targetable regardless of zoom").

#### Node popup (unified surface — mouse-hover *or* node-select)
- Per cable: **volume rotary + mute + solo + delete icon.** Sits on the node's side (inputs left / outputs right); keyboard enters via the arrow toward it, exits via the opposite arrow.

#### Ports
- Each effect **declares its own in/out nodes by functionality**; most are 1-in/1-out. **v1 compressor sidechain input** = the multi-input proof-of-concept. Users never add/remove nodes.

#### Bypass / mute / solo
- **Bypass = per effect** (declared primary in→out). Effects with no clean pass-through instead expose a **dedicated bypass output node** emitting the pure input iff bypass is on (splitter → stereo bypass out; future 8→4 mixer → bypass out).
- **Mute = per cable** (silences it). **Solo = per cable, single-click globally exclusive** (≤1 soloed cable patch-wide; new solo clears old). Visual: greyed muted/silenced cables, highlighted soloed cable.

#### Engine
- Built on **`juce::AudioProcessorGraph`, wrapped behind our own interface** (verified against the vendored `juce_AudioProcessorGraph.h/.cpp`) — gives per-channel routing, auto-summing, and automatic latency compensation forwarded to the host. It carries no gain/mute/solo, so each cable gets a **zero-latency per-cable gain node** whose scalar = `outputVol × inputVol × (muted?0) × (solo?…)`.
- **Our own domain model is authoritative; the graph is a derived render target reconciled from it.** All UI/keyboard queries (Tab order, valid-target/cycle checks, popups) run on our model; serialization saves our model.

#### Parameter binding, automation & modulation tiers
- Each **param-bearing effect claims 1 of 64** pre-allocated slots (§16, frozen naming); **utility effects (incl. Analyzers) are slot-free**; **64 = simultaneous param-bearing-effect cap** (accepted).
- **Automatable + modulatable** (APVTS, the §16 budget): effect params, and — because the max-8-cables-per-node cap makes them bounded/pre-allocatable — **both per-cable input & output gains.**
- **Modulatable-only** (internal domain state, *not* automatable): **bypass, mute, solo.** Booleans need threshold/gate semantics when modulated, and per-cable booleans across ≤8 cables/node would balloon the param budget; macros give indirect automation later. Creative payoff: modulating **solo** (globally exclusive) is a fast "throw the whole signal into just this one effect" gesture. The §6 modulation router must therefore be able to target internal domain state, not only APVTS.

#### Voice model — one global chain on the summed signal
- Unlike the oscillator/mixer sections (per-voice, §6.1), the **effects unit is a single shared instance processing the summed mix**, so its modulation is **global/per-note, not per-voice** (consistent with §6.1's "in effects section: global"). Overlapping notes share one effects chain and one set of modulation states.
- **Accepted consequence:** a newly-triggered note's attack-driven modulation (e.g. boosting distortion drive) also colors a previous note's still-sounding tail. The deliberate trade-off for not instantiating a whole effects chain per voice.

#### Modulation assignment on the canvas
- Inherits §4.5/§4.6 wholesale — any modulatable target (compact-face key param, expanded-window param, per-cable gain, bypass/mute/solo) is a standard modulation target; the patcher invents no bespoke paradigm.
- **Assignment gesture — SETTLED (§4.5 I1, was OPEN):** the plugin-wide gesture is now the **arm-a-modulator-then-drag-on-a-param** model (or drag a compact card onto the param). The two canvas-specific wrinkles remain in force: a low-zoom drop **auto-zooms/focuses** first, then you pick a param; dragging **pins a transient node/cable popup open** so its per-cable controls become droppable targets.

#### Adding effects
- **Right-click canvas → context menu** (spawn at click-point); **dedicated add-effect keyboard button** (spawn centered+focused). v1 ships a **flat list** (7 effects + utility effects), **no categories/search** — those arrive together when the library grows, built as an extension on the existing `MenuDropdownComponent` family (drop-in `MenuFolderComponent` + search field, shared with the preset-folder menu). Audio In/Out are not in the menu (auto-present).

#### Serialization & presets
- Three state layers — automatable params (APVTS), internal domain state (topology, cables + mute/solo/comp/bypass, slot→effect mapping), canvas layout (positions, pan/zoom) — all serialize into **one tree**: params via APVTS, the rest as an `<EffectsPatch>` child `ValueTree` under `apvts.state`. The existing `PresetSerializer` (§12) extends for free. On load: rebuild the authoritative domain model, then reconcile the graph from it.
- **Whole-patch preset scope exists** — a tab-level "effects preset" replacing the entire effects system at once (nesting: **global ⊃ whole-patch ⊃ per-effect**). Obeys §11 scope rule: saves effects + params + cables + layout, but **not** modulation assignments or mixer routing (relational/global). On load the domain model **re-allocates free slots** (no absolute-slot assumptions) and drops modulation targeting the loaded effects.
- **Canvas layout, context-split:** node positions always saved; pan/zoom restored *exactly* on global/session reload but **zoom-to-fit** when a portable effects preset is loaded into a live session. Per-effect presets carry no position.

#### Demo slice — **grilled 2026-10-16**
*Where this subsection disagrees with the bullets above, this subsection wins.*

**Patcher scope.**
- The demo builds the full canvas model: domain model + graph reconciliation, DAG cables with two-point gain, node popup, bypass, pan/zoom, right-click add, the keyboard modes, and `<EffectsPatch>` serialization.
- Multi-select ships for moving and deleting: Ctrl+click toggle, Alt-drag marquee, a drag moves the whole selection, Delete removes it — because the developer wants the demo to show the plugin's intelligent editing systems.
- Keyboard multi-select is out, because the keyboard model is already unusual and the developer does not want it more complex.
- Deferred past the demo: copy/paste/cut, grid snap, auto-tidy, auto gain-compensation, the whole-patch effects preset, zoom-to-fit-on-preset-load, and per-effect presets (wait for the overall preset system).
- The output-bus constant is 1 in the demo, so there is a single Audio In carrying the oscillator's output directly; a new patch opens with one Audio In → Audio Out cable.
- The developer designs nothing up front; Claude designs the first look and the developer sends PNGs for changes.

**Parameter allocation — supersedes the 64-slot claimed pool above.**
- Each effect type has an instance cap (8 for now), and each instance owns its own type's named parameters directly (`reverb3_decay`), because the developer wants effects fully automatable rather than generic `fxN_pK` blocks.
- An instance keeps its parameter set for life; deleting reverb 2 frees set 2 for the next reverb added, and nothing shifts to fill gaps, so automation always drives the same device.
- Discrete choices (modes, tonalities, filter types, band types, slopes, time modes) are set-and-forget domain state, neither automatable nor modulatable, because switching them live is "a recipe for strange clicks and edge cases".
- The DAW parameter-count question (§16 OPEN #1) is plan 1 of the effects set: a research plan done by Claude.

**Compact face.** One config-driven size for every effect type: header (name, bypass, pop-out), Visualizer, then the face knobs in a **2×2** grid; everything else lives in a bespoke pop-out window.

**The demo's seven effects.** Effects are real sound-design tools, not cheap ones — a reason the developer rarely uses Phase Plant is that its effects are too simple — though utilities may stay simpler.

| Effect | Modes (domain state) | Params | Face |
|---|---|---|---|
| **Reverb** | Room, Chamber, Hall, Plate, Cathedral, Ambient, Shimmer, Gated, Reverse — each with its own tailored tonality list | 20 | Mix, Decay, Size, Pre-Delay |
| **Delay** | Stereo, Wide, Ping-Pong, Dual, Mid/Side, Diffuse; time modes Milliseconds / Synced / Samples / Frequency | 14 | Time, Feedback, Mix, High Cut |
| **Distortion** | Tube, Tape, Diode · Overdrive, Distortion, Fuzz · Soft Clip, Hard Clip · Asymmetric, Rectify · Wavefold, Sine Fold | 11 | Drive, Character, Post High Cut, Mix |
| **EQ** | per band: type, slope, placement, enabled | 26 | Output Gain, Gain Scale (face curve is display-only) |
| **Compressor** | Clean, Glue, FET, Opto; detector Internal / Sidechain / both | 11 | Threshold, Ratio, Attack, Release |
| **Chorus** | Classic, Ensemble, Dimension, Multi (voice count 2–8) | 10 | Rate, Depth, Spread, Mix |
| **Filter** | Low Pass, High Pass, Band Pass, Notch, Peak; 12/24 dB | 8 | Cutoff, Resonance, Drive, Mix |

- **Reverb.**
  - One custom ER + 8-line FDN engine for Room–Ambient; Shimmer adds a pitch shifter in the feedback loop; Gated and Reverse are dense tap networks (flat-then-cut, rise-then-cut).
  - A tonality sets internal colour, the decay curve's shape (e.g. a fast drop to ~50% then a slow tail, against a sustained curve) and the early reflections' delays and tone; it never moves a visible parameter.
  - Tonalities, a starting base the developer will add to: Room — Studio, Wood, Tiled, Living, Booth, Garage; Chamber — Stone, Echo, Velvet, Vintage, Marble; Hall — Concert, Opera, Wooden, Modern, Grand, Arena; Plate — Steel, Gold, Bright, Dark, Vintage; Cathedral — Gothic, Crypt, Basilica, Chapel; Ambient — Cloud, Haze, Ocean, Void, Glacier; Shimmer — Octave, Fifth, Choir, Crystal; Gated — Snap, Punch, Drum, Long; Reverse — Swell, Suck, Ghost, Rise.
  - Parameters: Mix, Pre-Delay (ms), Size, Width, Early/Late Balance; ER Size, ER Diffusion, ER Low Cut, ER High Cut; Decay, Diffusion, Damping, Bass Decay, Mod Rate, Mod Depth, Low Cut, High Cut; Duck Amount, Duck Release; Shimmer Amount (Shimmer only).
  - The Visualizer draws the ER taps followed by the tail's decay curve.
- **Delay.**
  - One effect, not timed + sample delay; the time mode only changes the Time knob's unit.
  - Wide is Stereo with one channel's wet signal polarity-inverted, after EchoBoy Jr, while Stereo leaves the stereo field untouched.
  - Parameters: Time, Time 2, Feedback, Feedback 2 (the second pair active in Dual and Mid/Side), Low Cut, High Cut, Drive (all in the feedback loop), Mod Rate, Mod Depth, Mix, Width, Duck Amount, Duck Release, Diffusion (Diffuse only).
  - The Visualizer is a tap timeline of each repeat's level per channel; Tape mode stays post-V1.
- **Distortion.**
  - Twelve modes in five families: analog, pedal (the three classic pedal categories), clipping, shaping, folding — leaning dirtier than Phase Plant, after Serum's modes; bitcrush stays a V2 effect of its own.
  - Parameters: Drive, Bias, Character (one per-mode secondary), Pre Low Cut, Pre High Cut, Post Low Cut, Post High Cut, Post Tilt, Mix, Output Gain, Auto Gain; the cuts are fixed 12 dB/oct.
  - Oversampled at the distortion type's own factor (§18); the Visualizer is the current transfer curve.
  - Every mode keeps its identity from Drive alone at Character 0 and Bias 0, and Hard Clip's Character is centred, 50 % a pure clip, below a softer knee, above a slight fold (developer, 2026-12-06); Claude designed the per-mode behaviour, *rejected:* tuning against Serum 2 renders.
- **EQ.**
  - Eight bands of Frequency, Gain, Q; types Bell, Low Shelf, High Shelf, Low Cut, High Cut, Notch, Band Pass, Tilt Shelf; cut slopes 6/12/24/36/48; placement Stereo, Left, Right, Mid, Side; globals Output Gain and Gain Scale (0–200%).
  - Band editing lives only in the pop-out: a draggable curve (drag = frequency/gain, wheel = Q, double-click = enable nearest free band, right-click = choices) over an eight-column strip that keeps every band keyboard-reachable.
  - Dynamic EQ and linear phase are not in the demo.
- **Compressor.**
  - Single-band, with downward and upward compression in every mode; multiband becomes its own later effect.
  - Parameters: Threshold, Ratio, Upward Threshold, Upward Ratio, Attack, Release, Knee, Detector Low Cut, Stereo Link, Makeup Gain, Mix; no lookahead, since it would change latency at runtime.
  - A transfer-curve graph shows each mode's curve with both segments, editable (both thresholds and ratios) in the pop-out and display-only on the face.
- **Chorus.**
  - Chorus and flanger are separate effects because the developer considers them fundamentally different; the demo ships chorus only, and Vibrato becomes its own V1/V2 effect, likely with a pitch shifter.
  - Parameters: Rate, Depth, Drift, Delay, Feedback, Spread, Character (one per-mode secondary), Low Cut, High Cut (wet only), Mix.
  - The Visualizer draws each voice's delay sweep across one LFO cycle.
- **Filter.**
  - The clean state-variable filter; filter models are separate effects rather than modes.
  - Parameters: Cutoff, Resonance, Drive, Key Track (the last-triggered note), Spread, Peak Gain (Peak only), Mix, Output Gain.
  - The Visualizer is the response curve.

**Effects decided for V1 in this session:** Flanger, Ladder Filter, Sallen-Key Filter, Complex Filter (filter versions of combs, phasers, flangers, reverb-style filters, as in Serum 2) and Morphing Filter (morphs between three basic filter types).

### 4.4 Mod Matrix Tab — **target/parameter-centric strips (I7)**
One vertical strip **per modulated parameter** (not per modulator, and not a full source×dest grid) — the overview/scaling surface for "what is modulating this control, and how much." *Why parameter-centric:* the assignment gestures (§4.5) are all initiated *from* a parameter, so the tab that reviews them reads the same way; a modulator-centric or full-grid view answers a question the compact bar + on-control arc already cover.
- **Header:** the param name + **close-all** (remove every modulator from this param) + **bypass**.
- **Body:** vertically-scrolling **per-assignment blocks** — one block per modulator on the param, each editing that assignment's depth + direction.
- **Footer:** a **global mod amount** (0–100 % scaling *all* the param's assignments at once; likely also hosts the bypass).
- **Vertical analyzer** beside the strip: the param's range drawn **max at top → min at bottom**, with a live value line + a live summed-modulation line — so signal direction reads intuitively as up/down with real-time metering (the summed view lives here, not on the on-control arc §4.6).

**Three presentations, one shared model (I8).** The §4.4 tab, the §4.6 on-control arc, and the I5 per-parameter popup are **separate implementations over one shared assignment data model** — deliberately context-tuned surfaces rather than one reused widget, so each can grow the features that fit it (a scaling overview here, a precise single-param editor in the popup, a glanceable arc on the control) without compromising the others.

#### Implementation design — **grilled 2026-10-24**
- A strip's bypass and global amount live in a new variable-length domain-state entry, one element per modulated target, saved like the assignments; *rejected:* deriving them from the assignments (scaling to 0 loses the depths) and automatable parameters (hundreds more in the §16 budget).
- The amount multiplies every depth on the strip (0–100 %, never a sign flip), the header bypass mutes the strip without touching each assignment's own enabled flag, and the entry is dropped with the target's last assignment.
- Cards sit in creation order, a new card appearing at the right end, with no group labels or accent bands and one gap between cards (developer, 2026-10-27); *replaced:* grouping by earliest modulator in compact-bar order.
- A card is half the old strip's width and has two stages: its modulator list on top, and its amount, bypass, delete and a vertical meter at the bottom (developer, 2026-10-27); *replaced:* a header band holding bypass and close-all.
- Cards sit in one full-height row that scrolls sideways from anywhere over the tab; *rejected:* wrapping into rows and fitting to width.
- A block mirrors the popup's modulator row as its own vertical layout: name that focuses the modulator, depth with the %/native switch, polarity and remove; *rejected:* adding a per-assignment enable and a name-and-depth-only block.
- A block has a 1 px outline in its modulator's accent over a 12 % tint of it, and hovering it draws its range on the meter as a 50 % accent bar (developer, 2026-10-27); *replaced:* an accent strip down the block's left edge.
- The analyzer's modulation line reads `publishedValue()`, the same value as the on-control arc, so the two never disagree; *rejected:* per-voice ticks and a min–max band.
- Bypass lives in the header only, and the footer holds the amount alone.
- A strip's amount is itself a modulation target (developer); *rejected:* a plain unmodulatable value, the recommended option.
- The amount of target X is target number `X + amountTargetOffset`, so every bound target has one by construction and it is as frozen as X; the assignment lane's ceiling rises to fit.
- An amount's own amount is not a target, so the router resolves amounts before the strips they scale.
- Removing X's last assignment, or close-all on X, also removes every assignment onto X's amount; *rejected:* keeping X's empty strip alive and leaving the amount routing orphaned.
- Dropping a compact-bar chip on a card, Enter while armed with the card focused, or the "+" card under its last block adds that modulator at 0 depth (developer, 2026-10-27).
- A "+" card right of the last card adds any parameter with a live control or in an occupied effect slot as an empty card, which stays until a modulator is added and removed or it is deleted (developer, 2026-10-27); *replaced:* cards appearing only by modulating a parameter.
- A strip's name is a label only, with no jump to its control (developer); *rejected:* jump-and-glow and jump-only.
- The tab shows real assignments only, so the VCA seam appears by itself once it becomes an assignment; *rejected:* a locked pseudo-strip.
- The tab, each strip and each block are keyboard levels, and the tab gets its own manual section.
- A modulation-dock preset neither saves nor loads strip entries, and changing one counts as an edit.
- Delete removes the card and its modulators, confirming through `ConfirmPopupComponent` only when it still has modulators (developer, 2026-10-27); *replaced:* a close-all that always confirmed. A bypassed card draws dimmed, and an empty tab shows a one-line empty state.
- **Status 2026-10-24 — built** by the five-plan set mm-1..mm-5.
- Each assignment's depth is a modulation target numbered by its (modulator, target) pair, resolved before amounts (developer, 2026-10-27).
- A card's '+' lists every modulator, so one modulator can sit on a parameter up to four times, each copy with its own depth target (developer, 2026-10-29).
- The add-parameter menu follows the plugin's nesting under five top folders (Generate, Mix, Effect, Assign, Modulation), and a card's name shows its target's place one level per line (developer, 2026-10-29).

### 4.5 Modulator Panel (persistent, lower third) — **two tiers (I9)**
The modulators are shown at **two levels of detail at once**, because the wide editor cards and the assignment gesture pull in opposite directions:
- **Wide device cards (I9):** a horizontally-scrolling strip of **full device cards, Ableton-bottom-bar style** — main functionality on the card face, only specific detail sub-editors (e.g. detailed LFO-curve editing) opening as **popups**. The **anchor AHDSR card** (the protected global amp envelope, §7/RD2) is retained here; **a per-type cap of 8 instances (2026-10-31, see "Dynamic modulators" below)**; horizontal scroll when full.
- **Compact modulator bar (I2):** a thin strip at the **top of the modulator panel** showing every modulator as a **title-only** card, **always reachable** — it does *not* scroll away with the wide cards. This exists because the wide cards scroll, so you can't reliably grab one to start an assignment; the compact bar is the always-present grab handle. Clicking a compact card **can** also scroll/focus the wide panel to that modulator — but that coupling is a **user setting, not hardcoded** (default TBD after user testing). Right-clicking a compact card opens a menu that removes all of that modulator's assignments or one of them (added 2026-10-02).

**Dynamic modulators (grilled 2026-10-31).**
- Modulators are capped per type like effects: 8 LFOs and 8 envelopes with fixed named parameters ("LFO 3 Rate", "Env 2 Attack"), and one Mod Wheel; *rejected:* the 32 shared slots, whose generic names and every-type parameter growth lost to the effects model.
- *Revised 2026-12-06:* up to four Mod Wheels, each remapping the one keyboard wheel through its own curve (developer); *rejected:* the single Mod Wheel.
- An Init patch's rack is empty, holding only the Amp Env and the '+' card, and the user adds every other modulator they need (developer); *rejected:* a default LFO 1.
- The Mod Wheel card is addable and removable like any other modulator, replacing "permanent"; the wheel on the keyboard strip stays regardless.
- An instance's number is its identity: a new one takes the lowest free number and nothing renumbers.
- Cards sit in creation order with the newest at the right, stored as a list so drag-reordering can follow after the demo; *rejected for now:* dragging, and fixed grouping by type.
- A '+' card at the rack's right end adds a modulator through a menu of LFO, Envelope and Mod Wheel, dimming a type at its cap and scrolling to the new card; *rejected:* a bar button, and having both.
- An added envelope reuses the 357×204 amp card with sustain in %, per-voice scope, the amp envelope's type accent, and a header X.
- Removing a modulator removes its assignments, confirming through `ConfirmPopupComponent` only when it has some, and a re-added number starts at defaults.
- A removed modulator's parameters stay in the DAW but do nothing, its source is not advanced, and target menus list only present modulators.
- Removing the focused or armed modulator returns focus to the Amp Env and disarms.
- A Modulation dock preset replaces the dock exactly; assignments survive when their modulator is in the preset and are removed otherwise (revises §11's "leaves every assignment standing"); *rejected:* keeping assigned modulators, and adding to the dock.
- A saved state with no modulator list loads with LFO 1 and the Mod Wheel present, so existing presets and null fixtures do not change.

**Assignment model — arm-then-drag (I1).** **Arm** a modulator = click-and-release inside its compact card → assignment mode for that modulator. **Assign + depth in one gesture:** while armed, **drag on any modulatable parameter** → the modulation is assigned immediately, **drag distance = depth, direction = sign**; **Alt = bipolar** (symmetric ± around the current value). **Exit** = click any non-modulatable area, or **Escape**. A direct **drag-a-compact-card-onto-a-param** drop is offered as well as the sticky-arm path. *(Developer flag: expect refinement once it's real in-interface.)*
- **Native-drag semantics (I3):** the assign-drag reuses each control's own **native drag mapping** — you drag the control from its current value to where the modulation should *reach*; the delta becomes depth + sign (unipolar from current, or Alt = bipolar).
- **Multiplicity (I4):** a parameter holds a **list** of assignments (many modulators per control). Armed-drag with modulator X **edits X's own entry** (adjusts it if present, else adds it), never disturbing the others. **Arming X sets the global mod focus to X**, so §4.6 shows X's arc everywhere; the per-control popup (§4.6 I5) lists/edits the whole list; a second copy of a modulator is made from the Mod Matrix '+', and the armed drag edits the first copy (developer, 2026-10-29).
- **Gestures vs. keyboard (I6):** mouse armed-drag is the fast path; the I5 popup is the precise editor. Crucially, **§10 leaf-arrows keep their plain "adjust value" meaning** even while a modulator is armed (no armed-arrow reinterpretation — a real simplification). **Keyboard assignment** = arm from the bar → §10-navigate to the target → **Enter assigns + opens the I5 popup** to refine.

**Modulator type-color identity (I10 — NEW plugin-wide convention).** Each modulator *type* has a visual identity = an **outline color + a slightly-dimmed background tint**, applied **everywhere that modulator is referenced** (compact bar, wide cards, the §4.6 on-control arc, the I5 popup, the §4.4 strips). One glance tells you which *kind* of modulator you're looking at across every surface. This is documented in **both this chapter and §6** (Modulation), and recorded in `conventions.md` + `glossary.md`. *General principle flagged (not yet locked for other types):* the same type-color idea could later extend to oscillator and effect types.

### 4.6 Modulation display on parameter controls — **reconciled (I11)**
- Each parameter control shows **one modulation arc at a time** — the arc of the modulator holding **global mod focus** (armed or last-touched, §4.5 I4). The arc renders in that modulator's **type-color (I10)**. The *summed* view of all a param's assignments does not live on the control — it lives in the §4.4 analyzer.
- The active modulator's card is **highlighted** to show the connection visually.
- **Clicking the arc opens the I5 per-parameter popup** (below).

**Unified per-parameter popup (I5).** One **"everything about this parameter"** popup — it edits the parameter's **value** *and* hosts its **full modulator list** (each assignment's depth + direction inline). It generalizes §4.6's old single-modulator "editing popup" into the one place that edits a param completely. Reachable by **right-click** (settled 2026-08-25 — *not* Shift+click, which collides with Shift being reserved plugin-wide for modulation interactions on a parameter control) and, once §10's keyboard navigation exists, by **keyboard** (Enter on a focused leaf / armed-keyboard assign, §4.5 I6). **Its value-editing half is built**: name, editable value with unit, and range hint, raised from any knob or draggable value label. The modulator list is not. A standing consequence of the trigger: right-click on a parameter control is now spent, so a later per-control context menu has to live *inside* this popup rather than replacing it. This is the precise-editor surface of I8's three presentations — depth as %, depth in parameter-native units (e.g. semitones for pitch), and per-assignment start/end all edited here.

### 4.7 Built-in Keyboard Strip — **always visible (I17)**
- **Always visible, pinned to the bottom of the interface** (below the modulator panel), revising the earlier "optional strip." Implementing it **extends the base window height** beyond the 1300 × 700 tab reference (§4 base-size note). *Why always-on:* the wheels are keyboard-adjacent, pitch-bend drags up/down naturally, and the pitch work already living here (glide/voice-count) pulls the whole performance surface together in one home.
- **It owns its performance params — no duplicate controls elsewhere.** Pitch wheel, mod wheel, voice count, legato and glide live here and *only* here. The underlying **§7 voice-model state stays global**; this strip is simply its single UI home (so e.g. voice count set here *is* the §7 voice count, not a copy).
- **Pitch bend AND mod wheel are AUTOMATABLE (APVTS params), not merely MIDI-assignable** — they join the automatable tier alongside the other bounded continuous controls (2 more pre-allocated params, minor against §16's budget). Host pitch bend and CC1 drive the same two params.
- **A §8 scale-family member:** it owns its own key/scale/mode and receives scale broadcasts (§8 S1); keys inside its selected scale carry a blue bar along their top, replacing dimming because black keys are already dark, so dimming them showed nothing.
- Chord feature lives in the arpeggiator, not the keyboard.

*Interaction detail grilled 2026-10-03; the whole strip is designed now because it is always visible, and because it is the way to trigger sounds when running standalone debug.*

- **Layout, left to right:** a fixed-width wheel section, the keys taking all remaining width, then a fixed-width voice section and a fixed-width scale section; the strip is **80px tall**, its extra 20px taken from the tab area; the side sections never scale.
- **Keys:** an 18px white-key width; the range starts at **C-1** (MIDI 12) and shows as many keys as fit, with no octave buttons; a narrow window cuts keys off at the right, as if they slide behind the voice and scale controls, and once C-1…G8 fits every key widens evenly so the strip is always full.
- **Note naming:** middle C (MIDI 60) is **C3**, the Ableton convention the developer likes, so C0 is MIDI 24 and C-1 is MIDI 12.
- **Mouse playing:** velocity is linear across a key's height, top soft to bottom 127, with a floor of 1; vertical drag on a held key sends polyphonic aftertouch; crossing into another key releases the note and plays the new one (glissando).
- **Lit keys:** a key lights for any sounding note, whether clicked, played on the computer keyboard, or arriving from the host or a controller.
- **Computer keyboard (QWERTY) mode:** Ableton's layout (A = C3, Z/X shift octaves, fixed velocity 100), active whenever the editor has focus and no text field takes the key, with Ctrl/Alt/Command keys never notes; on by default in standalone and off by default in the plugin so a DAW's own key handling is never overridden, with a toggle in the voice section because some hosts may still want it.
- **Wheels:** the pitch wheel springs back to centre on release and the mod wheel stays where it is left; double-click resets either; neither is a modulation target.
- **Bend ranges:** separate up and down ranges, each 0–48 semitones in whole steps, **default 12** — the developer's change from the earlier ±2 default; two draggable labels stacked left of the pitch wheel, up on top and down below, saved with the preset as domain state.
- **Mod wheel card:** the mod wheel is a modulation source assignable like any other, with an addable 204×204 card in the rack (§4.5 "Dynamic modulators") holding a remap graph (wheel position in, output out, identity by default) and a live marker; it gets a full card rather than only a chip because it comes with a remap graph, and velocity becomes a card the same way later.
- **Voice section:** Voices (1–32, default 8; the label reads "1 (Mono)" at one voice, so there is no separate mono toggle), Legato, Glide, a glide-overlap switch, Scaled and the computer-keyboard toggle, in three rows: Voices/Legato, Glide/Scaled, Keyboard/Always-Overlap. The Keyboard caption and toggle share an outlined box with a darker background, showing they are a separate control from the voice settings.
- **Legato** means a new note continues the running modulations (an envelope or LFO already playing keeps playing) instead of retriggering them; in mono the one voice moves, and with more voices a new note takes over the newest held voice's amp envelope and modulators, so modulations between notes played together stay in sync even when they were triggered at different moments.
- **Glide** is a time from 0 to 5000 ms (skewed, default 0 = off), linear in semitones, applied to the note's base pitch; it works in mono and poly, where a new voice glides from the most recently played note.
- **Glide overlap** is one button whose label flips between **Always** (every note glides) and **Overlap** (glide only when the new note overlaps a held note), a single button because one of the two must always be chosen; Overlap is the default, and Always glides from the last note played even after it has finished sounding; "Fingered", the hardware term, was rejected as sounding strange to users.
- **Scaled** glide makes the glide time apply per octave, so wider leaps take longer.
- **Scale section:** a dedicated compact Key + Scale/Mode component rather than the oscillator's `MusicalScaleComponent`, to use a little less width; changes apply instantly and affect only the keyboard; the marker is purely visual and every key stays playable.
- **Aftertouch** is transmitted from the first build but read by nothing until an aftertouch card exists.

---

## 5. Oscillator Types

**Why this set, and why additive leads.** The three core types span the *three distinct ways a producer thinks about making a raw tone*, with minimal overlap: **Overtone/additive** builds the timbre up from individual harmonics (construct), **Wavetable** scans arbitrary waveshapes (morph), **Basic** shapes classic analog waveforms with a filter (subtract). That is a complete-enough palette for v1 without redundant types; Sampler/Spectral/Glitch are heavier or more niche and deferred (below).

**Additive is the flagship, built first — and it is the origin of the whole staging model.** The project began as a pure-additive, everything-on-one-surface sound-design monster, motivated by a personal focus on **psytrance bass design**, where additive is the *ultimate theoretical answer*: full per-harmonic, sample-accurate phase and volume control is theoretically enough to synthesize a complete bass on its own (the one missing piece is a filter — see the multi-scope filter note below). But that monolithic design inherits the archetype's core failure — nearly every parameter crammed onto a single panel. Realizing additive *could not* carry the whole signal chain, and that sound design happens in **distinct stages**, is precisely what **birthed the compartmentalization principle (§3)** and the decision to give inter-oscillator modulation/morphing its *own* stage (the Mixer Matrix, §6.2) rather than fold it into the additive page. Additive-first also aligns with other locked decisions — exempt from oversampling (§13, partials computed directly) and naturally suited to microtuning (§8) — and, being the most demanding type, proves the parameter/modulation/UI foundations early.

**Genre-general product, personally-motivated features.** The developer's own taste (psytrance; kick/percussion design) drives *some* type and feature choices, but the **product is genre-agnostic**: factory presets are deliberately *not* psy-specific, and the sound-design surface must enable every genre. Personal motivation seeds features; it never narrows the product.

**Each oscillator is *one block*, and its complexity is calibrated for all three tiers.** Two principles govern the set:
- **One block.** Processing on a generator's *own internal representation* lives *inside* it — Basic's built-in filter/waveshaper on its waveform, Overtone's harmonic-effects on per-harmonic phase/volume/frequency (§22.8). Processing on a generator's *output audio* belongs to a *stage* (mixer/effects), never bolted per-oscillator as an appended chain. This is why Basic's internal filter is fine while a per-oscillator external effects chain is not — that is what stages are for. *Basic carries both a filter and a waveshaper deliberately: distorting the **filtered** signal inside the oscillator emulates analog signal-path character (the filter→drive interaction) without leaving the block.*
- **Right complexity for every tier (§1).** No oscillator should be *significantly* simpler than another; each must offer enough depth to reward a beginner, an intermediate, *and* an expert. A too-thin type fails the higher tiers — the concrete reason **Basic combines analog + noise**: separately each was too simple, and using both would burn two of the eight lanes (§3 lane budget). *Open detail (later): whether Basic sounds both at once or either-or.*

**Filtering is multi-scope, by stage** — a filter appears at three granularities because filtering is useful at different scopes, not because it is one feature in one place:
- **Internal to a generator** — Basic's built-in filter; Overtone's harmonic-domain filter insert (§22.8). Overtone's is a *bespoke* implementation and interface because it filters *harmonics*, not output audio.
- **Per-voice at the Mixer/Output stage** — a *candidate* to supply the filter additive bass needs, alongside unison in the Output Mixer (§3); flagged, not settled.
- **Global in the Effects Patcher** (§4.3). The **per-voice mixer filter and the global effects filter should share essentially one implementation** (the shared-widget-shape convention) — same filter, two scopes.

**Toward a unified top/bottom oscillator structure (lean, needs study).** A standing idea is to give *every* oscillator type the same two-region shape: a **top = real tone shaping** (wavetable selection, Basic's waveform/noise, Overtone's harmonic editor) and a **bottom = an effects chain**. The bottom's *structure looks the same* across types even though its internals differ by *where* they act: Overtone's effects operate on the phase/volume/frequency **data fed into** the additive algorithm (harmonic-domain, pre-synthesis, §22.8); Basic's filter/waveshaper act on the oscillator's **output** (audio-domain, post-synthesis); Wavetable likely mirrors Basic. Standardizing the *layout* (not the internals) could pay off in workflow consistency, but the new genre-driven types (resonator, sine/kick) may make one shape hard to hold — so this is a **lean pending a workflow study**, not a commitment. **Scope: V1 ships 1–2 effects per oscillator as a proof-of-concept; V2 is an immediate upgrade** (more inserts). *(→ this generalizes §22.8's per-oscillator harmonic-effects chain across all types, and §22.8's "up to 5 inserts" figure was reconciled with this 1–2-for-V1 staging when §22.8 was grilled on 2026-09-05: five is the **frame**, one or two is the **library**.)*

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
| **Resonator percussion** (genre-driven) | Longer-term. Resonator-based percussive generator, **flexible in tonality**. Adds core-psy percussion capability; no technical specifics yet — design later. |
| **Sine / kick shaper** (genre-driven) | Longer-term. Pitch-enveloped sine usable for kicks (a first-class psy need). *Design reference for later: Audija-style kick synthesis.* No technical specifics yet — design later. |

### Shared oscillator elements (common across all types)
Every oscillator lane carries components that are **common to every type**, so they persist unchanged across a type switch (they are not type-specific — nothing resets them):
- **Tuning component** — octave, coarse, fine (existing `TuningComponent`)
- **Output / routing component** — feeds the mixer matrix; visible in the right-side routing strip on the OSC tab
- **(future) Scale component** — the reserved per-oscillator scale/key slot (§8)

When the user switches an oscillator's type, these common components keep their state; **type-specific parameters reset to defaults.** *This "swap the engine, keep the wiring and tuning" behavior is a direct fast-path win (§1)* — audition the same musical part as additive vs. wavetable without re-tuning or re-patching — and mirrors the modular mental model (swap the module, the patch cables and pitch CV stay). The **lane is the stable compartment; the generator is swappable content** — the §3 "stable frame / free-within" pattern, recursive at the lane level.

**Preservation vs. the lock — two different things.** The persistence above is *inherent* (these components are simply common to all types). Separately, the plugin's **general padlock** — the same always-visible lock icon introduced for randomization (R3, §11) — is a broader **"preserve this state across a mutating operation"** tool, where the operation is *randomize* today and *preset-load* in the future: one icon, one concept, multiple triggers. The shared lane components especially benefit from it, and it should be **manual-documented** as the easy way to hold parameters steady while changing other things (a batch-op-adjacent affordance, §1). *(→ widen §11's R3 lock description and the glossary lock entry from "randomization lock" to this general state-preservation lock.)* For a non-common component one *could* instead memorize-state-by-default, but likely no oscillator needs that.

### Stereo / mono architecture — **OPEN (needs research)**
Keeping oscillators **mono** until the output of the mixer matrix would reduce CPU and potentially allow higher voice limits; stereo field + width would then be applied at the Output Mixer (unison/width the concrete candidate, §3). *Current lean: mono is strongly favored* — but held OPEN deliberately, because committing needs the deeper implications worked out first, and because the **exact placement of unison** in the chain is itself unsettled. Risk to weigh: some techniques (per-oscillator stereo spread, stereo wavetable scanning, stereo FM) may be foreclosed. Dedicated research pass required before committing; §3's Output Mixer role depends on the outcome. **Decided 2026-10-31 for the demo: generators stay mono and stereo begins at the output cell**, per `docs/overviews/2026-10-31_stereo-mono-research.md`.

---

## 6. Modulation — Two Distinct Systems

**Why two systems — a dual lens, both deliberately leaky.** The split into a control-rate Modulation Panel (§6.1) and the audio-rate Mixer Matrix (§6.2) is understood through two complementary framings, and each is knowingly broken a little where the creative payoff justifies the impurity (capability first, purity second):
- **Technical (target-domain):** the Mixer Matrix modulates the *signal path itself* — its modulator *is* audio (an oscillator's output feeding another's phase, or a bus), so it lives inside the audio graph, is intrinsically per-voice, and feeds back (§3); the Modulation Panel modulates *addressable parameters* (any APVTS param or domain-state target) as a routing overlay beside the signal path. *Leak:* audio-rate parameter modulation — a panel-style source that targets a parameter but runs at audio rate.
- **Conceptual (workflow phase):** the matrix is for **tone generation** (building the raw timbre via inter-oscillator modulation/morph); the panel is for **time-based flow-control** of how the sound evolves and its characteristics (envelopes, LFOs). *Leak:* that same audio-rate param-mod, too much fun to forbid and not fitting the tidy control-rate/time-flow box.

Neither lens is a hard wall — both are useful ways to *understand* the split, and each is intentionally violated where capability is worth more than tidiness. Rate is a strong *correlate* of the division, not its definition — which is why the panel can host an audio-rate source without collapsing the two systems into one.

### 6.1 Modulation Panel (control-rate)
Sources: AHDSR, LFO, the Arpeggillator (§6.1.1), and the future random-gater (§22.6). *(The earlier standalone "step sequencer" source is superseded — sequencing now lives inside the Arpeggillator and the random-gater, per §22.6's reconciliation.)*

- **Per-voice vs. shared is a *per-source* choice, not one global switch** — because a single patch routinely needs both scopes at once (a per-voice amp envelope *and* one shared filter LFO). That granularity is the §1 control priority applied to modulation *scope*, and it is cheap (each source already owns its state).
  - **Per-voice is the universal default.** The ADSR-per-voice case is widespread, and the main global-movement need is met independently: an LFO's **free-running or host-synced** modes make every voice ride the same phase — a "sort of global LFO" — *without* needing shared scope. So global-LFO behavior comes from LFO *modes*, not from the scope toggle; no source needs shared-by-default.
  - **The toggle's *surface* is undecided, leaning expert.** Whether it shows directly on the modulator or lives in the **constants system (§16)** as an expert-retunable default is open (needs implementation study). Current lean: constants/expert — a §1 tiered-depth move, since a granular control most users never touch belongs in the expert layer, not the modulator face.
- **In the effects section, modulation is forced global** (not per-voice) — the effects unit is one shared instance on the summed mix (§4.3), so below the per-voice→global seam (§3) the per-voice choice cannot exist anyway.
- **The anchor AHDSR = a protected, per-voice amp envelope (RD2).** The always-present "global AHDSR" (global in the *identity/UI* sense — the anchor card of §4.5) is **per-voice in scope** (the canonical amp-env case), making it the **per-voice VCA** (the Output Mixer is itself per-voice, §3). *"Global" and "per-voice" are different axes here and do not conflict — identity versus scope.*
  - **Five stages, including Hold — confirmed 2026-07-25, resolving an internal inconsistency in this document.** §22.6 already specified **AHDSR (5-stage)** for V1 while §6.1/§7 still said "anchor ADSR"; the developer settled it in favour of AHDSR everywhere. Two stated reasons: **hold is a common need**, and — the load-bearing one — **because this envelope is *fixed in place*, it must be correspondingly flexible.** A modulator the user can delete and replace can afford to be minimal; one that is protected from removal (below) cannot, since its limitations become the instrument's limitations. *(How much of the full envelope feature set the **demo** ships is deliberately left open — "for later" — but the Hold stage itself is settled.)*
  - **Protected default:** fully editable (depth, target) but **never removable to a VCA-less state** — no preset-load, randomize, or stray edit can produce a gating/silent patch (the Serum-Env-1 convention, §1). It flows through the **same modulation-assignment data model** as every other modulator — **no bespoke hardcoded-VCA code path** (which is the whole reason to build it in the demo: it dogfoods the assignment system).
    - **EXCEPTION, 2026-08-23 — time-boxed, and knowingly against the rule above.** The anchor AHDSR currently reaches the signal through **one multiplication in `OvertoneEngine::renderSegment()`** — precisely the bespoke hardcoded-VCA path this bullet rules out. *Why:* the modulation router does not exist yet, and the alternative was shipping an envelope that is fully built and editable but **permanently silent**, which was judged worse than a deviation recorded in the open. *What contains it:* the deviation is a **single commented call site** (the "VCA seam"), not a pattern — nothing else in the audio path knows the envelope is there, and removing it is a deletion rather than a refactor. *When it closes:* when the modulation router lands and the anchor AHDSR is re-pointed at mixer output through the ordinary assignment data model, which is the dogfooding this bullet exists to force. **The rule above is unchanged and is still the target** — this records the gap between it and the code so a future session finds the exception here rather than discovering the contradiction in `renderSegment()`. Fuller reasoning: [`docs/glossary.md`](docs/glossary.md) → **VCA seam**. **Status 2026-09-13: the router LANDED and the multiplication is still there, which turns this from an unmet intention into a decision.** The six-plan modulation set built the router, the assignment data model, the LFO and the whole assign gesture, and the anchor AHDSR's eight parameters are modulation TARGETS through it -- but the envelope's own output still reaches the signal through `renderSegment()` rather than through an assignment onto mixer output. *Why it was not closed with the router:* the target it has to be re-pointed at is **mixer output**, and the Mixer Matrix (§6.2) does not exist -- so closing it now would mean inventing a placeholder target for the sole purpose of deleting it later. The seam therefore stays until the mixer lands, and the rule above is still the target.
    - **2026-10-31:** The seam stays per generator behind the Amp Env toggle, by the developer's choice in §4.2 "Demo slice".
  - **Visual protection cue:** the anchor AHDSR card renders in the **modulator panel's boundary/chrome color** (the frame color of the host of the addable/editable/reorderable modulators), so it reads as *part of the frame* — communicating "fixed, not a deletable/reorderable card."
  - **Two per-voice targets only:** *mixer input* (the oscillator's own send level, Generate-side — also shapes the FM index if that osc feeds the matrix) or *mixer output* (per-bus level, Mix-side; the **default** clean VCA). **Not** main-output/effects — that is past the per-voice→global sum (§3), where a per-voice source cannot act. Because mixer-input is Generate-side and mixer-output is Mix-side, this mapping crosses the module-separability boundary → it is **combined-plugin-only (RD3, §17)**.
  - **Candidate second home:** a dedicated amp-env position at the **Mixer Matrix mod|output group divider** (§6.2 M7 already calls for a divider/tint there) — conceptually clean (the VCA sits at "generation/modulation done, apply amp before output"). **Finalize during the §4.2/§6.2 matrix-UI build**, when the matrix is in front of you.
- **Modulator type-color identity (I10):** each modulator *type* carries an outline color + dimmed background tint applied wherever it's referenced (compact bar, wide cards, on-control arc §4.6, I5 popup, §4.4 strips) — see §4.5 for the full statement of this plugin-wide convention.
- **Future:** possibly audio-rate sources added here later — the "leak" the dual-lens above anticipates.

#### 6.1.1 Arpeggillator (intentional mash-up of *arpeggiator* and the *LFO/oscillator*)
Not a traditional MIDI arpeggiator — a **semi-intelligent LFO** that outputs assignable modulation signals rather than retriggering note events.

**Why a modulation source, not a note-retriggering arp.** It formalizes a real, powerful technique from before some synths shipped an arpeggiator (e.g. old Serum 1): using LFOs plus precise timing to drive **pitch and volume**, drawing slides and expressive envelopes by hand. The Arpeggillator makes that first-class, **centered on pitch sequencing** — that is the primary intent. Applying its outputs to *other* parameters is a **welcome bonus, not the driver** (filter-keytracking interactions, rhythmic filter chops, wavetable-position sweeps, …). Choosing a modulation-source design also sidesteps the heavy MIDI/voice-retriggering subsystem — so a **true MIDI arpeggiator** (which *does* retrigger note events) is a separate **stretch goal with its own panel**, for when note-retriggering is actually what you want.

- **Triggering:** MIDI note on/off (start/stop), free-running, or host-synced.
- **Four assignable outputs** (each a standard, freely-assignable modulation source): **gate** (sustained on/off rhythmic pattern), **trigger** (instantaneous per-step event — e.g. re-fire an envelope or S&H, distinct from the sustained gate), **pitch-offset** (the stepped melodic sequence), and **mod-signal** (a traditional drawable LFO).
- **Usage pattern — a menu of common per-output assignments** for quick setup: one entry wires gate→master-amp + pitch-offset→master-pitch for the classic arpeggio feel; others offer different ready-made routings (fast-path/batch-op, §1).
- **Internal direction (design-TBD — future grill):** roughly a **2-octave step-sequencer for writing melodies**, emitting the four signals above. The exact editing model isn't settled — deferred to a dedicated future grilling pass to land on something powerful *and* easy to use.

### 6.2 Mixer Matrix (audio-rate) — **LOCKED**

Status: BUILT by the gm set.
*Structural design settled 2026-07-18 via grilling (records M1–M7 in `docs/plans/2026-07-17_codebase-cleanup.md`). Modeled directly on FL Studio's Sytrus. A separate domain from the control-rate Modulation Panel (§6.1); it handles both audio-rate osc→osc modulation and osc→bus routing in one grid on the Mixer tab (§4.2).*

**Model — combined source × (modulation + output) matrix (M1).** Rows = the 8 source oscillators (*2026-10-31: rows are the fixed matrix slots M1 to M8, which generators cable into, §4.2 "Demo slice"*). Columns split into **two groups**: *oscillator-modulation destinations* (src osc *i* → dest osc *j*) and *output-bus destinations* (src osc *i* → bus *k*). The two coexist as different column groups rather than being forced into one relationship — an osc-mod cell carries a depth + a mode, an output cell carries just a level. *Why Sytrus:* it's the developer's reference for this exact "one grid does both modulation and mixing" ergonomic, and its evaluation model (below) is proven.

**Modes — FM / PM / AM / RM, four distinct labeled entries (M2).** *Why four, not the usual three:* the "classic FM" sound producers know (DX7 / Operator / Sytrus / FM8) is technically **phase modulation**, so the plugin ships **PM** and **true/linear FM** as separate modes rather than mislabeling PM as FM. To avoid confusing users who know only one name, the modes stay distinct clearly-labeled entries (never one hidden inside another), disambiguated through the **manual system** (§9): the dropdown shows the FM/PM/AM/RM labels; the explanatory prose ("PM = the classic 'FM' sound"; "FM = true through-zero, pitch-drifting") lives in the L1 manual entry, not an always-on inline gloss (MAN8). PM is ordered adjacent to FM. The modulator signal is the source oscillator's own audio output × cell depth (one output feeds both buses and modulation). Arrow keys cycle a selected cell's mode. *Rejected:* a single "FM" mode with a hidden PM/FM sub-toggle — too much hidden state for a load-bearing distinction. *Future modes (extensible dropdown, not v1):* through-zero FM, hard sync, phase distortion, wavefolding blends, spectral/vocoding morphs.

**Feedback / self-modulation / evaluation order (M4).** Cycles and self-modulation are **allowed** — feedback FM is essential for sawtooth-ish/noisy timbres. Resolved the Sytrus/DX way: each sample, oscillators are evaluated in **topological order**; forward edges read the current sample's modulator, cycle-closing/self edges read the **previous** sample's stored output (a one-sample z⁻¹ delay), and self-feedback uses a 2-sample average (the DX7 trick) to tame instability. Evaluation order is recomputed only on a matrix topology change, not per-sample. *Implementation couplings flagged (DSP build-time, not design):* FM/PM reach into the destination oscillator's phase accumulator; AM/RM are post-output multiplies; additive-engine FM has a specific dense-spectrum interpretation to prototype at engine-build.

**Cell depth — bipolar; depths automatable, modes domain-state (M5).** Both osc-mod and output cells are **bipolar** (a negative output level = polarity inversion / phase-cancellation, consistent with Sytrus). **Depths** (osc-mod amount and output level) are continuous and bounded → real **APVTS params, automatable + modulatable** (sweeping FM amount and crossfading routing are core sound design). The **FM/PM/AM/RM mode dropdown is domain state, NOT automatable** — a discrete structural choice, live mode-flipping is niche, and treating it as domain state halves the matrix's param count (the automatable-vs-modulatable-only split used for effect bypass and scale mode; see glossary "parameter tiers"). *Budget note:* an 8 × (8 + 8) matrix ≈ 128 depth params pre-allocated — a large block feeding §16's "verify DAW param-count limits" open item, which must account for the mixer alongside the effects.

**Output-bus count — 8 for v1, one constant, constant-driven UI (M6).** M = **8 output buses** for v1 (the intermediary 4-bus step skipped). Final shape = **8×16**. A **single `Constants.h` value** authoritatively drives the matrix output columns, the Output Mixer strips (§4.2), and the Effects Patcher Audio-In effects (§4.3) — and all three UIs must **rebuild automatically when it changes** (constant-driven dynamic UI, a general principle: built now so these structural maxima stay tweakable, not just buses). *Accepted consequence:* presets are not retroactively version-compatible (§12 preset version-gating) — the trade for growing these maxima across versions.

**Per-cell UI & keyboard (M7).** Each cell is a **compact bipolar control** (center-zero rotary or `BoxSlider` drag — the shared-widget-shape convention) with a **zero detent**; the knob **dims at 0 % / −∞ dB** so active routings pop out of the 128-cell grid. Osc-mod cells carry a small **mode indicator** (FM/PM/AM/RM letter + color); output cells are level-only. A group divider/tint separates the two column groups. Keyboard uses the **inward/outward** pattern (select a cell, move inward to adjust amount/mode, outward back to cell nav) — a recurring plugin-wide mechanic (cf. §4.3, glossary). *Density fallback:* 128 cells is dense; if it won't fit the tab legibly, host the matrix in a patcher-style scroll/zoom area rather than shrinking cells — fit-to-tab is first preference.

---

## 7. Voice Model

- **Dynamic polyphony:** user-selectable 1–32 voices. **LOCKED.** *Why user-selectable + dynamic:* voice count is a fundamental **CPU ↔ polyphony ↔ behavior** trade-off the user must own (mono bass/lead, a few voices for CPU-light plucks, 32 for lush pads); voices are allocated on demand with voice-stealing, so a 3-note chord doesn't pay for 32. The **32 ceiling is a `Constants.h` value (§16) and a purely CPU/practical bound** — unlike lanes/slots, voice count does *not* feed the DAW parameter budget (params are per-slot, not per-voice), so it is freely tunable, not a param-model constraint.
- **Default 8 voices, carried in the preset.** The init state is **8** because a modern synth is *expected to play chords on first open* (an industry norm); preset-browsing then overrides it, each preset optimized for its own voice count — including shipping **mono out of the gate**. So 8 is the first-open default, not a fixed global setting.
- **Mono (voice = 1) is a first-class musical mode, not merely the floor.** It unlocks classic mono-synth behavior — **glide and the one-voice form of legato** (the keyboard strip's voice count, Legato and Glide controls, §4.7; one voice reads "1 (Mono)") — directly relevant to the psy-bass focus (§5). Addictive **follows the established mono/legato/glide module** other synths use rather than inventing one (the §1 "adopt the common language" principle applied).
- **Per-voice vs. shared modulation** is a *per-source* choice, not a voice-model-global one — see §6.1 (per-voice default; shared, or free-run/host-sync LFO modes, for global movement).
- **The per-voice VCA is the protected anchor AHDSR (RD2, §6.1):** the always-present amp envelope is per-voice-scoped and cannot be removed to a VCA-less state — the voice model always has an amplitude shaper.
- **UI home for the performance controls = the keyboard strip (§4.7 I17):** voice count, legato, glide, and the pitch/mod wheels are surfaced *only* on the always-on keyboard strip; the underlying voice-model state remains global (the strip is the single editing surface, not a separate copy).
- **MPE:** planned as a future layer *on top of* the stable polyphony system, **not v1** — a significant per-note-expression subsystem, while standard MIDI + DAW automation covers v1; MPE is additive later, not a v1 rearchitecture.
- **Voice count × unison** interacts with the OPEN unison-placement question (§5): whether "8 voices" means 8 notes or 8 note-slots that unison multiplies is unresolved — flagged there, not decided here.

---

## 8. Global Scale System — **LOCKED (S1–S5, 2026-07-18)**
*Design settled via grilling (records S1–S5 in `docs/plans/2026-07-17_codebase-cleanup.md`). Resolves the former §23 "global key/scale concept" open item — a shared source of truth that multiple consumers (keyboard scale marker §4.7, per-oscillator scale/key-lock, arp quantization, the scale-repeater effect, Random Pitcher) all need.*

**Distributed ownership + a broadcast action, not global state (S1 — revised the "single global state" model).** There is **no continuous global scale *state*.** Each scale-related component **owns its own** user-facing settings (key, scale, mode, plus whatever else it needs). Scale components form a **family sharing a base parameter set** (at minimum key / scale / mode) with component-specific params layered on top (e.g. arp quantization's semitone/octave offset) — the same shared-base + extension shape used across the plugin. **"Global scale" = a one-shot broadcast *action*:** a global menu option **sets all active scale components** to a chosen combination of the shared base params at once, then each stays **independently editable** afterward — emulating a global scale while allowing per-component divergence (the intended usage pattern). *Why action-not-state:* it matches the intended workflow (set everything, then tweak individuals) without a persistent global widget, and stays consistent with the plugin's domain-state model. *Accepted consequence:* a scale component added *after* a broadcast doesn't auto-inherit it (there's no state to inherit) — the user re-broadcasts. *Rejected:* a single global observed scale-state every component reads — it would fight per-component divergence.

**Broadcast action — global preset-menu home (S2).** Lives in the global header preset browser's menu (where global randomization lives too), as a "Broadcast Scale" submenu — no persistent global-scale widget (S1). A **single global action across the whole family** — no per-component-type targeting UI; the rare "only the oscillator tunings, not arp/keyboard" case is handled by editing those components individually (S1). **Per-param broadcasts** (key / scale / mode) are simple submenu selections (pick a value → it broadcasts), built on `MenuFolderComponent` with "don't close on select" so you can broadcast key→scale→mode in one visit. **"Set all"** doesn't resolve in the menu — it opens a **popup** with key + scale + mode selectors together and automatic keyboard focus (the recurring auto-focused-popup pattern).

**Data model — non-automatable domain state (S3).** Each component's key/scale/mode is **non-automatable domain state**, serialized in the preset's domain-state ValueTree (like effects-patch internal state and randomization locks) — consistent with treating discrete/structural choices as domain state, and keeping §16's tight budget for actual sound params. Both the broadcast and per-component edits mutate domain state → covered by R7's "undo spans domain state." *Future additive promotion (not a rearchitecture):* specific components may later expose specific scale params as automatable — the concrete case is the **arp** needing automatable scale params to follow a user-established chord progression; scale-as-modulation-target is a future option too (treat like bypass — modulatable-only).

**Scale content — interval-list, 12-TET for v1 (S4).** Scales are modeled as **interval lists (cents-based)**, not a hardcoded 12-TET table — so custom scales and microtonality drop in later with no data-model change (the additive Overtone engine is well-suited to microtuning, synthesizing partials directly). **v1: standard 12-TET scales only;** custom scales and microtonality deferred post-v1, and future custom-scale loading should use the standard **Scala `.scl`/`.kbm`** formats (as Serum does), not a bespoke one. A consumer queries the model ("is pitch X in-scale? nearest in-scale degree?"); what it does with the answer (dim / quantize / tune) stays per-consumer.

**User model — orthogonal key/scale/mode with dual-labeled modes (S5).** **Key** = tonic pitch (C…B), *where*. **Scale** = parent **collection** (Diatonic default, Harmonic Minor, Melodic Minor, Major/Minor Pentatonic, Blues, Whole Tone, Chromatic), *which interval set*. **Mode** = **rotation** within the collection (which degree the tonic sits on), *which rotation*. These are genuinely orthogonal: "C major" = C·Diatonic·Mode 1; "D Dorian" = D·Diatonic·Mode 2; "A minor" = A·Diatonic·Mode 6. **Vocabulary bridge = dual-labeled Mode entries** — the Diatonic mode list reads **Major (Ionian)** · Dorian · Phrygian · Lydian · Mixolydian · **Minor (Aeolian)** · Locrian, so a scale-thinker picks "Major"/"Minor" and a mode-thinker picks "Dorian"/"Lydian" from the *same* control, each reading the label they know. *Why this over the industry-standard flat single-scale list (Serum/Ableton):* the flat list is simpler with zero overlap, but it discards the orthogonal 3-param structure and makes the S2 broadcast non-granular (you couldn't broadcast "just the rotation"). Scale is the "advanced" axis (beginners leave it on Diatonic). Mode is a **dependent list** repopulated by Scale (Diatonic 7 named; Harmonic/Melodic Minor 7 obscure → numbered; Pentatonic 5; Whole Tone/Chromatic effectively 1 → Mode disabled). *Broadcast edge:* if a broadcast "mode" doesn't fit a component's current scale, **no change** is applied to that component's mode (cleaner than silently clamping to something unrequested).

*Related-but-separate open item:* the **A4 = 440 Hz tuning reference** (currently hardcoded via `juce::MidiMessage::getMidiNoteInHertz()`) is not covered by this scale pass — it stays open (§23).

---

## 9. Manual System — **LOCKED (MAN1–MAN15, 2026-07-18; implementation design and MAN4 revision 2026-10-04)**
*Design settled via grilling (records MAN1–MAN15 in `docs/plans/2026-07-17_codebase-cleanup.md`). Two surfaces — an in-context **manual-mode tooltip** and a **full manual** — plus a three-tier expertise axis. Supersedes the earlier per-header manual-button design (see the reconciliation flags in MAN8/MAN11/MAN12; the `docs/conventions.md` reconciliation is already done).*

**Single source, two presentations (MAN1).** One authored per-target "manual entry" holds all tiers; the tooltip renders the in-context target's entry, the full manual concatenates all entries. Matches the plugin's config→skin/command single-source pattern and the effects "one effect, two presentations" shape.

**Hierarchical, component-tree-shaped (MAN2).** Each documentable component (anything owning a header) is a chapter with an **overview**; each parameter/control/sub-component is a **leaf** under it. The full manual is a depth-first walk. Maps 1:1 to the live component tree, the manual-mode click target, and the `docs/human-documentation/` mirror.

**Global expertise setting drives both surfaces (MAN3).** A single machine-wide **Beginner / Advanced / Expert** preference renders both tooltip and full manual at that level. The tooltip stays compact and carries an **escape link into the full manual** at the same spot. One control, no per-entry expand affordances.

**Cumulative content bands (MAN4 — revised 2026-10-04, reversing the exclusive bands).** Each level is an expansion of the one below — Beginner says a phrase or two, Advanced elaborates on it, Expert elaborates on Advanced — and a level renders its own band plus every band below it, in the tooltip, the viewer and the PDF alike. *Why:* it makes every surface read like a manual, with each element's three bands as consecutive paragraphs under one heading. *Rejected:* exclusive bands (the 2026-07-18 choice, so experts skip basics), which the developer reversed because the levels are written to build on each other.

**Monotonic coverage + content-driven highlighting (MAN5).** The **set of documented elements is non-decreasing with level.** L1 covers every obvious/face-level parameter (omits nothing obvious); higher levels **add** coverage of things a beginner isn't shown (dropdown-hidden options, deeper settings), and the **constants-altering system is Expert (L3) exclusive.** In manual mode at a given level, **only elements with content authored for that level highlight / are clickable.** Because coverage is monotonic, an Expert never finds an obvious param uncovered and a Beginner never sees a constants control — so no per-entry fallback is needed. **→ new `conventions.md` rule** (already recorded): higher levels must cover at least every element the levels below cover; constants are Expert-only. (Content per element still differs by level per MAN4.)

**In-plugin Markdown canonical + generated PDF (MAN6 — settles the PDF-vs-`.md` open item).** Content authored as `.md` under `res/manual/**` (canonical single source), rendered **in-plugin** (full-manual viewer + tooltips). A **PDF is generated from the same `.md`** via offline dev tooling (a `scripts/` step, e.g. pandoc), so it's not separately maintained and the plugin binary carries **no runtime PDF dependency** (§19-friendly); the PDF ships as a static download. Consequence: the `.md` must stay clean/structured (headings, level sections, TOC) to generate well.

**L3 = mathematical/algorithmic reasoning (MAN7).** L3 lets experts **reason about how the sound is formed internally, almost mathematically** — C++ excerpts welcome where they aid the explanation. Each internal **constant gets its own structured entry** (*limits* / *effect on inner functionality* / *resulting sound-design implication*). **→ flag:** when the configurable-constants system (§20 P4) is built, each constant should carry this doc metadata, and L3 sources from it. L3 may also link interface ↔ source, doubling as a **contributor-onboarding bridge** against the public repo — reinforcing §1's "seeing the code = deeper control over the sound." Authored as a **sibling to** `docs/human-documentation/` (different audience: producer sonic-implications vs. dev design-rationale).
*Refined 2026-10-05:* the Expert band explains code only where it shapes the sound, and otherwise carries sound-design tips, because nobody cares how a waveform view, a close button or the manual button is implemented. *Rejected:* the raw "what the code does" Expert drafts written first, which took the code-excerpt licence too literally.
*Revised 2026-12-04:* sound-design tips move to Advanced and Expert holds a parameter's range, default and sound-shaping internals, and an entry may stop after any band but never skip one, because some controls are simple enough that one Beginner line tells even an expert everything, and a reader at a skipped level would see nothing added. *Rejected:* every entry carrying all three bands.

**No always-on inline descriptor (MAN8).** The terse-most layer is L1; the FM/PM-style disambiguation lives in the **L1 manual entry** (via manual mode), not a permanent inline gloss. *Why:* most intermediate/expert users already know these distinctions, so a separate always-on descriptor system is too much complexity for too little gain. **→ reconciles the Mixer M2 wording (§6.2):** the dropdown shows the FM/PM/AM/RM *labels*; the explanatory prose moves fully into L1.

**Machine-global default + optional per-preset override (MAN9/MAN10).** The expertise level is a **machine-global user preference** (user-settings tier, like skin choice), set once via the global header's menu; **presets don't carry it by default.** A preset *maker* may **opt in** to bake a level into a particular preset — applied as a **transient overlay while that preset is loaded** that **never mutates the machine-global default** (re-init, or a preset without the setting, snaps back). Communicated by a **non-blocking, fade-out + click-to-dismiss notification** reading **"current preset alters:"** + a `from → to` list, **positioned component-relative** (below the relevant component's preset-browser selected-preset display — a component preset → under that component; a global preset → under the global browser). *Generalizes:* this "current preset alters: [from→to]" pattern can report any preset-carried non-default meta-setting. **→ flag:** the planned bottom-right notification system (§22.7) also needs this component-anchored variant.

**Manual mode = a single GLOBAL toggle; no per-header manual buttons (MAN11/MAN12 — revises the per-header convention).** One plugin-wide switch (global header) arms manual mode for the *entire* plugin. Component headers carry **no** manual buttons at all — the one manual button is the global header's latching toggle beside its menu button (settled 2026-10-04); per-component "jump to my chapter" is served by the tooltip escape link (MAN3) and the per-component preset menu (MAN13). **→ supersedes** the old per-header manual-mode button in `conventions.md` §204-207, `TODO.txt`, and the future-architecture snapshot (the `conventions.md` reconciliation is done). Headers now carry: preset browser, randomize (folded into the preset menu, R2), menu button.
*Partly reversed 2026-10-05:* the Overtone Generator and Modulation headers gain a manual button right of their preset menu button, styled and placed like the global one, that opens the viewer showing only that segment, because a Manual entry buried in the preset menu is too hard to find. *Rejected:* a second manual-mode toggle in those headers; manual mode stays a single global switch.

**One `.md` per component, UI-tree-organized, keyed by stable identifiers (MAN13).** `res/manual/**` mirrors the **UI component tree** (tabs → components → sub-components), *not* the `src/` layout (the manual's organizing principle is what the user sees). Each file = component overview + per-control blocks with level-delimited subsections. **Keyed by reusing existing stable identifiers** (a control's `ConfigKeys.h` key / APVTS param name) as the manual **anchor**, so a clicked live control resolves to `res/manual/<component>.md#<controlKey>` at the current level — no new naming system, and drift becomes detectable (unmatched key = missing entry; orphan anchor = stale entry). **Access:** "open manual" is an entry in the preset-browser menu (R2's menu) — a **component's** menu opens **its** chapter, the **global** header's menu opens the **full** manual. **In-doc imagery:** files embed small interface screenshots. **→ flag:** extend the `res/` binary-resource pipeline (today `.otf`/`.json` only) to include image types for manual assets.

**Phased, human-driven authoring (MAN14).** During development: author a **skeleton** (keyed stubs) and **capture inner-workings notes** while the code is fresh (raw L3 material, synergizing with `docs/human-documentation/`). Factory-preset phase: **harvest sound-design use-cases** from preset-making into L1/L2 "settings to try." Final authoring: polished prose once **sound-designer feedback is in.** *Supporting tooling (recommended):* an automated **manual-coverage check** — an agent-invokable sibling to the screenshot/null suites — uses MAN13's keying + MAN5's monotonic coverage to flag missing/dead/coverage-violating entries as a test failure, keeping the skeleton honest through the long dev→final gap.

**Manual mode intercepts — read-only exploration (MAN15).** While armed, controls **don't change value**; a click or keyboard-select surfaces the **tooltip** instead (a floating popup near the control, carrying the escape-into-full-manual link). Safe exploration, no accidental edits; exit manual mode (the one global toggle) to experiment.

**Implementation design (settled 2026-10-04 via grilling).**
- Scope: all infrastructure plus drafted entries for every current element; the per-preset level overlay (MAN10) waits for a real preset system.
- Anchors: a parameter or domain-state widget takes its ID as its anchor, every other documentable element gets an explicit dotted anchor string from its owner (stored in `juce::Component`'s componentID), and a chapter is the nearest anchored ancestor. *Rejected:* a derived tree path (a reorder silently repoints entries) and documenting parameters only.
- A domain-state array is one entry, never one per element.
- File format: `# Title {#anchor}` opens a chapter and holds its overview, `## Name {#anchor}` opens an entry, and `### Beginner` / `### Advanced` / `### Expert` open its bands. *Rejected:* pandoc fenced divs (pandoc-only syntax) and one file per level (scatters an entry across three files).
- Bands render as consecutive paragraphs with no level labels.
- Chapter order comes from an authored `res/manual/contents.md` nested bullet list, read by the viewer and the PDF script alike. *Rejected:* numeric filename prefixes and walking the live component tree, which the offline PDF script cannot see.
- Manual file names are unique across `res/manual/**`, since BinaryData flattens paths; `*.md` and `*.png` join the `res/` glob.
- Rendering is the plugin's own Markdown-subset renderer (headings, paragraphs, bold/italic, inline and block code in the Mono font, bullet and numbered lists, pipe tables, images, `#anchor` links) on skin colours and fonts. *Rejected:* `WebBrowserComponent` (WebView2 runtime dependency, ignores skins) and a build-time pre-render step.
- Manual mode is toggled by a latching button beside the global header's menu button and by F1 anywhere in the editor; Escape closes the tooltip first, then leaves the mode.
- While armed, one overlay outlines every element documented at the current level and strengthens the hovered one; undocumented areas ignore clicks, and a click on a panel's background opens that chapter's overview.
- View-changing chrome keeps working in manual mode — tab buttons, scrolling (wheel and scrollbars), every header's minimize button, floating-window title bars and resize grips, the manual viewer and the manual toggle itself — and its own entry is reached by Alt+Enter.
- *Revised 2026-10-05:* in manual mode a right-click anywhere only closes the open tooltip and never opens an entry.
- *Revised 2026-12-06:* chapters outline like entries, and a second click on the element whose entry shows closes it, because the Generate tab and the Mod Matrix page opened an entry with no outline and a second click reopened it (developer).
- In keyboard navigation, pressing Enter again on a stop whose tooltip is showing opens that entry in the full manual.
- Outlines of elements sharing one anchor under one parent merge into one, so a domain-state array outlines as one region. *Rejected:* a modifier that operates any control (Ctrl+click is already multi-select) and strict read-only (no way to reach another tab).
- The QWERTY keyboard still plays notes in manual mode, since a note is not a control edit.
- In keyboard navigation, Enter or Space on a stop shows its tooltip and adjust mode is unavailable.
- The tooltip is a fixed-width popup beside the control, growing to a capped height and scrolling past it, with an "Open in Manual" link at the bottom; clicking another element moves it, and opening the manual leaves the mode armed. *Rejected:* a resizable floating window and a level-scaled popup.
- The full manual opens in a floating window with the console's Detach/Attach into an OS window, remembered in settings, showing a contents sidebar beside the document scrolled to the requested anchor.
- *Revised 2026-10-05:* Detach sits in the floating window's title bar beside close, and only the detached OS window keeps a strip for Attach, since its native title bar takes no custom buttons. *Rejected:* a console-style menu button holding the entry.
- *Revised 2026-10-17:* every floating window carries one title-bar menu holding Detach, and every detached OS window a strip menu holding Attach, because it matches the menus the component headers already use. *Rejected:* the 2026-10-05 title-bar Detach button.
- *Added 2026-10-05:* a segment's manual button or menu entry opens the viewer scoped to that segment's chapters, while the global menu and a tooltip's "Open in Manual" open the whole manual.
- The global menu's "Help" entry becomes "Manual" and opens the full manual; the keyboard key list moves into a manual chapter, and `NavigationHelpComponent` is retired.
- The expertise level lives in `UserSettingsManager` and is chosen from a "Manual Level" folder in the global menu; there is no second selector in the viewer.
- A `manual.reload` console command re-reads `res/manual/` from the source folder on disk when it exists, refreshing any open tooltip or viewer; a shipped plugin always reads BinaryData.
- The coverage check is one `ManualCoverageTests` unit suite that builds a real editor, collects every anchor and fails on missing entries, orphan anchors, chapters absent from `contents.md`, non-monotonic coverage and out-of-subset syntax. *Rejected:* a Python script that would guess at what is on screen with a second parser.
- First content: a drafted Beginner band and a raw Expert band (what the code does, ranges, arithmetic) for every current element, with Advanced as a one-line placeholder.
- The PDF script (pandoc with the Typst engine, new dependencies) produces one PDF in which each element's three bands are consecutive paragraphs under its heading.
- The work is the sequenced plan set `docs/plans/2026-10-04_manual-1` … `manual-6`.

**Deferred/flagged:** full-manual **search** (deferred to the same `MenuFolderComponent` + search-field wave as the effects add-menu and preset folders); **localization** (a parallel `res/manual/<lang>/…` tree reusing the same anchors, with a generated PDF per language); **accessibility / screen-reader tie-in** (left separate for now — JUCE's built-in a11y supplies short labels; whether manual content ever feeds readback is undecided).

---

## 10. Accessibility — **LOCKED (2026-07-21)**
*The mechanics of §1's "accessibility is the same axis as workflow" principle, settled via the §1.2 "why" grilling pass. **Accessibility = workflow is treated as core plugin identity**, not a separate compliance track — so these features are built **early on purpose** (config-live-edit + keyboard-nav target the demo; screen-reader a valiant-effort V1), because building the substrate early means every component is **designed against it from scratch instead of retrofitted**, and it signals the commitment to alternative-workflow users up front. Each feature also doubles as a workflow win for sighted/mouse users (§1).*

### Build-early, not prepare-only (the anti-retrofit principle)
Unlike Section Separability's "prepare, don't build" (SEP1), accessibility is built **early and for real.** The payback is spread across every component yet to come: a component born with a declared focus-order and an `AccessibilityHandler` costs almost nothing, whereas the same coverage retrofitted across a large component surface is miserable. **→ roadmap note (for §2/§20):** the *same* logic applies to the **modulation system** — it demands significant per-component interface work (mod-target affordances, Mod-Matrix wiring), so sorting it early means components are designed for it from birth too. Recorded for the roadmap pass, not resolved here.

### Per-component contract
Every custom interactive component declares an **`AccessibilityHandler`** (role + current-value-as-text + actions) and its **keyboard focus children + order**, the same way it declares a config and a `randomize()` (§11 R5). Standard JUCE widgets get accessibility for free; custom-drawn components (draggable labels, `HarmonicEditor`, the patcher canvas, custom knobs) get *nothing* automatically, so this contract is what makes them reachable. Born accessible-ready beats bolted on later — the anti-retrofit principle applied per component.

### Screen reader — expose metadata, the OS speaks it
- **What it is:** the plugin **exposes accessibility metadata** (roles, values, state, actions) via JUCE's `AccessibilityHandler`; the **OS screen reader** the user already runs (Windows Narrator/NVDA/JAWS via UI Automation; macOS VoiceOver) does the speech.
- **Why this framing:** the plugin ships **no TTS engine** — its job is *describing* the interface accessibly, not *speaking* it. That is exactly why access "falls out of the same design" (§1): it's metadata on components being built anyway. Reference: `lib/JUCE/docs/Accessibility.md`.
- **Commitment:** a **valiant-effort V1 target** — genuinely pursued for v1, not gated behind it.

### Keyboard navigation — inward/outward, always-on (demo deliverable)
The **global** navigation grammar — not just spatial surfaces. Every container is a level you step *into* and *out of*; a flat panel is the degenerate case. *Why global:* one mental model everywhere is itself an accessibility + workflow win, and it fits the non-linear way sound design actually moves — jumping section to section, not stepping a linear tab-order.

- **Two rules, no special cases.** **Arrows** move selection *within* the current level; **Page Up / Page Down** move **outward / inward** (up/down a level). Right-hand-cluster keys, chosen for one-handed navigation.
- **Leaf = value adjust.** Stepping all the way inward *onto* a single parameter, **arrows adjust its value** (Ctrl = finer, per the global modifier rules); **Page Up** steps back outward. No separate edit-mode keypress — not re-binding "select" keeps the grammar to two rules; an enum and a continuous knob both just cycle their value on arrows. *Rejected:* a spacebar "enter edit mode" toggle (simpler to *not* change the selection key).
- **Visual two-state focus.** Because arrows mean different things at a container vs a leaf, the focus indicator must render **two distinguishable states** — "navigating among elements" vs "on a parameter (arrows change value)" — so the user always knows what arrows will do. A concrete skin requirement.
- **Linear Tab** (Tab / Shift+Tab) is a complementary option: linear traversal within the current level, alongside arrows — the standard accessibility grammar (Tab between widgets, arrows within one), so screen-reader users stay on familiar ground.
- **Always-on, no toggle.** Navigation reacts the moment keys arrive; the "current selection" is **seeded by the last interaction — mouse or key** — and keyboard continues from there (drag a knob, hit Left → focus lands on the param left of it). Whoever *has focus* handles keys, so a text-entry field still takes arrows for editing: always-on means navigable elements navigate by default, not that nav steals keys. *No on/off shortcut* (an earlier Alt+K toggle idea was dropped); a **main-menu entry survives purely as discoverability/help** — advertise the system, show the key scheme — for mouse users. Keyboard nav is thus *both* a necessity for those without a mouse and an option for those with one (§1 dual-purpose).
- **Where it's guaranteed.** **Standalone: guaranteed.** In a DAW: **best-effort** — reliably capturing plugin keyboard focus/shortcuts inside a host is famously host-dependent, so "depending on host support/configuration this may behave unexpectedly." Ableton is desired but not guaranteed; **full DAW coverage is explicitly not a priority** (flagged §23).

### Global modifier ruleset (plugin-wide, parameter-agnostic)
The three modifier keys carry **consistent meaning across every interaction**, not only draggable controls (mirrors `conventions.md`): **Ctrl → finer control**, **Shift → modulation-related**, **Alt → alternative action/tool**. One ruleset the user learns once and applies everywhere — the interaction-grammar analogue of §1's "industry-standard common language."

### High contrast — a few shipped skin files
Accessibility skins are **just skins** (§13) — no separate code path, the purest form of §1's dual-purpose claim (high contrast is the very surface an expert uses to re-theme). A **few preset skin files** ship (high-contrast light/dark + a colorblind-safe palette), surfaced under a **dedicated Accessibility section in the main menu** (alongside the keyboard-nav help entry). Being ordinary skin files, they double as **fork-able starting points**, not fixed modes.

### Patcher — every node always reachable
Every input & output node must stay **visible & keyboard-targetable regardless of zoom level** — the constraint that lets keyboard nav and the screen reader always reach a node even when the canvas is zoomed out, satisfied by the **auto-pan/zoom-to-focus** pattern (selecting a node pans/zooms the canvas to keep it in view; `conventions.md` keyboard-nav patterns). This constrains patcher layout and cable routing. (Patcher *cable-routing* by keyboard stays a far-future experiment; node-reachability does not.)

---

## 11. Preset System

### Scope rule
A component preset saves exactly what its own UI and audio code owns — nothing that crosses a boundary. Modulation assignments and mixer routing are relational and belong to the global scope only.

This rule applies universally: oscillator presets, effect presets, and modulator presets all follow it.

**Why ownership-based scope.** Two reasons converge: **portability** (a component preset must load into *any* lane/slot, so it cannot carry references to specific other components) and **undefined-behavior prevention** (a saved modulation whose required modulator type or target isn't present in the load context would break). Making each preset **self-contained to what its component owns** *solves a whole class of problems at once*, and the accepted cost — some relational data lost on granular saves — is worth it. Because the rule mirrors the plugin's other ownership hierarchies (§3/§5), the user can *understand* what a preset will and won't carry. **Accepted tradeoff:** a component preset is context-free — an oscillator preset won't remember an LFO that was on its pitch (relational → global only), consistent with R1.

### Global preset
Saves the full plugin state: all lanes, mixer routing, effects patch, modulation assignments. Lives in the global header preset browser.

### Component presets
Accessible from the header preset browser of each individual component (oscillator, effect, modulator). Portable — loading an oscillator preset into any lane works without broken references.

### Preset hierarchy — a modular three-tier system (component ⊂ section ⊂ global)
The preset system is deliberately **modular**: three nested scopes, each a valid preset, while still handling the basic global case gracefully.
- **Component presets** (oscillator, effect, modulator) — self-contained per the scope rule; portable into any matching slot.
- **Section presets (Generate / Mix / Effects)** — a middle tier capturing a whole section's *intra-section* state, recovering relational data a component preset must drop (a Mix preset carries mixer routing; an Effects preset is §4.3's whole-patch effects preset, generalized to all three sections). **A section preset doubles as a standalone plugin's *global* preset** — which §22/SEP6 already guarantees byte-for-byte, so this tier is *free*, not new machinery.
- **Global presets** — the full plugin state (all lanes, mixer routing, effects patch, modulation assignments); the simple, graceful default.

**The dream — author once, library flows (structure, not file-nesting).** Bigger presets do *not* embed smaller preset *files*; the section-partitioned tree (§8) is simply structured so components are **extractable**. So **factory content is authored once as globals, and component- (and section-) level content flows from it automatically** — and the same auto-extraction applies to *user* globals, letting a user build a **custom component library with zero manual organization** (a component's browser surfaces any global/section preset that uses that component type, duplicates numbered; user-content only).

**Modulation in a section preset — self-contained, because modulation doesn't cross sections.** There are no cross-section *signal* modulations (an effects-section signal never modulates a mix parameter); modulation is either a shared **modulator** assigned to the section's params or intra-section signal routing (the Mixer Matrix stays within Generate/Mix). So a section preset can **save exactly the modulation it needs** and stay self-contained. *Practical lean (user-testing-dependent):* in the **main plugin** a section preset likely should **not** open/include modulators (the shared Modulation Panel is already present globally), whereas in the **standalone section plugins** it should (there the section preset *is* the global preset). The final pattern is to be settled by user testing.

### Implementation design — **grilled 2026-10-23**
*Built by the five-plan set `docs/plans/2026-10-23_preset-1..5`; where this subsection disagrees with the text above, this subsection wins.*
- This set builds global presets and component presets for the Overtone Generator, the Modulation dock and each effect instance; section presets come later.
- A per-effect preset browser lives in the effect's pop-out window title bar, not on the canvas face.
- A Modulation dock preset carries the modulators only, never the assignments, so loading one leaves standing every assignment whose modulator it contains (§4.5 "Dynamic modulators").
- An effect preset carries the instance's own parameters, mode, option, EQ bands and DC filter, never its bypass, position or cables.
- Save As and Rename take the name inline: the preset-name field turns into a text field in place.
- The browser shows an asterisk after the name once the owned state differs from what was loaded or saved.
- Canvas pan/zoom, effect face positions, the LFO grid and snap, the keyboard highlight scale and the two wheels are saved but never mark a preset modified (developer, 2026-10-24).
- Each browser's menu offers Save, Save As, Rename, Delete and Show in Folder; Delete asks in a centred popup over the dimmed window, replacing a one-entry confirm submenu the developer found a strange usage pattern (2026-10-24).
- Preset files live under `Documents/Addictive/Presets/<Global|Overtone|Modulation|Effects/<Type>>/` as packed binary XML with the `.addictive` extension.
- A Save As or Rename onto an existing name numbers the new file (`Name 2`, `Name 3`), the same duplicate rule as the extraction dream above.
- The unit-test cap rose to 58 for `PresetLibraryTests` (developer, 2026-10-23).

### Randomization — **LOCKED (R1–R7, 2026-07-18)**
*Design settled via grilling (records R1–R7 in `docs/plans/2026-07-17_codebase-cleanup.md`), replacing the earlier "there should be a button" placeholder. This is the **randomize feature** — distinct from the "random" modulation sources (random gater / signals / pitcher, §22.6), which are separate modulation sources. R8 (the actual mode list per component type) is deferred until those components exist; the candidate lists live in §22.6 and below.*

**Shared framework, per-component extension (R1).** Randomization is base functionality in a shared framework (mirroring `BaseComponent` + per-component specialization — the same "shared widget shape" convention used across the plugin), **not** bespoke per component. Every randomizable component gets **two universal base modes** free: (1) **randomize parameters** (sample the component's own params, respecting locks) and (2) **load a random preset** (from the component's own browser). **Component-specific modes layer on top**, declared per component type (e.g. the global modulator header's "reassign modulators / keep modulators / randomize both / load random presets for all"). The seam is a `Randomizer`-style contract: a component declares *what modes it offers* and *how each mutates its own owned state*. Every mode operates **only on what the component owns** (the §11 scope rule) — a component's randomize never touches modulation *assignments* (relational/global); only the modulator header's own modes may, since it owns them.

**Triggered from the preset-browser menu, not a standalone button (R2 — revises the old per-header button).** Randomization folds into `PresetBrowserComponent`'s existing menu button, in a **"Randomization" subfolder.** *Why:* it's preset-adjacent (load-random-preset is a preset op; randomize-params yields a fresh unsaved state like a load does), it's mode-based so it needs a menu anyway, and it declutters the header by dropping a button. **Fast-repeat gesture** (the "smash randomize repeatedly" workflow) is solved by a dedicated pattern: clicking a randomization mode **does not close the menu**, so you can re-click it rapidly — a new opt-in "don't close on select" capability on `MenuItemComponent`. The subfolder makes randomization another consumer of the not-yet-built `MenuFolderComponent` (shared with the effects add-menu and preset folders).

**Locks — per-component default + per-parameter override (R3).** Locks are **primarily per-sub-component** (e.g. `TuningComponent`, `HarmonicEditor`, planned `Output`/`Scale` components), with the boolean **owned by the parent** (`OvertoneComponent` owns its sub-components' locks). **Per-parameter overrides** exist for specific cases — purely-visual/non-sound params (zoom, slope) that would be strange to randomize, and future single-param needs (a filter locking its *type*). A lock is a **simple enable/disable toggle** — pure domain state, no automation/modulation/MIDI (only mouse + keyboard). Padlock icons are **always visible** (which itself signals keyboard-reachability — you can Tab to them), directly clickable, grey (`Foreground_*`) when unlocked and `Color_1` when locked. *Rejected:* a separate "lock mode" — always-visible padlocks are clearer and self-advertise keyboard access. *Layout implication:* every sub-component (and each individually-locked param) reserves space for an always-visible, keyboard-navigable padlock.

**Reach — two modes, Randomize vs. Vary (R4).** **Randomize** draws each unlocked param fresh from its full range ("surprise me"); **Vary** nudges each a bounded distance from its current value ("explore around this"). For v1, **Vary is a submenu of discrete preset amounts** (a few `Constants.h`-backed % values), each using R2's "don't close on select" for rapid re-firing. *Deferred:* a continuous 0–100 % amount via a **slider embedded inside a menu item** — recorded as a third menu-system capability (host arbitrary child components in a menu item) alongside "don't close on select" and `MenuFolderComponent` nesting.

**Intelligence — per-param distribution hints + a per-component `randomize()` override, no central engine (R5).** Each param carries a **distribution hint** declared alongside its range (the Chapter-4.1 parameter-property pattern): uniform (default), logarithmic/skewed (freq/time), discrete/choice (enums), or scale-snapped (pitch — gated on §8's global scale). Multi-param/context-aware correlation lives in a per-component **`randomize()` override** (this *is* R1's "how each mode mutates its own state" seam) — a virtual method defaulting to the independent per-param draw, with correlated logic added imperatively per component only where needed ("uniform is just the default body of the hook"). *v1 overrides:* the filter effect (draw filter type first → type-conditioned frequency distribution — high-pass draws lower, low-pass mid/high) and scale-snap where a scale component is active. *Accepted trade:* this intelligence is imperative per-component code, not a user-editable declarative DSL — rejected as a large system for speculative benefit.

**Global/whole-plugin randomization — composition + a signal-flow validation/repair pass (R6).** The global header preset browser gets the same randomization menu. Whole-plugin randomize is **composition**: iterate every lane/effect/modulator and invoke *its own* `randomize()`, respecting all locks (per-component locks apply at lane/effect/modulator granularity too, owned by the global container). **Global-only relational modes** (shuffle modulation assignments, randomize mixer routing, "reassign modulators / keep modulators") can only live at global scope, since they act on relational state. Randomization is thus a **tree of calls/rules** (global → component → sub-component → param) with rules attachable at each level. **The global level runs a context-aware validation/repair pass after composing children** — the developer's key addition to combat chaos: **sonic** chaos (it sounds weird) is *accepted* (that's the point), but **structural/signal-flow invalidity** is *caught and repaired.* Checks: every effects-patcher path reaches an actual output; all oscillators route to the mixer; all mixer outputs are used; no single element fully silences the chain (gain-at-0 / mute / bypass killing the only path). Reuses branch-14's authoritative-domain-model connectivity/cycle-check; repair re-routes/un-silences as needed. A full "musically valid" validator is explicitly **not** built — validation is connectivity/signal-flow level only.

**Status 2026-12-06 — built for effect instances** (Randomize, Vary 10/25/50 %, Random Preset, in the window's preset menu and the face's header right-click, developer's choice of both), with Mix and output levels held and no locks or undo yet; *rejected:* the window menu only, the face menu only. Generators followed the same day, moving harmonic levels and phases, the locked card and the occupied inserts (developer); *rejected:* filling the chain, harmonics only, and R3 padlocks now. Every modulator card followed, the Amp Env fully, from each card's right-click menu (developer); *rejected:* holding the Amp Env's sustain, and LFOs and envelopes only.

**Undo & determinism (R7). Every randomize invocation is **one atomic undo step** (roll → single Ctrl-Z → prior state → roll again; each "don't close on select" repeat is its own step, so you walk back through dice rolls one at a time). The undo transaction **spans both APVTS params and non-APVTS domain state** in one boundary (global randomize touches routing/assignments; overrides touch owned domain state) — otherwise undo half-reverts and desyncs the authoritative model from the graph. *Broader flag:* **any** domain-state-touching op needs this same APVTS-plus-domain-state coordination — carry it to the undo-architecture design. **No user-facing seed/determinism** (fresh each roll; a seed can be injected at the internal RNG boundary only if test reproducibility ever needs it). *Interface:* a **single global undo/redo button pair** in the header next to the preset browser, confirming a **plugin-wide single undo stack** (not per-component).

---

## 12. Serialization

**Organizing principle: format follows the consumer.** The format choices below are one principle, not three arbitrary calls — the format is chosen per *who reads/writes the file*, which is exactly why presets (machine-persisted → JUCE-native XML, packed to binary) and skins (human-authored → JSON) differ, and why that difference is *not* an inconsistency to reconcile. Test fixtures straddle: preset *data*, but plain-text XML so a developer can hand-author and git-diff them.

*Format stays swappable behind the `PresetSerializer` boundary* (§8), but the only clear motivating benefit — usability for users who want to **AI-/code-generate** the files they consume — is a clear edge case, making it a very-late-stage option rather than a near-term goal.

**User files live in the Documents folder, by industry standard** (the §1 "adopt the common language" principle applied to file location) — presets, skins, and other generated files sit where producers already expect a plugin's content.

*Dream (aspirational, user-content only; detailed in §11):* a saved **global** preset could expose its embedded components as **local/component presets directly from the global file** — a component's browser also surfacing globals that use that component type (duplicate instances numbered), with no separate per-component save. The nested/section-partitioned tree (§8) already makes the data extractable; flagged for the §11 preset design.

- **Presets:** JUCE's standard XML serialization, not JSON — decided during the testing-system
  grilling session (`docs/plans/2026-07-04_testing-system.md` §3) once `getStateInformation`/
  `setStateInformation`'s natural, already-idiomatic mechanism (`apvts.copyState()`/`replaceState()`
  via `copyXmlToBinary`/`getXmlFromBinary`) turned out to be a better fit than inventing a JSON
  round-trip. Two container flavors of the same underlying data: **packed binary XML** for real
  user-facing persistence (DAW session save/reload, and eventual factory/user-saved presets — opaque
  is fine, nobody hand-edits these) and **plain-text XML** for test fixtures specifically (needs to
  stay human-readable/git-diffable for a developer authoring test cases by hand — the same reasoning
  that originally motivated JSON here, just realized through XML instead).
- **Release:** presets already use the binary-flavored path above at dev time; no format switch
  needed at release the way a separate dev/release split would imply.
- **Test files:** the *test-case* JSON (`{tests: [...]}` — see §15) stays JSON; only the *preset*
  each test case references is XML (see above).
- **Skin files:** JSON (same format, same validator)
- **Command syntax** (see §14): dot-path config edits produce the same JSON a skin file would contain

**Resolved (2026-07-05):** skins/commands staying JSON while presets use XML is fine as two separate,
deliberate answers, not an inconsistency to reconcile — §13/§14 don't need changes. If a JSON-based
preset format is ever wanted later after all (e.g. to unify with the skin/command surface), the
`PresetSerializer` (`docs/plans/2026-07-04_testing-system.md` §3) already exists specifically to
encapsulate the format behind its own interface — adding a third read/write pair alongside the
packed-binary and plain-XML ones is additive, not a rearchitecture.

**Version-gating (LOCKED 2026-07-18, Mixer M6).** Presets are **not** retroactively compatible across
plugin versions. Each preset carries a **version stamp**, and loading a preset from a **newer** version
than the running plugin is **blocked outright** rather than attempted (a newer preset may reference more
buses/slots than this version pre-allocates → undefined). Accepted deliberately as the trade for being
able to freely grow structural maximum-constants (bus/slot counts, §16) between versions. See glossary
"Preset version-gating".

**Section-partitioned tree — SCRAPPED 2026-10-23 (was SEP6).** A preset stays the APVTS tree plus the domain-state node, because the developer said the format itself does not matter to them and that shape already does what is needed. **What survives is the stamp:** every preset carries a format and plugin-version stamp from day one, in the developer's words because *"it will help us parse old presets in the future if we need to."* The rejected option was the per-section `<Generator>`/`<Mixer>`/`<Effects>`/`<Modulation>` subtrees, and with it the free byte-identical cross-portability to a derived plugin.

---

## 13. Skin / Config System

**Why expose the full config surface (not just colors) — three reasons stack, none of them "because it's free":**
- **Developer convenience in later-stage interface design.** Retuning the interface through config — and *live*, via the command system (§14) — speeds up interface work as component count grows (a §16-priority-stack payoff).
- **A real user-customization feature.** Users can make the plugin *their own* and influence look-and-feel more granularly than colors alone — a deliberate feature, not a side effect.
- **Cheap given infrastructure being built anyway.** The command system is being built to alter configs (and eventually some `ParameterConfig` entries), and its **validator has to exist regardless**; once both exist, letting the *skin* system drive the same full surface is nearly free. Skin file, live commands, and high-contrast (§10) are thus **three consumers of one validated surface** (single-source, like §21 and effects' "one effect, two presentations") — authoring a skin ≡ typing commands, and high-contrast is just a specific skin.

**Where the edges are (two honest limits):**
- **Positioning/layout is *not* expected to be config-captured.** Sizes and style (colors, fonts, padding, icons, the `std::optional<int>` fixed sizes, layout flags) are in scope; *absolute component positioning / relayout is not* — layout stays computed by the layout system (parents' `resized()` + `layoutRow()`), because config-declared positions would bring too many edge cases and bugs for the benefit. Skins re-style; they do not re-architect the layout.
- **OPEN — no clear "what goes where" map yet.** The boundaries between *hardcoded* values, *graphics configs* (skinnable), *`Constants.h`* (structural maxima), and *`ParameterConfig.h`* (parameter definitions) are not yet defined — needs a dedicated pass before these systems are built out.

- Skins expose the **full config surface** — not just colors, but all config fields (sizes, padding, fonts, layout flags, icon sets)
- The skin file format and the command system (§14) expose the **same surface** — authoring a skin manually produces the same result as typing commands live
- A **shared validator** catches obviously broken values (negative sizes, missing required keys) and is applied to both skin file loading and command parsing. Reference: a Python validation project from the developer's workplace.
- **High contrast mode** = a hardcoded skin loaded via the standard skin load function — not a separate system

---

## 14. Command System (Logging Window)

**Why a text console (favored, not fully locked).** The configurable-constants surface spans a wide range of value types and input styles — colors, sizes, floats, enums, strings, booleans, file paths. A **text console is the easiest single interface that covers all of them uniformly**, rather than building a bespoke GUI control per type; that breadth is the main reason it's favored. Other input methods were considered, so this is a **lean, not a hard lock** (revisable by user testing, per the intro). It is explicitly **expert-facing** — meant to let experts execute advanced functionality (the §1 Expert tier), not only a developer backdoor.

**Why it's the developer's cockpit, and P1.** Logging and commands share one window because both are debugging tools: the **log** surfaces plugin activity/errors — critical *inside a DAW*, where attaching a debugger is awkward — while the **command input** drives changes and reads results back in the log. It is **priority 1 (§20)** because it unblocks everything downstream — live config editing (fast interface iteration), UI testing, DAW debugging — and it is the *live* front-end to the same config/skin surface skins author statically (§13), sharing that surface's **validator** as its guardrail (a real concern once shipped to experts).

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

### 14.1 Demo design — **LOCKED (grilled 2026-09-30)**
- **Window:** opens as its own OS window by default, with an option to switch it to an in-editor floating window, and the OS-window capability is built generic so oscillators and other panels can reuse it later; switched through a Detach/Attach entry in the console header's menu.
- *Revised 2026-10-17:* Detach and Attach leave the console's own menu for the title-bar menu every floating window now carries.
- **Lifetime:** the window closes with the editor and remembers whether it was open; the log history lives processor-side so reopening shows everything logged meanwhile. *Rejected:* a window outliving the editor, because it means UI owned outside the editor.
- **Per-instance logs:** each processor owns its history, and entries from process-global code (`ConfigFactory`, `ColorManager`) are copied into every instance's log. *Rejected:* one shared, instance-tagged log.
- **Levels and history:** Debug / Info / Warning / Error, held in a ring buffer whose size is a configurable constant; the header menu's Log Level submenu filters display, never capture.
- **Layout:** a header with a menu button, a read-only selectable log in JetBrains Mono, and a command field with a square send button, because the evenly spaced row read as unintuitive. *Rejected:* a custom-painted terminal with its own selection, since a read-only text editor brings scrolling, selection and copy.
- **Audio-thread logging:** allowed, through a lock-free FIFO of fixed-size entries (a string-literal template plus up to two numbers, formatted when the message thread drains them, since the CRT's number formatting is not guaranteed lock-free), with overflow dropped and counted; the demo logs sample-rate/block-size changes, preset loads, voice steals and NaN/Inf caught in the output block.
- **Disk:** memory only, plus a `log.save` command that dumps the history to a file. *Rejected:* an always-on session file.
- **Addressing:** `config.<Family>.<Key>.<field>`, because configs are stored per enum key, so one edit restyles every component using that key — in every open instance, since `ConfigFactory` is process-global.
- **Field reflection:** each config struct declares a static `describeFields()` member-pointer table (`Fields::member("height", &HeaderConfig::height)`), shared by the console, skins and the validator. *Rejected:* X-macro field lists (errors land in macro expansions) and ValueTree-backed configs (every read becomes an untyped string lookup).
- **Enum names:** a Python script parses `ConfigKeys.h` into a generated name table, rerun by a CMake custom command whenever that header changes. *Rejected:* X-macro enums, `magic_enum` (≤128-enumerator default range) and hand-written tables (silent drift).
- **Colours:** the palette is one more config family, `config.Color.Background_1 = #1A1A2E`; re-pointing a role stays a key edit on `config.StateColor.*`. *Rejected:* a separate `color.` family, and keys-only editing.
- **Validator:** a write must parse as the field's type (key names must exist in their enum), a table entry may add optional bounds, and a rejection logs an Error and leaves the value untouched. *Rejected:* mandatory bounds on every numeric field.
- **`repaint`:** re-lays out and repaints the whole editor, since layout fields do nothing without a layout pass.
- **Skins in the demo:** `skin.load` / `skin.save` / `skin.reload` ship with the demo so live edits persist. *Rejected:* a `config.diff` copy-back workflow.
- **Skin format:** one file holds the palette and every config family, storing only fields that differ from built-in defaults and loading as an override pass, like `ColorManager::loadFromString`.
- **Skin folder:** `Documents/Addictive/Skins`, the user-content folder presets and test renders will join; `settings.json` stays in AppData and remembers the last loaded skin, applied at startup; a full reference `Default.json` is installed there when missing, saving over it is refused, and `skin.load Default` resets to the built-ins rather than reading it.
- **Input aids:** Up/Down recalls history and Tab completes the current dot-path segment or a value after `=`; several candidates float in a scrollable list above the field; inside the field Tab completes rather than traversing, and F6/Escape leave it as they leave any floating window.
- **Discovery:** `help` and `config.list <prefix>` ship with the demo.

---

## 15. Null Testing System

**Why null testing, and what it is today.** Null testing is the **DSP regression safety net** — render audio from a fixed preset + note and compare against a stored baseline, catching *any* unintended change to the output automatically. It is the audio-domain twin of the screenshot regression tests — together a **two-axis (sound + look) regression system** that makes fearless engine refactoring possible for a long-term solo project (you cannot manually re-verify every sound after every refactor). It uses a **separate, batch-automated, agent-invocable C++ binary** (`Addictive_Tests.exe`, shared with the screenshot suite) rather than a Python tool *because it must exercise the real plugin DSP* — a reimplementation would test the wrong code.

**Scope today: a proof-of-concept static parameter-analysis tool.** It currently validates static rendering, and the automated workflow the project has lately revolved around leans on it. **Hoped-for later:** testing effects on basic waveforms, and interactions with modulation. **Known automated-testing gaps (flagged, not short-term needs):** it does *not* exercise host automation being sent, nor future MIDI CC / MPE.

**Settings/preset separation → modularity as a pattern to propagate.** Splitting the user-settings file (oversampling, etc.) from the preset lets tests **recombine different settings modularly** (and drives the `--all` matrix mode). This modular-separation approach is an explicit **goal for future systems to follow**, not just a test-harness detail.

Separate binary from the plugin. Batch automated — runs all tests in sequence without manual intervention.

**Test case format (JSON) — updated per the testing-system grilling session
(`docs/plans/2026-07-04_testing-system.md` §7), see that plan for the full rationale:**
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

Each test now references a **plain-text XML preset** (not JSON — see §12) and a separate **JSON
user-settings file** (oversampling factor and similar user-scoped, non-preset state), rather than
one shared top-level `"preset"` field for the whole file. This also enables an `--all` bulk mode
that matrix-expands every preset against every settings file, beyond hand-authored explicit cases.

Implementation language: C++, as part of the shared `Addictive_Tests.exe` console app (see the
testing-system plan) — not a separate Python-only tool.

---

## 16. Parameter Pre-allocation Strategy

**Problem:** dynamic signal chains can't expose parameters to the DAW because the host needs parameter counts at plugin instantiation.

**Solution:** pre-allocate all parameters at launch based on fixed maximums.
- Oscillators: **8 slots** × (all parameter types for each oscillator type)
- Modulators: **32 slots** × (all parameter types for each modulator type) — **superseded 2026-10-31** by a per-type instance cap (8); see §4.5 "Dynamic modulators".
- Effects: **64 slots** × (all parameter types for each effect type) — **superseded 2026-10-16** by a per-type instance cap (8) with each instance's own named parameters; see §4.3 "Demo slice".

All limits are driven by **single constants** defined in one place (`Constants.h`). Changing a constant propagates everywhere; nothing is hardcoded in multiple spots. Two of these constants each drive **multiple UIs at once** and must be understood together: the **oscillator-count constant (8)** is simultaneously the OSC-tab lane cap *and* the Mixer Matrix **source-row** count (§4.1 I13 / §3), and the separate **output-bus constant (8)** drives the matrix output columns, the Output Mixer strips, and the patcher's Audio-In effects (§6.2 M6). Both feed the constant-driven-dynamic-UI principle — the surfaces they size rebuild automatically when the constant changes.

**Why pre-allocate to maximum — and what it trades.** VST3 fixes a plugin's parameter count at instantiation, so *creating parameters on demand is simply not available* — pre-allocation is not the clever option, it is the only honest one for a dynamic signal chain. The payoff is large and singular: **every potential control is a real, always-live DAW parameter from launch — instantly automatable, with no per-parameter "enable automation" step** (the §3 workflow win). *Rejected alternatives:* a small **generic-assignable-macro** set (breaks §3's 1:1 tab↔param legibility and the every-control-automatable promise) and **exposing only active params** (fragile automation across topology/preset changes). *Explicit non-goal:* automation staying bound **across a preset switch** is **not** designed for — likely undefined behavior, handled at most by a **warning popup**, never an intelligent remapping system (the plugin's standing "simple + honest limitation over a clever system" pragmatism); the only mapping guarantee is stable **creation-order** naming (OPEN #2).

**The maximums (8 / 32 / 64) are generous, `Constants.h`-driven, growable bounds** (§12 version-gating), sized so you would rarely max them in practice but with **headroom for advanced techniques** — complex effect stacks, and long modulator chains where modulators trigger or alter *other modulators'* parameters (meta-modulation, which the fully-composable modulation router allows). The 8-lane count is reasoned separately (§3).

Inactive slots register parameters with the DAW but hide them from automation views until populated. (this last bit needs to be checked, I believe the parameter just registers once and is always visible to the DAW)

**OPEN (research required before building):**
1. ~~DAW parameter count limits — **the primary risk**~~ — **no longer this design's primary exposure, as of 2026-08-28.** The risk was never about the fixed controls; it was about bulk array data, and that data has left the APVTS. The registered parameter count fell from **1,038 to 14** when the three per-harmonic arrays became domain state — 1,024 parameters, 98.7% of everything the registry held, for values no host was ever going to automate. The Ableton figure below is no longer even reached: at 14 parameters the plugin now sits *under* the ~200 threshold it was previously assumed to exceed "regardless".
   - **The question is not closed in general, and must not be read as closed.** What bounds the count from here is **insert parameters** — 5 inserts × their params × 8 slots, pre-allocated (§22.8's second ⚠ names the same figure from the nesting side). That is a real budget and it is the one to verify against; it is simply a much smaller number than array data was, and it is made of parameters a producer genuinely automates. The original text is kept below because its reasoning about host behaviour still applies to whatever count is eventually shipped.
   - *Original:* DAW parameter count limits, along **two axes: host UX inconsistency *and* performance.** Many hosts handle large param counts differently (e.g. Ableton switches past ~200 params to a "move-the-knob-to-reveal" configure mode); verify major DAWs (Ableton, Logic, Cubase) handle the full count **gracefully in both UX and performance.** The whole strategy's payoff is contingent on this holding.
   - Researched 2026-10-16 for the effects set's ~1,840 parameters; see `docs/overviews/2026-10-16_daw-parameter-limits.md`.
2. Per-slot parameter naming convention — stable unique names like `OSC1_Overtone_Harmonic3_Volume` need to be designed once and frozen
3. Verify `ParameterRegistry` can scale to this model before building the full skeleton

---

## 17. Section Separability — **LOCKED (SEP1–SEP8, 2026-07-18)**
*A cross-cutting architectural principle settled via grilling (records SEP1–SEP8 in `docs/plans/2026-07-17_codebase-cleanup.md`), emerging from Mixer M3. §19 today only says "VST3 only during active development" — this adds the principle that the three major sections must stay carvable into standalone plugins. Framing: **v1 and the next few stages do NOT build separate plugins**, but no convention may be introduced that makes delivering them later needlessly hard.*

**Prepare, don't build (SEP1).** Separability is a binding *design principle*, not a scheduled product. The obligation is purely negative-plus-preparatory: don't foreclose it, and actively prepare a seam **when the relevant section is being built/refactored anyway** — nothing is paid speculatively (the future-proof-over-locally-simplest stance).

**Products — three carvable plugins + shared modulation (SEP2).** **Generate, Mix, and Effects** each ship as a standalone plugin. Each derived plugin = **its one section tab + the shared Modulator Panel (§4.5) + the Mod-Matrix tab (§4.4)** (+ a possible shared global-settings page if the preset-menu blooms enough to warrant one). **Modulation is shared infrastructure present in every plugin, not a carvable section.**

**Standalone mixer = AM/RM only, as its identity (SEP3 — resolves M3's FM/PM coupling).** FM/PM intrinsically reach into a destination oscillator's phase accumulator (§6.2 M2/M4), which a standalone mixer on external DAW audio can't provide. Accepted head-on: the mixer plugin offers **routing + AM/RM only**; FM/PM live solely in generator-bearing plugins. The matrix mode-set is a **compile-time definition per target** (full FM/PM/AM/RM vs. AM/RM-only), no runtime capability negotiation. FM/PM is thus the **archetypal severable cross-link** — a link that simply compiles out when the generator section is absent.

**Cross-module modulation routing is combined-plugin-only (RD3 — the FM/PM generalization).** The general rule behind SEP3: **each separated plugin exposes only the modulation targets that live within its own module.** The concrete case that surfaced it is the anchor amp envelope (§6.1/RD2), whose two targets are *mixer input* (Generate-side) and *mixer output* (Mix-side) — a route that crosses the module boundary exactly the way FM/PM does (FM/PM needs oscillator phase (Generate) from inside the matrix (Mix)), so it too is a main-plugin-only capability. The deeper reason a standalone Mix/Effects plugin can't host a per-voice envelope isn't MIDI alone — it's the **absence of a voice system** (no per-voice state to attach one to); a standalone **Generate** plugin *keeps* a per-voice AHDSR but only with within-Generate targets, losing the Mix-side mixer-output target. (Cross-referenced from §6 modulation; §2's separability-principle line points here.)

**Composition — compile-time manifest, one shared core (SEP4).** One **shared core static library** (today's `Addictive` target grows into it) + N thin `juce_add_plugin` targets, each declaring a **compile-time section manifest** (main = all; FX = effects+shared; Synth = generate+mix+shared; Mixer = mix+shared). Per-target compile definitions gate tabs, mode-sets, param budget, and serialization schema — **no runtime section toggling, no code duplication.** *Bonus:* this sidesteps the VST3 synth-vs-effect category problem (`IS_SYNTH`/bus layout is fixed at plugin registration, so compile-time targets are the only clean answer anyway). *Open tension flagged for implementation time (not now):* if derived plugins link the full `Addictive` target they pull in all sections' compiled code, at odds with per-target subsetting — whether the core needs splitting into a genuinely section-less base is unresolvable until a second section exists.

**Parameter budget — per-target subset, section-namespaced IDs (SEP5, refines §16).** `ParameterRegistry` **assembles its param list from the target's section manifest** (each compiled-in section contributes its own slot block) rather than from one hardcoded global list. **IDs are section-prefixed and identical across every target that contains that section** (an `FX3_…` slot means the same thing in the FX plugin and the main plugin) — which is what makes a section preset portable between them. Derived plugins expose only their own params to the DAW (no phantom slots); the **main plugin remains the superset** that actually stresses §16's DAW param-count limit.

**Serialization — SCRAPPED 2026-10-23, see §12; the paragraph below is kept as history only.** ~~Section-partitioned, ingest-what-you-understand (SEP6, refines §11/§12).~~ The state tree is partitioned into per-section subtrees (`<Generator>` / `<Mixer>` / `<Effects>`) + a `<Modulation>` subtree, each with section + version stamps (§12 version-gating). On load, a plugin reads the subtrees for sections it compiles in and ignores the rest; modulation assignments targeting an absent section are dropped (parallels §4.3's portable-effect-preset rule). **Consequence:** a derived plugin's *global* preset is byte-identical to the main plugin's same-section preset — cross-portable for free.

**Section shape — minimal severable cross-links; formal `Section` interface deferred (SEP7).** The three sections are almost-independent, connected only by minimal cross-links that compile out cleanly when a section is absent (FM/PM is the archetype). **Rules binding from now:** (a) section-namespaced param IDs (SEP5); (b) each section serializes to its own subtree (SEP6); (c) **no section reads another's internals via ad-hoc reach-ins** — cross-links are explicit, named, compile-gated. The **formal C++ `Section` interface** (a uniform engine/UI/params/serialization/mod-targets abstraction) is **not built now**: designed from the single existing section it would almost certainly be the wrong shape — **extract it from two real examples when section #2 (mixer or effects) is built.**

**Folder convention — flat per-tab folders (SEP8 → done in Chapter 5).** `src/` gains flat per-tab folders — `Generate/`, `Mix/`, `Effects/`, `Modulation/` — alongside shared `Core/`, `Graphics/`, `Tests/`. The carvable-vs-shared distinction lives in the compile manifest, not the tree (`Modulation/` looks like a section but is shared). Today's `src/Generators/OvertoneGenerator/` becomes **`src/Generate/Overtone/`**, with `Generate/` holding a subfolder per oscillator type. Section-specific configs relocate out of `Graphics/Configs/` into their owning section folder. **Timing: done now** (folded into Chapter 5 of the cleanup plan) while it's cheap — only the generator exists — so the mixer/effects sections are *born* into the right shape; the formal `Section` interface still waits for section #2.

**Deferred/flagged (design-when-built):** per-target plugin identity (each new plugin gets its own permanent GUID + plugin code + product name — §1's "GUID set once" applies *per plugin* — and its own VST3 category + bus layout, e.g. the standalone mixer's N-external-inputs → M-bus-outputs layout); modulation in a standalone effects plugin is global-only (§6.1); shared singletons (`ColorManager` / `FontManager` / `ConfigFactory` / `UserSettingsManager`) are already section-agnostic shared core.

**License — AGPLv3, per derived plugin (RESOLVED 2026-07-21).** Each carvable target ships under **AGPLv3** — JUCE's free-tier requirement, adopted as a deliberate open-source-guarantee choice rather than reluctant compliance (full rationale in §19). Applied per plugin, since separable targets each ship under a license.

---

## 18. Oversampling — **LOCKED (2026-07-21)**
*Design settled via the §1.2 "why" grilling pass. Oversampling is **per-element-type**, an Expert-tier configurable constant (§14/§16) — not a per-preset automatable parameter, and not one global switch. The shipped single global `oversamplingFactor` in `UserSettingsManager` is a **demo-stage placeholder** that predates this design, to be superseded when the oscillator/effect element system lands.*

**Per-element-TYPE, not global (the core decision).** Each element *type* whose DSP generates content above Nyquist carries its own oversampling factor, user-selectable **1× / 2× / 4× / 8× / 16×**. All instances of a type share one setting — every Basic oscillator shares the Basic factor, every distortion shares the distortion factor. *Why:* aliasing is a property of the DSP, not the patch — a single global factor forces the *entire* signal path to the worst-case rate (oversampling elements that never alias just because one distortion needs it), and it **cannot even express** the Overtone exemption below. Per-type pays CPU only where aliasing actually happens — the §1 "good-enough DSP, spend the budget where it matters" stance made concrete. *Rejected:* one global factor (wasteful, can't exempt); per-*instance* factors (needless granularity — two distortions rarely need different rates, and it multiplies the constants surface).

**Linear/additive elements are exempt.** The rule is mechanical: an element gets an oversampling setting **iff its DSP is nonlinear or otherwise writes energy above Nyquist** (waveshaping distortion/saturation; naive-ramp/hard-synced oscillators like Basic and Wavetable). **Overtone is exempt** — additive synthesis computes each partial directly and simply never writes energy above Nyquist, so oversampling it is pure wasted CPU. Clean linear elements (gain, pan) are exempt for the same reason.

**Expert-tier configurable constant, reached through the command system (§14/§16).** Oversampling is a quality-vs-CPU dial, not a beginner control — so it lives in the **configurable-constants tier** (§20 P4), adjusted via the command console (§14), never on a beginner's face (§1's access-cost layering). It is deliberately **not** a per-preset automatable parameter.

**Scope follows the general MAN9/MAN10 override standard — no special machinery.** As a machine-global configurable constant it obeys the same "**machine-global default + optional transient per-preset override**" pattern the expertise level uses (§9 MAN9/MAN10): presets **don't carry oversampling by default**, but a preset *maker* may opt in to bake specific per-type factors into a preset as a **transient overlay** that snaps back on re-init and never mutates the machine default, announced by the **"current preset alters: [from→to]"** notification. So a sound authored at 8× *can* travel with that intent, without coupling preset serialization (§12) to a CPU knob on every preset. *Why this resolves the old tension:* `UserSettingsManager`'s comment worried a sound "authored around a specific oversampling setting" fights a user-scoped setting — MAN9/MAN10 dissolves it: the setting is machine-global *and* opt-in preset-overridable.

**DSP model — local per-element up/downsample; costs accepted (the honest-simple choice).** Each aliasing element is individually wrapped in its own up-sampler → process → down-sampler (JUCE `dsp::Oversampling`). *Accepted consequences, stated so they're never a surprise:* several oversampled elements in series stack **separate** up/down round-trips (more CPU + filtering than one shared oversampled region), and each adds **latency**. *Rejected:* region-based oversampling (oversample a contiguous run of aliasing elements once) — more efficient, but it must detect contiguous regions in a dynamic §6.3 patcher graph; clever machinery for a case the CPU-conscious user avoids anyway, against §16's "simple + honest limitation over a clever system."

**Latency is never minimized at all costs — but never hidden (the UX principle).** This is *not* a low-latency-at-all-costs plugin; some sound-design paths legitimately introduce latency, and that is accepted. What the plugin owes the user is **honest latency reporting**, on two levels:
- **Host-facing (correctness):** the true latency is always reported to the DAW via `setLatencySamples()` so plugin-delay-compensation keeps everything phase-aligned. The **null-test harness (§15)** depends on this too — it pins an oversampling settings fixture (`tests/settings/*.json`) *and* aligns by the reported latency before comparing, so oversampling never causes a false baseline failure.
- **User-facing (Expert-tier):** a **latency-breakdown popup** lists every latency-introducing element together with the settings that drive it (oversampling factor, filter phase-mode, …) and the total — so an expert who just set a distortion to 8× can *see* what it cost, closing the loop between an expert choice and its consequence instead of leaving latency invisible until the host misbehaves.

The distortion's factor is the first per-type one, `distortionOversamplingFactor` (built 2026-10-17).

---

## 19. Technical Constraints — **LOCKED (2026-07-21)**
*License, platform/format staging, and the smaller constraints settled via the §1.2 "why" grilling pass.*

**License — AGPLv3, per derived plugin (resolves the §17/SEP7 ⚠).** The plugin ships under **AGPLv3**, not the GPLv3 the earlier draft named. *Why:* JUCE 8's free tier *requires* AGPLv3 (you cannot downgrade to GPLv3 without a paid JUCE license) — but this is a **deliberate values choice, not mere compliance.** The goal is to *guarantee an open sound-design solution stays open*, and AGPL's stricter (network-)copyleft is welcome extra protection toward that. AGPL's distinguishing network clause is effectively **inert for a locally-run audio plugin** (no network service), so the practical cost is near-zero; the accepted trade is **some lost contributions** from AGPL-averse parties — judged worth it. Applies **per derived plugin** (§17's carvable Generate/Mix/Effects targets each ship under their own license). *Path kept open:* a paid JUCE license (→ GPLv3 or even closed-source) remains available later if a commercial need ever appears. Trigger unchanged: formalized once null-testing is in place and the vision is settled.

**Platform & formats — build only VST3 during active dev; cross-platform *and* cross-format-clean from day one.** Code owes every future target **non-foreclosure** (no Windows API calls; JUCE cross-platform alternatives for all file I/O, dialogs, etc.), but only VST3 is *built* during active development — one target to iterate and null-test against (the JUCE VST3 wrapper is the exact surface the §6.5 `SampleAccurate` investigation dug into). The intended staging:

| Format | Stage | Why |
|---|---|---|
| **VST3** | active dev | the one built + null-tested target |
| **CLAP** | **demo / early — BUILT 2026-12-05** | open (MIT) royalty-free standard (u-he + Bitwig); fits the AGPL open ethos, and its wrapper **builds on Windows** so it needs no external hardware/testers |
| **AU** | secondary, **gated** on opening to open-source contributions + finding Mac testers | native in JUCE (just add `AU` to `FORMATS`) but **only buildable/testable on macOS** — blocked on people/hardware, not code |
| **AAX** | indefinitely deferred | Pro Tools only; PACE signing + approval overhead, narrow audience |

**Distribution — installers for Windows, macOS and Linux (decided 2026-12-05).**
- The demo ships installers for all three platforms, built by GitHub Actions on every push to `main` and attached to a release on a `v*` tag; *rejected:* building only on Windows, as the staging above had it.
- They are unsigned for the demo; *rejected:* notarizing macOS (an Apple Developer account) and signing both.
- Windows gets an Inno Setup `.exe` with a checkbox per format; *rejected:* a WiX `.msi`.
- Linux gets a `.tar.gz` with a per-user install script and a `.deb`; *rejected:* either one alone.
- macOS gets one universal (arm64 and x86_64) `.pkg` for macOS 11 and later, and AU stays gated as above.
- Every binary links its C++ runtime statically, so no installer carries a Visual C++ redistributable.
- The demo is version 0.1.0, and presets or host states the 1.0.0 dev builds saved are refused, because no Live set that matters uses the plugin; *rejected:* accepting 1.0.0 stamps, and staying at 1.0.0.
- The demo ships without factory presets.
- Installer file names carry no version, so the README links to each platform's installer in the latest release (decided 2026-12-08).

*Why CLAP early but AU gated — the split is about build constraints, not preference.* **JUCE has no native CLAP support (including v8** — confirmed in the vendored submodule), so CLAP is added via the third-party [`free-audio/clap-juce-extensions`](https://github.com/free-audio/clap-juce-extensions) wrapper, which crucially **builds cross-platform including Windows** — a solo Windows dev can ship it now. AU is the opposite: cheap in *code* (JUCE-native) but **impossible to build or test without a Mac**, so it waits for the contributor/tester base. *How (prepare-don't-build, SEP1-style):* `CMakeLists.txt` today declares `FORMATS VST3 Standalone`; CLAP means adding the `clap-juce-extensions` submodule + its target — not done now, but nothing may foreclose it. Threaded into the roadmap at §2 (CLAP in demo) and §21.

**MIDI learn — deferred until the parameter registry is stable.** *Why deferred:* MIDI-learn maps a MIDI CC onto a *parameter*, so it needs §16's pre-allocated parameter registry and its frozen per-slot ID naming (§23) to be stable first — wiring it against IDs still in flux would just break mappings. DAW automation covers the need for v1; MIDI learn is a post-V1 item (§2).

**Window size — 1300 × 720, freely resizable above that, which is also the minimum (2026-11-09).** The reference size the whole §4 interface layout is designed against; resizing shipped (§20 P5 `resizes`). `UserSettingsManager` persists the user's chosen size (defaulting to this reference). It was raised to 1300 × 746 on 2026-12-06 so the Mix tab's whole matrix shows, and to 1300 × 754 on 2026-12-07 to fit its 1.5× taller headers (developer).

**Machine-global settings store — `ApplicationProperties` / `PropertiesFile`.** The plugin needs one machine-global (not per-preset) store for state that follows the *install*, not the patch: the expertise level (§9), the active skin (§13), the window size (above), and the onboarding **first-run flag** (`hasOnboarded`, §10 I16). JUCE has **no native first-run hook** (verified against the vendored submodule), so this store is what provides one. `UserSettingsManager` is today's implementation; the onboarding wizard/tutorial (§10) is a new consumer of it.

**Serialization boundary — see §12.** *(The earlier "swapping JSON → binary… IDK what this means" note is superseded: §12's "format follows the consumer" principle already owns this — one dedicated component owns each format, and a format swap is internal to it. No separate constraint here.)*

---

## 20. Development Priority Stack

| Priority | System | Unblocks |
|---|---|---|
| 1 | **Logging + command window** | UI testing, live config editing, DAW debugging |
| 2 | **Preset serialization component** | Null testing, preset browser, audio processing testing |
| 3 | **Null testing system** | DSP regression testing, documentation videos |
| 4 | **Configurable constants** | Dev convenience |
| 5 | **`resizes` + `floating` implementation** | Stable layout at scale; do while component count is still low |

**Status (2026-08-19):** P2 (preset serialization), P3 (null testing), and the **`resizes`** half of P5 have
shipped; the **`floating`** half of P5 is still open. **P1 (logging + command window)** and **P4
(configurable constants)** remain.

**P4 has a first named consumer beyond dev convenience: harmonic fold-back as a sound-design control
(settled 2026-08-19).** `ParameterConfigs::frequencyOffsetAliasingEnabled` is documented today as a
developer switch whose purpose is to let an aliasing artifact be turned on deliberately rather than
happening unnoticed. That framing is now **superseded**: the developer's stated intent is that the
fold-back is *musically interesting in its own right* — driving harmonics through zero frequency
produces **a partially inverted harmonic sequence generated by the oscillator itself** — and that the
path should therefore become **user-reachable through the configurable-constants system**, not remain a
compile-time toggle. Two consequences worth carrying forward: the "developer switches, not parameters"
claim at `ParameterConfigs.h:207-211` has a **known expiry date** and covers only the other two
switches once this lands; and the negative-frequency amplitude-recovery defect fixed in
`docs/plans/2026-08-19_plan-a-overtone-audio-path.md` Chapter 3 was reclassified from latent-bug hygiene into a
**prerequisite for shipping this feature**. *(Recorded here rather than in §7 because the blocker is
P4's delivery mechanism, not the DSP.)*

---

## 21. Demo Scope

To prove out the architecture and reach a testable baseline, a demo milestone should target:

1. **Global header** with tab switcher and placeholder preset browser
2. **OSC tab** with one OvertoneGenerator lane, routing strip, and "+" slot (type picker stubbed)
3. **Logging + command window** with config dot-path editing, `repaint`, and skin load/save/reload (design in §14.1) — built 2026-10-02.
4. **Preset serialization** — save and load a full plugin state (XML, §12)
5. **Null testing binary** — batch runner against at least two test cases for the OvertoneGenerator, **supporting modulated renders** (see item 7)
6. **Formats** — VST3 plus **CLAP** (via `clap-juce-extensions`, Windows-buildable); establishes the multi-format build path early, before the format list grows (§19) **Status 2026-12-05 -- BUILT:** `Addictive_CLAP` comes from the `lib/clap-juce-extensions` submodule, and the installers carry VST3, CLAP and the standalone (§19 "Distribution").
7. **Modulation slice (RD1/RD5) — the assignment substrate, born-in.** Two **hardcoded** modulators — a **demo LFO** (with a reduced editor card, §4.5 I9) + the **protected global anchor AHDSR** amp envelope (§7/RD2) — driven by the **real** modulation-assignment system (armed-drag onto a param, §4.5 I1; most params modulatable). Demo presentations = compact target bar + armed-drag + on-control arc (§4.6) + the I5 per-parameter popup; the **§4.4 Mod-Matrix tab is deferred to V1** (its scaling payoff needs many modulators × targets). For null-testing, the **demo LFO must be phase-deterministic** (seeded/reset at render start) and the AHDSR deterministic, so modulated renders reproduce. **Status 2026-09-13 -- BUILT.** The six-plan modulation set shipped: `ModulationRouter` (frozen target numbering, a fixed chunk grid, assignments as domain state), the drawable **LFO** with its card and pop-out, the **armed drag** and Shift-adjust on three widget families, the **compact bar** with one chip per modulator, the **on-control** excursion display, and the **I5 per-parameter popup's modulator list** -- where a depth is typed, a polarity flipped and an assignment removed. Null-testing carries modulated renders: a case can name its transport, and the LFO is phase-deterministic by construction. The **§4.4 Mod-Matrix tab** was later pulled into the demo (item 10). What is knowingly NOT wired: the envelope's three tension targets and the insert blocks' generic parameters have no controls yet, and the LFO's timebase menu is a dropdown rather than one of the three modulatable widget families -- all three targets are bound, so a control reaches them with nothing else moving.
8. **Born-in substrates (RD4):** **keyboard-navigation (§10)** and **config-live-edit (§13/§14)** exercised on the one generator, so the first component is designed against them, not retrofitted.
9. **Effects tab (§4.3), added 2026-09-30** — the patcher with all seven V1 effects, because effects are needed for most sounds and the demo should show the plugin's core systems so the developer can judge whether they are on the right track. **Demo slice grilled 2026-10-16** (§4.3 "Demo slice"): reverb, delay, distortion, EQ, compressor, chorus, filter. *Open, developer undecided:* whether the Output Mixer and the dynamic oscillator/modulator system join the demo; Claude recommends a separate grill and plan set after the effects set, so they reuse its proven instance-and-creation-order mechanism. **Status 2026-10-16 -- BUILT** by the fx-1..fx-14 plan set.
10. **Mod-Matrix tab (§4.4), added 2026-09-30** — reverses the earlier V1 deferral (a 1-osc/2-modulator demo lacks the modulators × targets that pay for a matrix), because the right-click assignment interaction is already complex and the matrix gives an easy way to understand the modulations.
11. **Multiple generators and the Mix tab, widened 2026-10-31** — up to eight generators, the whole matrix and the mixer strips (§4.2 "Demo slice"), reversing the earlier text placeholder. Status: BUILT by the gm set.
12. **Keyboard strip (§4.7), added 2026-10-03** — the whole strip, built as a six-plan set, because it is always visible and is the way to trigger sounds in standalone debug.
13. **Psytrance bass patch, added 2026-10-31** — the demo makes a full psytrance bass from the interface alone. Status: BUILT by the psy set.

This demo establishes the config system, the serialization format, the command interface, the first regression test baseline, the multi-format build path, **and the modulation-assignment + accessibility substrates** — all before any additional oscillator types are built. It is deliberately substrate-heavy: it proves every born-in contract end-to-end on one generator (§2 RD4).

---

## 22. Backlog & Staging (from `TODO.txt` — points to work out toward a roadmap)

Captured 2026-07-18 by folding the developer's annotated `TODO.txt` into the vision so nothing is lost, written in the doc's terser style. **These are staging-ground items, not yet grilled/LOCKED** — each will be worked out one at a time, then fed into a dedicated roadmap document. Version tags (V1 / V2 / post-V1) are the developer's own from `TODO.txt` and are indicative, not committed. **⚠ marks a point that may conflict with the existing Demo (§21) / V1 scope and needs a clarification pass before it's settled.**

### 22.1 Logging + command window — component inventory
Fleshes out §14/§20 P1. The window needs (names provisional, to match convention later):
- **TerminalTextDisplay** — shows log lines as they arrive, filling from top *or* bottom (config), single font/color for now (color only to flag a relevant config change).
- **TypableTextField** — text input for sending commands (the §14 command syntax).
- Reuses existing widgets: **MenuDropdown** (log-level selector), **MenuItem** (log levels), **IconButton** (send; Enter also sends). A **MenuFolder** isn't needed yet but may as well be built alongside.

### 22.2 Header controls — confirmations + one new detail
Mostly *confirms* the already-grilled manual (MAN1–MAN15) and randomization (R1–R7) decisions: preset browser present; **randomize and both manual controls are preset-menu items, not standalone header buttons** (matches R2 / MAN11–MAN13); the "3 menu controls" for the manual = manual-mode toggle + open-in-plugin-`.md`-manual + the generated-PDF path (MAN6). Presets stay **local to the owning component**. **New UI detail to fold into the manual writeup:** the manual-mode menu item acts as a **trigger/toggle state that does *not* close the menu** — click to flip on/off in place.

### 22.3 Panel behaviors (extends §4.3 `floating`)
- **`minimizeToBottom`** on `PanelComponent` (true for the Modulator Panel).
- ✅ **Floating — the POP-OUT half is BUILT (2026-09-05).** `FloatingLayerComponent` is a transparent
  overlay covering the whole editor and owning every window; `FloatingWindowComponent` is one window,
  dragged by its title bar and resized from a corner grip. An insert slot's pop-out button opens its
  effect's editor into it. Windows cascade from centre, click-to-front, many at once; geometry is
  session state and never reaches a preset.
  - **"Floating" was two different features, and only one is built.** A **pop-out editor** opens a
    *second, larger* presentation while the compact face stays in its slot — that is what shipped.
    **Detach-in-place**, where a panel leaves its layout and floats, leaving a gap behind, is **NOT
    built**: an insert that detached would leave a hole in the very signal-flow diagram the chain bar
    exists to draw. **This section's wording above implies detach-in-place, and the promise it makes
    for the Modulator Panel is unmet.** The layer is reusable for it, so adding it later is a feature
    rather than a rewrite.
  - **`PanelComponent::setFloating(true)` is neither of them** — it restyles the header's bars and
    nothing else. Setting it on a laid-out panel does not detach that panel.
  - **A floating editor hides with its owning tab and does not come back** (developer, 2026-09-05:
    *"hide with the tab, no restore on return"*). It is closed rather than hidden, since a window that
    is invisible forever is a leaked component and somewhere for focus to disappear into.
  - **§10's keyboard model is partial.** Escape closes a focused window and a window is a keyboard
    focus container, so tab traversal stays inside it. F6 cycles focus in and back out. What is *not*
    verified is that focus actually lands — `grabKeyboardFocus()` needs a window peer, which no
    headless test has, so that round trip is owed a manual check.
- **Detach to its own OS window** — a menu option, *only if* JUCE supports it cleanly (no hacks); the
  command window is its first user and its default home (§14.1, 2026-09-30). Still not built; the layer is an in-editor overlay, which is what §22.3 already staged as the first step.

### 22.4 Text-label component features
- **`textScale`** on the draggable/static text-label configs — scales text anchored to one of 9 points by justification.
- **9-point justification** option (leftTop … middleCenter … rightBottom). Ties into `conventions.md`'s open `textHeight`-field standardization candidate.

### 22.5 Main effects library — long-term roadmap
Extends §3's "much larger effects library long-term." **Complexity guide (not a hard cap):** aim ≥10 parameters per real effect; utility effects fewer; ~50 params as a soft ceiling for a very deep effect. Candidate set with the developer's version tags:
- **V1:** timed-delay, sample-delay (may merge with timed-delay; multiple time modes — notes/frequency/note-length/sample/ms), a **basic** filter. ⚠ **Reconcile with §3's frozen "seven V1 effects" (reverb, delay, chorus/flanger, distortion/saturation, EQ, compression, filter):** the TODO's V1-tagged granular items must be mapped onto (or reconciled against) that seven-effect list — is "delay" one effect or two (timed + sample)? **Resolved 2026-10-16:** one Delay with four time modes, chorus and flanger split, and the filter split into five effects — see §4.3 "Demo slice".
- **V2:** LFO-shaper (LFO editor over gain/width/pan/bass/mid/treble + a `bufferOffset` replay idea — maybe V3), bit-crusher, downsampler, ring-mod, basic spectral effects, glitch effects (buffer shuffler/repeater/pitcher, scale repeater), rhythmic trans-gate, main utilities (volume/pan/width/basic-filter/polarity/sample-delay), stereo-width generators.
- **post-V1:** tape-delay, feedback-loop control utilities for the patcher, complex spectral/glitch effects, a deep filter module (flanger/phaser/comb/allpass/S&H/disperser-style — with the plugin's *own* naming, deliberately not cloning Serum's lineup).

### 22.6 Modulator library — long-term roadmap
Extends §6.1's source list. Candidate set with version tags:
- **V1:** **AHDSR** (5-stage; note-length input for timing; ms default view except sustain in %; the global amp env is a near-identical copy but sustain in dB), **LFO** (loosely Serum-2, *without* random/S&H and without separate X/Y outputs), **Remap** (reshapes incoming modulation via an X/Y drawable curve, symmetric + asymmetric for bipolar).
- **post-V1:** the Arp multi-output unit (the §6.1.1 Arpeggillator), X/Y pad (2 outputs, MIDI-CC assignable, itself modulatable), math-expression remap (1-in/1-out, possibly tabbed/stacked, sidechain/settable input), random-signals generator, random-pitcher (chord/scale-locked pitch across oscillators/voices).
- **V2:** random-gater (seedable, 3 outputs: trigger/gate/S&H, multiple modes), Note-information source (pitch/gate/trigger/velocity, 3 CC slots, alt-signal, note-trigger S&H).
- ⚠ **Reconcile with §6.1**, which currently names a standalone **step sequencer** as a control-rate source — the TODO list folds sequencing into the arp/random-gater instead and doesn't list a separate step sequencer.

### 22.7 Notification system (bottom-right)
A global bottom-right notification surface for **failures**: command failed, settings/preset/skin load failed, element limit reached. **Already partly grilled:** MAN10 added a *component-anchored* placement variant for the "current preset alters: [from→to]" case, so this system needs **both** a global bottom-right slot and a component-relative slot.

### 22.8 OvertoneGenerator — detailed design + per-oscillator harmonic-effects chain
Substantially elaborates §5 / §4.1 for the first oscillator. **This introduces a per-oscillator *internal* effects chain that the §3 signal-chain diagram doesn't yet show** — distinct from the global Effects Patcher (§4.3), it operates *inside* the oscillator on the additive engine's per-harmonic **volume / phase / frequency**.
- ✅ **The harmonic editor's arrays are DOMAIN STATE (2026-08-28)** — all three of them: volume, phase, and the frequency ratio the design session added. They carry no APVTS slot, which means **per-partial host automation is gone**, and that was accepted explicitly rather than discovered: 1,024 host-visible parameters serve nobody's automation lane, and the §16 budget argument breaks down by an order of magnitude when one "control" is 512 values. A partial is still fully **modulatable** — that is what the tier is for — and macros give indirect automation later. The editor's bars keep their right-click typed entry through an `EditableParameter` adapter, which is what stopped the popup being a casualty of the move.
- **Top panel — the base tone:** `TuningComponent` (+ a future scale/key component below it, the reserved `TuningPanelComponent` slot), `HarmonicEditor`, a **waveform display** (settings-derived preview before first playback / while editing with modulations zeroed; long-term a toggle to real-time measured views), and a **per-oscillator output/volume module** (pre-routing).
- ✅ **The waveform display is COMPLETE — all three views BUILT (2026-08-28/29)** — `WaveformDisplayComponent`, replacing the second grey placeholder and emptying the generator row of them. It is a **host**: it owns the panel, the padding, the options menu and a label naming the current view, and switches between view components that own the pictures.
  - **Computed view** — one cycle reconstructed from the volume and phase arrays by inverse FFT, on a **phase axis**, at one of two vertical scales (normalised, or absolute against the default sawtooth's own peak).
  - **Measured view** — a **triggered oscilloscope** over the generator's summed output, on a **time axis**, at a user-selected window (5/10/20/50 ms). Absolute here means **full scale**, not the sawtooth's peak, because this signal has already passed the envelope and output module. Fed by `AudioTap` (`src/Core/Analysis/`), the plugin's audio→UI path, which closed prerequisite P2 on the same day.
  - **The block still writes nothing**, but it is **no longer independent of the audio thread** — that half of "purely read-only" now describes the computed view alone.
  - **Measured spectrum** — a **fixed 20 Hz – 22.5 kHz analyser** over that same output, log frequency axis and dB vertical, with **asymmetric smoothing** (fast attack, slow decay) so a kick stays legible while a steady tone stops flickering. The axis stays fixed even where the sample rate cannot reach the top of it, because comparability against another scope in the chain is the whole argument for the view.
  - **W2's toggles-vs-selector question resolved as a MENU.** The block's caret button opens `View` / `Scale` / `Time` folders, and the block draws its current view's name — the label is not decoration but the answer to "am I looking at what I drew, or at what I am hearing?", which computed and measured waveforms looking alike by design would otherwise leave unanswered.
  - **The host asks each view what it supports rather than knowing.** `Scale` and `Time` appear only when the current view answers that it has them, which is why the spectrum could be added with a child key, a `ViewType` entry and a menu leaf, and no menu logic at all.
  - **The display's three views are computed waveform, measured waveform and measured spectrum — and this line's "harmonic spectrum view" was wrong.** The design session settled the spectrum as a **fixed 20 Hz – 22.5 kHz analyser over the summed output**, not a harmonic-index view, because that view exists to be read against other scopes elsewhere in the signal chain — it is a measurement instrument rather than a picture of the generator's data. A harmonic-index axis cannot be compared with anything else in the plugin.
  - **There is no computed spectrum and there will not be one.** An Hz axis needs a fundamental; the arrays only say "harmonic *h* sits at ratio × f0", so with no note sounding there is no horizontal position to draw a partial at. Every candidate fix invented a reference-pitch concept existing for that one view alone.
  - ~~**The two measured views remain blocked** on the lock-free audio→UI snapshot path, which does not exist and has not been grilled.~~ **History as of 2026-08-29:** that path is `AudioTap` in `src/Core/Analysis/`, prerequisite **P2** is closed, and both measured views shipped on it. The chrome built "to absorb them" did exactly that — it needed a third menu folder and nothing else.
  - **Known limitation — ACCEPTED 2026-09-06, not pending.** The reconstruction places every partial at an integer FFT bin, so the **frequency-ratio array is not honoured**. The remap insert shipped and can write a non-integer ratio, so this view is now knowingly wrong whenever a remap drives ratio. The choice was made: **a stated limitation, with no indicator**. Direct recurrence summation is the documented fix if it is ever wanted; the measured view stays exact meanwhile. See the ratio-remapping bullet below and `WaveformReconstruction.h`'s own comment, which says the same thing so a future session does not "fix" a thing that was chosen.
- ✅ **The output module is BUILT (2026-08-27)** — `OutputSectionComponent`, replacing the grey placeholder that had stood in the generator row since 2026-07-12. It carries **volume, mute and invert**, and nothing else. Volume is an APVTS parameter (−60..0 dB, floor is silence, no boost); mute and invert are **domain state** under the tier rule, since they are booleans. **No pan** (§5's stereo/mono architecture is still open and the front-end is mono) and **no routing control or readout** (§4.1 I12 keeps routing editable only in the Mixer tab, and a second editor of one state is what this vision avoids).
  - **It is generator-owned for the demo, and §5's "Output / routing component" conflict is DEFERRED, not resolved.** §5 lists the output/routing component among the *shared lane* elements that persist across a type switch; the module built here belongs to the generator. That is a real disagreement and it is left standing deliberately — whether the carried-over parameters end up owned by the lane or by the generator is undecided until V1 planning, and the design session that specified this module says so explicitly. Nothing here should be read as settling it.
  - **The anchor AHDSR now defaults to this module's volume**, not to the mixer bus — which also makes it envelope the oscillator's FM/PM modulation index, since that level *is* the index once the matrix exists. See the glossary's *anchor AHDSR default target*.
- ✅ **Lower panel — harmonic effects: DESIGNED 2026-09-05** (grilling session, 17 decisions), and
  the **WHOLE BAR IS BUILT** the same day, frame and inserts both — `EffectsStripComponent` holds
  the locked slot
  (`HarmonicGlobalsComponent`) plus five real `InsertSlotComponent`s, draws the flow, and takes the
  generator's lower row. Each insert slot picks an effect, carries three target toggles over three
  draggable depths, and can be dragged or right-click-moved to a new position. **The remap shipped
  2026-09-06** and is the library's one effect — a drawable curve over the harmonic axis, opened in a
  floating window from the slot's pop-out button. The
  bullets below replace the original sketch; where the two differ, this is the newer decision.
  - **Names differ from the planning session's proposals**, settled by the developer 2026-09-05: the
    bar is `EffectsStripComponent` — the `Harmonic` prefix dropped because *"we already know it will
    act on harmonics from the fact it is part of the OvertoneGenerator"* — and the locked slot is
    `HarmonicGlobalsComponent`, keeping its prefix where "globals" alone would read as plugin-wide.
  - **Six slots, right → left, turning up at the left end** into the tuning panel and harmonic editor.
    Five insert slots plus the locked "basics" slot, which is **leftmost and therefore LAST** in signal
    order. The full 5+1 frame is built at once even though the library will hold one or two effects,
    so the layout is never re-decided. *Rejected:* a demo-sized 1+1 frame — it changes shape later,
    which means re-deciding the arrow layout and the ordering after they have been judged.
  - **Why the locked slot is last, not first.** Two of the controls it was originally given
    (randomization, and the deferred phase advance) are **per-note** and therefore unavoidably applied
    after the shared stage. Drawn first, the diagram would claim randomization happens before the
    inserts — so a phase remap would appear to reshape already-randomized phases, which it cannot. The
    picture would lie about the one thing it exists to explain. *Accepted cost:* harmonic count
    truncates after the inserts, so a remap curve spans the full axis even when few partials survive.
  - **Targets are volume / phase / ratio** — the three domain arrays. This section previously read
    "volume / pitch / frequency", which mapped onto nothing: "pitch" and "frequency" are near-synonyms
    and the arrays are volume, phase and frequency-ratio. Three latching toggles, one per target;
    unsupported targets grey out.
  - **Execution model: a shared "cook" plus a per-voice tail.** A dirty check on the audio thread
    recooks the three arrays when any chain input changes — the same pattern `tuningValuesChanged()`
    already uses — and per-note work happens at note-on. Volume changes are free (`renderSegment()`
    multiplies per sample); phase and ratio changes cost a `retuneHarmonics()`. *Rejected:* a
    message-thread recompute published lock-free (cheapest audio thread, but forecloses ever modulating
    an insert parameter, since modulation is an audio-thread signal), and a note-on-only chain (editing
    while a note is held would do nothing until the next note).
  - ✅ **Parameter blocks are identities, not chain positions — BUILT 2026-09-05.** The forty
    parameters, the two topology entries (`osc1_chain_occupant`, `osc1_chain_order`) and
    `HarmonicChainState`, the one implementation of the split, all exist; nothing reads them yet.
    `osc1_ins2_*` names a block an effect
    *owns*; chain order is separate domain state, an ordering list over block ids. **This is what makes
    drag-to-reorder automation-safe**, and it was the developer's own correction to the planning
    session, which had assumed position-bound parameters and concluded reordering must break automation.
    Naming is frozen now (carrying the oscillator index) because renaming breaks saved automation lanes;
    **allocation is not** — only oscillator 1's blocks exist, since only oscillator 1 does. *Rejected:*
    §4.3's shared claimed pool — the patcher needs one to bound an unbounded canvas, whereas this
    topology is already a fixed 5-per-oscillator grid, and a pool makes parameter identity depend on
    placement order.
  - **Slot face:** header (name, pop-out, remove) over three columns of **toggle above 0–100 % depth**.
    The toggle earns its place over "just set depth to 0" by preserving the depth value across an A/B,
    which is the same reason effects have bypass buttons rather than a mix control.
  - **Flow is one continuous stroked path**, right → left, bending up at the left end, dimmed where it
    passes an empty slot. *Rejected:* discrete arrow glyphs (the up-turn becomes a special-cased second
    glyph type), and a **three-strand variant** — one strand per target, lit where an insert touches it
    — which was offered and declined on visual-noise grounds at a 22 px gutter. The three-strand variant
    is the documented next thing to try if the single path reads as too plain.
  - **Geometry is fixed and deliberately untouched.** The developer declined to enlarge the generator
    lane: *"build into the current interface, don't touch the vertical spacing at all, once I see an
    interface I'll judge."* So the bar is ~76 px tall and a slot is ~182×76, and
    `Constants::generatorHeightReduction` stays at 150 despite its own comment inviting revision.
  - **The locked slot carries three controls, not four:** Phase (degrees, applied to every harmonic in
    the cook), Randomization, and Harmonic count. **Phase advance / progressive per-note offset is
    DEFERRED** — see `docs/deferred.md`; the developer likes the idea but wants to see whether the
    module gets cluttered first.
  - **Randomization rolls once per NOTE**, added equally to every harmonic, **symmetric around the
    phase value** so raising it widens the spread without dragging the average start point. The
    waveform rotates as a whole and the drawn phase relationships survive. *Rejected:* a per-harmonic
    roll — that is spectral scrambling, it fights the harmonic editor rather than complementing it, and
    its home is a "random" insert, which this section already lists as a candidate.
  - **Remap is index-domain, and modifies rather than replaces.** X is the harmonic axis (unlike
    §22.6's Remap *modulator*, which is a transfer function over an incoming modulation value — same
    word, unrelated curve). Volume is multiplied, phase offset, ratio multiplied; depth lerps between
    original and modified, so 0 % is always neutral. *Rejected:* replacement — at full depth on volume
    it discards the harmonic editor's spectrum entirely, making two controls compete for one job.
  - **The curve is segmented** (N control points, per-segment bend, reusing `EnvelopeCurve`), with X
    normalised 0..1 so a harmonic-count change needs no resampling. *Rejected:* a freehand 512-value
    array — more expressive for per-harmonic detail, but needs resampling, serializes 512 floats per
    insert, and its advantage is covered by the separate "combs" candidate insert.
  - **Floating windows are a PREREQUISITE, not a nicety.** Remap's editor cannot live on a 182 px face
    — a 512-harmonic axis gets 0.36 px per harmonic — so §22.3's floating system is built before remap.
    Developer's reasoning: *"I don't see why we should spend time trying to make the remap work without
    it as that won't work … it will be essentially useless without a floating window you can open to
    edit the curve."* *Rejected:* swapping the editor into the generator's content area behind a
    `createExpandedEditor()` seam — it produces work that gets thrown away rather than a stepping stone.
    Scope is **pop-out editors only** (the compact face stays in its slot, so the chain never grows a
    hole while you edit it); **detach-in-place is not built**, so §22.3's promise for the Modulator
    Panel remains unmet. Many windows, cascading from centre, click-to-front; a slot-anchored spawn was
    offered and declined.
  - ✅ **The computed waveform view is knowingly left WRONG under ratio remapping, with no indicator
    — SHIPPED 2026-09-06 and now ACCEPTED rather than pending.**
    `WaveformReconstruction` bins partials at integer positions, so a non-integer ratio is not honoured.
    The developer was shown the fix — direct recurrence summation, exact for any ratio, ~1.05 M
    multiply-adds per reconstruction — and chose to leave it. The measured view stays exact because it
    measures real output. **This is a decision, not an oversight**; the header comment now says so, so a
    future session does not "fix" a thing that was chosen.
  - ✅ **The Nyquist early-exit IS fixed — SHIPPED 2026-09-06.** `computeActiveHarmonicCount()` assumed
    non-decreasing ratios, which a ratio curve breaks. It scans all 512 at retune time and returns
    highest-audible + 1, so `renderVoiceHarmonics()`'s per-sample bound is unchanged — rather than inflating that
    bound to 512, which would trade a correctness bug for a per-sample regression. One thing the design
    had wrong and implementation found: `retuneHarmonics()`'s `isAudibleNow` tested only for NEGATIVE
    frequencies, so allowing gaps in the count needed a Nyquist test added there too — and the count and
    that test now share one predicate, or a harmonic could be inside the bound and left running above
    Nyquist.
  - ✅ **The X axis is LOGARITHMIC — decided 2026-09-06**, `t = log2(h) / log2(512)`, so harmonics 1..22
    occupy the left half of the editor. *Rejected:* a linear axis, where the fundamental would get 0.2 %
    of the width and a drawn low-pass shape would collapse into the leftmost pixel. The mapping is baked
    into every saved curve — a stored point at x = 0.5 means "harmonic 22" — so it cannot be changed
    later without reinterpreting every preset.
  - ✅ **The ratio target's map is `exp2(2c - 1)` — an octave either way, with the curve's MIDDLE exactly
    unity.** The three targets therefore have three different neutral values (volume 1, phase 0, ratio
    0.5), which depth makes harmless: every target is untouched at depth 0 whatever the curve says.
    *Rejected:* a map neutral at c = 1, which would have let one default curve be neutral for two
    targets — but ratio remapping is bipolar, and in a curve editor the thing a user reads as "no
    change" is the middle of the box, not its ceiling.
- **Per-voice inserts — grilled 2026-10-31 for the psytrance bass goal.**
  - The filter and disperser inserts compute their response per voice every 32 samples, so Hz cutoffs, keytrack and per-note envelopes work; *rejected:* the shared cook with a harmonic-index cutoff, which steps at block rate and offers only full keytrack.
  - A response multiplies volume and adds phase, so it commutes with shared inserts and honours chain order through a snapshot of the ratios at its position.
  - The disperser's Amount is the slot's Phase depth; *rejected:* a separate stage-count parameter, which would put two amount controls on one effect.
- Candidate harmonic effects: filter, phaser, flanger, disperser, **remap**, frequency-shifter (with
  per-harmonic progressive width offset), combs, random (mute / S&H), formant filter.
- **Cross-oscillator idea:** consider giving *every* oscillator type the same top/bottom structure with insertable harmonic-effects (wavetable, sample-based, spectral) — basic shape/noise oscillators may not need it.
- ✅ **Demo/§21 reconciliation — RESOLVED 2026-09-05.** The harmonic-effects chain **is** in the demo,
  and the three numbers that used to disagree were counting different things. The **frame** draws six
  slots (five inserts plus the locked slot) because a frame that changes shape later is a layout
  re-decided after it has been judged. The **library** ships one or two effects, which is §5's
  "1–2 effects per oscillator as a proof-of-concept" — remap for certain, and a parameter-free
  scatter insert as the candidate that lets the slot face be seen and tested before floating windows
  exist. `TODO.txt`'s "single insert" was a library count, not a frame count, and is not in conflict.
  (`TODO.txt` is the developer's private scratch list and is never authoritative on scope.)
- ⚠ **Performance flag (from `TODO.txt`) — still open, but narrowed 2026-09-05.** Nesting
  (user-insertable effects *within* user-insertable effects) still needs a performance assessment;
  nothing in the 2026-09-05 design nests, so it is not blocking. The **param-budget** half is now
  concrete rather than hypothetical: 5 blocks × 8 parameters = **40 per oscillator**, and only
  oscillator 1's are allocated today. §16's "5 inserts × their params × 8 slots" arithmetic reaches
  344 once eight oscillators exist, which is the number to verify against §23's DAW-parameter-limit
  question — not the 1,024 the harmonic arrays once implied.

### 22.9 Settings panel — deferred, and gated on an inventory that doesn't exist yet
Captured 2026-07-25, recorded here 2026-08-08. `PluginEditor` carried a `settingsPanel` member that was constructed but never added to a parent and never laid out — a fifth tab panel alongside the four real ones. **It was neither abandoned work nor groundwork: the *feature* is deferred, and deliberately so.** The developer's reasoning: a settings panel is "only to be implemented if we find an actual use for it **and enough features to populate it well** — would be strange to have that tab for one or 2 settings."

**The criterion is explicit and it is not a date.** The decision comes after **a list of settings, menu actions, constants & other resources is made**; *from that list* he decides how to structure the information and **whether a settings panel is even the right shape for it**. So the open question is not "when do we build the settings panel" — it is "what does that inventory turn out to contain, and does a panel serve it better than, say, menu items or a preferences file." A tab is one candidate answer, not the assumed one.

**The dead member was deleted on 2026-08-08** (Chapter 5 of `docs/plans/2026-07-17_codebase-cleanup.md`) because it is not load-bearing to that decision: re-adding it is one line if the inventory says yes, whereas a constructed-but-orphaned `unique_ptr` reads as an oversight to every future reader and invites someone to "fix" it by wiring it up. This section exists so the deletion doesn't take the idea with it — related: §14's command window and §22.1's component inventory are likely inputs to the same list.

---

## 23. Open Questions (dedicated research sessions needed)

| Topic | Why it matters |
|---|---|
| Stereo/mono oscillator architecture | Foreclosing stereo sound design techniques vs. CPU gains |
| DAW parameter count limits | Validates the pre-allocation strategy |
| Per-slot parameter naming convention | Must be frozen before any automation is wired. **Partly answered 2026-09-05** for harmonic inserts: `osc{n}_ins{b}_{param}`, where the block index `b` is an **identity, not a chain position**, which is what keeps reordering automation-safe. Names carry the oscillator index from the start even though only oscillator 1 is allocated, because renaming breaks saved lanes. Still open for every other slot family. |
| Plugin keyboard focus/shortcuts in DAW hosts | §10 keyboard navigation is guaranteed only on standalone; capturing keyboard focus inside a host is unreliable (a known JUCE pain point). Ableton desired but not guaranteed; full DAW coverage deliberately not prioritized — scope the realistic per-host baseline |
| Real MIDI arpeggiator | Stretch goal — needs separate design if added |
| A4 tuning reference (440 Hz) | Currently hardcoded via `juce::MidiMessage::getMidiNoteInHertz()`; not covered by the §8 scale pass — a related-but-separate still-open item |

*Resolved since this table was first written (moved out of "open"):* the **Effects patcher detailed design** is
now LOCKED (§4.3), and the **global key/scale concept** is now the LOCKED **Global Scale System** (§8).
