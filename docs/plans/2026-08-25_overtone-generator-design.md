# OvertoneGenerator — full design, and the demo slice cut from it

**Status: design settled, plans cut (2026-08-25). This file is a design record, not the active plan.**
Three grilling sessions are recorded below — D1–D12 (the generator), W1–W5/O1–O2 (the two placeholder
blocks), and DS1–DS13 (the domain-state layer P1 turned out to gate). The implementation plans cut from
them live beside this file; as of 2026-08-29 plans 1-3 are finished and plan 4,
`docs/plans/2026-08-28_computed-waveform-display.md`, has built the computed waveform view. Read this
file for *why* a decision is what it is, and a plan for *what to build*.

It settles the *design* of the full generator per `docs/plugin-vision.md` §22.8; the demo slice gets
cut from the settled design at the end, which is the ordering the developer chose explicitly — scoping
the demo first would mean scoping it against a shape that later changes.

**Partly implemented as of 2026-08-29.** P1 (the domain-state layer), O1 (the output module), O2 (the
anchor envelope's default target), **D5, D6, DS6 and DS13** have all landed and say so in place. So have
**W1's computed half, W2's chrome question, and W4** — the waveform display's computed view is built.
What is still design only: **D1–D4 and D7–D12** (the live chain, the algorithm benchmark and the insert
system), and the **measured** halves of W1, W3 and W5, all still blocked on P2. Several decisions
invalidate existing code or existing vision text; each says so.

---

## Why this session exists

§22.8 is the vision's own staging ground for the first oscillator and it carries two ⚠ flags: how much
of the harmonic-effects chain belongs in the demo at all, and a performance question about nested
inserts. It has never been grilled. Meanwhile three parts of the vision disagree on insert count — §5
says 1–2 per oscillator for V1, §21 says one for the demo, §22.8 says up to five plus a reserved slot.

The generator today is a four-member row: `TuningPanelComponent`, `HarmonicEditor` (512 harmonics ×
volume + phase), and **two grey placeholder panels** standing in for the waveform display and the
per-oscillator output module. `OvertoneEngine` runs a two-pole recurrence oscillator bank with the
global AHDSR wired in through a temporary VCA seam.

**The top/bottom split §22.8 describes already exists structurally.** `OvertoneConfig(OscillatorPanel, 3, 5)`
gives the row the top **3/5** of the content area, and `OvertoneComponent::resized()` never uses the
remaining **2/5** — so the band the harmonic-effects chain goes into is already reserved and empty. (An
earlier draft of this document said the generator was a single row. It is not; that line was wrong.)

---

## Decisions

### D1 — The chain is fully live, not note-on latched

**Decided:** an insert's output reaches a voice that is already sounding, continuously.

**Why:** insert parameters have to be automatable and modulatable — that is the point of the modulation
substrate being born-in (§2 RD4 / §21 item 7), and a note-on-latched parameter is neither in any
meaningful sense. Named effects force it too: a phaser, a flanger and a random S&H that cannot move
are not those things.

**What it costs, stated plainly.** The engine currently snapshots all 512 volumes and phases into the
voice at note-on (`OvertoneEngine.cpp:353`) and never re-reads them; `readSample()` multiplies by that
copy (`:402`). The recurrence's entire performance argument is that trigonometry is paid *only* at
note-on and retune. Fully-live phase and frequency breaks that bargain, because on a two-pole resonator
frequency lives in the coefficient *and* in the relationship between the two state samples — change it
without re-seeding and amplitude and phase jump.

*Rejected:* **note-on only** (costs nothing, needs no engine change, but insert parameters stop being
genuinely modulatable and the named effects stop meaning what they say) and **hybrid — volume live,
phase/frequency at note-on** (cheap and matches the engine's grain, but a disperser or frequency-shifter
becomes a per-note shape rather than a sweep).

**The developer added:** willing to replace the recurrence algorithm if required.

### D2 — The oscillator algorithm is decided by measurement, not by argument

**Decided:** the chain is designed against an engine **interface** — it consumes three 512-length arrays
and the engine's internals are its own business. The algorithm is settled by a benchmark prototype.

**Why:** it matches how the current engine was chosen. `ScopedTimer` landed in the *same commit* as the
recurrence relation, instrumenting `readSample()` against the CORDIC baseline — the decision was
measured, not reasoned. Nothing about a per-sample budget can be honestly named before the same is done
here.

**The three candidates the benchmark must cover:**

| shape | per sample | per frequency change | phase settable? |
|---|---|---|---|
| Two-pole recurrence (today) | 1 mul, 1 sub | 1 `cos` + 2 `sin` **per harmonic per voice**, plus a re-seed | no — re-seed |
| Coupled-form / magic circle | 2 mul, 2 add | 1 `sin`, no re-seed, continuity preserved | no — re-seed |
| Phase accumulator + shared sine table | ~7 ops | **free** — write a new increment | **yes — free** |

**A sine lookup table has never been tried here**, and this matters: the three abandoned attempts —
`std::sin` per sample (~400% CPU), CORDIC (~300%), and the Fourier/IFFT excursion — were all about
computing sine *accurately per sample* or leaving the per-sample model entirely. A table is ~3 ops and
sidesteps exactly what made the first two too slow. The IFFT was abandoned for two reasons that still
stand and must not be re-litigated: the mathematics was beyond what the developer was willing to build
the core generator on without being able to reason about it, and windowing — the optimal block size
depends on the frequency being generated, with no clean way to carry a partial window across a
`processBlock()` boundary.

**Hard constraint the benchmark must carry (from D4):** the winning oscillator must support a
**continuously varying per-partial phase offset without re-seeding**. See D4 for why.

**Also breaks, whichever wins:** `computeActiveHarmonicCount()`'s monotonic early `break` — its own
contract already predicts this ("a future per-harmonic frequency array would break this early exit").
The fix is cheap: the engine already maintains a `harmonicIsAudible[]` array, so the early exit becomes
a per-partial test.

### D3 — The chain evaluates per sounding voice, uniformly

**Decided:** every voice evaluates the whole chain against its own fundamental. No global pass.

**Why:** it is the only shape where an insert may express its X-axis in **either harmonic index or Hz**
without the design special-casing which kind it is. §22.8's own candidate list is split down the middle:
a comb every 3rd harmonic and a 512-point remap are index-domain and identical for every note, but a
**formant filter is Hz-domain by definition** — a formant is a fixed absolute frequency, and evaluated
globally it would track pitch, which makes it not a formant filter. The reserved slot's **progressive
per-note phase offset** is per-note by name, and per-note random/S&H wants a per-note seed.

It is also already the shape of the code: `ActiveNote` holds its own `volumes[512]` and `phases[512]`.
A single global spectrum would be a *change*, not the status quo.

**Cost:** chain evaluation scales with polyphony, so it runs at a bounded control rate rather than per
sample.

*Rejected:* **global** (cheapest and polyphony-independent, but kills the formant filter, per-note phase
offset and per-note random) and **hybrid — a global pass then a per-voice pass, each insert declaring
which** (cheapest *correct* answer computationally, rejected on comprehensibility: the user would have
to know why some inserts are polyphony-priced and others are not, and insert order stops being a single
left-to-right chain).

### D4 — The base harmonic sliders are live too; they are simply stage zero of the chain

**Decided:** one rule for the whole generator. The 1024 base values are the chain's input, and
everything downstream of them is live. Editing a bar while a chord rings is heard immediately.

**Why it is free:** the chain's input *is* those values, so a per-voice chain re-reads them every control
tick regardless. They are global parameters, so that is one read per tick for the whole generator —
roughly 700k atomic loads/sec at a 64-sample tick, which is noise. Under D1 and D3, **live is the
default and note-on latching would be the thing requiring extra machinery** (a per-voice snapshot of the
base arrays). That inverts the framing the question started from.

**The volume/phase asymmetry, and the constraint it generates.** Volume live is smooth — a multiply
needing only ordinary anti-zipper smoothing. **Phase live is a discontinuity**: jumping a running
partial's phase is a waveform jump, i.e. a click. It only behaves musically if the value is applied as
an **offset added to a running phase**, never as a re-seed. Note what that implies mathematically — a
*continuously changing* phase offset is by definition a frequency offset (dφ/dt = Δf), which is exactly
why a harmonic phaser or disperser sounds like one. This is the hard constraint recorded against D2.

*Rejected:* **volume live, base phase latched** (reads phase as defining the note's starting waveform,
which is what it means musically — but costs two rules and a visible inconsistency, since a phase
*insert* would be live while the phase slider under it is not) and **both latched — base is the patch,
chain is the motion** (a clean conceptual line, but it makes the chain the only route to animation and
requires the snapshot machinery the live model does not need).

### D5 — The Frequency array stores a ratio of the fundamental — **BUILT 2026-08-28**

**Decided:** `f_h = f0 × ratio_h`, defaulting to `h+1`. This is the canonical form — what the array
holds, what the UI shows, what the preset stores.

**Built 2026-08-28** as the `harmonic_ratio` domain-state entry, defaulting to exactly `element + 1`. The
exactness was load-bearing: every integer up to 1024 is exactly representable as a float, so the engine's
`fundamental * ratio` reproduced its old `fundamental * (h + 1)` **bit for bit**, and a third array
arrived without moving a single null-test baseline. The offset then folded into the ratio in a separate
commit, which is the one change in the whole migration that moved a rendered sample — 36 of 176,400, by
one float ULP each. Its range carries an octave of headroom above the top partial so a stretched series
can place a partial above its own harmonic number. **Nothing edits it yet**, per the demo-slice decision
that its consumer is the remap insert.

**Why:** presets settle it. A stored per-partial frequency must be **pitch-independent**, so absolute Hz
can only ever be the evaluated result inside a voice, never the stored form. Between the two candidates,
a ratio preserves timbre exactly under transposition — the defining property of a harmonic generator —
whereas a fixed Hz detune is a wide interval on a low partial and negligible on a high one, so the same
patch means something different at every pitch. An Hz-domain effect converts with one reciprocal per
voice, which is precisely what per-voice evaluation (D3) bought.

**Nothing currently possible is lost:** today's global additive `frequencyOffset` (`OvertoneEngine.cpp:99`)
is expressible as `ratio_h = (h+1) + offset/f0`.

*Rejected:* **additive offset from the harmonic series** (smallest change from today, and the existing
global offset would be its h-invariant special case exactly — but patches do not transpose cleanly) and
**both a ratio and an offset per partial** (expresses pitch-tracking detune and fixed-Hz placement
independently without emulating either through the other; costs a fourth array, a second row in the
budget, and a UI explaining two frequency numbers per harmonic).

**This is the third array the design has specified since inception** — the 2025-10-26 project-inception
message asked for "3 arrays for `Volume[X]`, `Phase[X]` & `Frequency[X]`". It was dropped for two
provisional reasons (testing pure saw setups; nothing in the algorithm had a use for it yet), and the
live requirement carried forward with it: **the plugin must still open by default on a saw wave**.

### D6 — The per-harmonic arrays are modulatable-only domain state, not host parameters — **BUILT 2026-08-28**

**Decided:** the 512×3 values are serialized and modulation-targetable, but carry **no APVTS slot** and
are invisible to the DAW's automation list.

**Built 2026-08-28**, volume first and phase in the commit after, each proved by the three null-test
fixtures rendering bit-identical across the move. `createParameterLayout()` fell from **1,038 registered
parameters to 14** — 1,024 of them, 98.7% of everything the registry held. The fixtures fell from 1,033
lines to 9, which is the readability the plain-text preset flavour exists for and which 2,048 lines of
machine-written defaults had been quietly defeating. One thing the arithmetic below did not predict: the
APVTS **step** had been snapping every stored volume onto a 1e-7 grid, so the "an absent entry loads at
its default" tolerance rule did **not** reproduce the fixtures until the new default generator reproduced
that grid too. The developer chose to reproduce it, keeping bit-identity, over storing the raw formula.

**Why — the arithmetic.** §16 pre-allocates 8 oscillator slots × every parameter type each type can
have, because any slot can become any type:

| | params |
|---|---|
| Overtone harmonics today (512 × volume + phase) | 1,024 |
| …with the Frequency array (512 × 3) | 1,536 |
| **× 8 oscillator slots, as §16 requires** | **12,288** |
| 8 slots × 5 inserts × ~20 params (§22.5's ≥10-per-effect guide) | 800 |

**The five-insert chain across all eight lanes costs under 7% of what the arrays cost.** The insert count
was never the budget problem. 12,288 host parameters lands squarely on §16's **OPEN #1 — "DAW parameter
count limits — the primary risk"** — still unresearched.

**The glossary's parameter-tier rule does not cover this case.** It splits *continuous and bounded*
(→ APVTS, automatable and modulatable) from *discrete/structural or boolean* (→ modulatable-only domain
state). Per-harmonic volume is continuous and bounded, so the rule says APVTS — but the rule's own stated
rationale is "keeps the tight §16 budget for real sound params", and bulk array data breaks that
rationale by an order of magnitude. **Bulk continuous array data is a third kind the tier split was never
written against**, and this decision adds it: *arrayed* continuous values are domain state however
continuous and bounded each element is.

**Two costs, both real:**
1. **It breaks the typed-input path built in plans A–D.** `ParameterEditable::getEditableParameter()`
   returns `juce::RangedAudioParameter*`, and the whole popup stack is built on that type. Right-clicking
   a harmonic bar keeps working only if domain state gains an equivalent façade.
2. **"Draw a spectrum, then automate one partial from the host" stops being possible.** Accepted
   explicitly — the developer said early in the session he could live with the harmonic sliders not being
   automatable, provided the *insert* parameters are.

*Rejected:* **keep them as APVTS** (nothing built breaks, every partial stays automatable — but it bets
the whole strategy on an unmeasured risk the vision itself names as primary), **domain state plus a small
exposed subset** (host automation for the partials people actually automate, at the price of an arbitrary
N and two classes of harmonic bar that look identical and behave differently), and **measure it first**
(closing §16 OPEN #1 with data would settle the same question for every future oscillator type at once,
but costs a second detour, and the decision does not actually depend on the answer — even if 12,288
parameters behaved perfectly, spending 12,288 automation slots on data a user edits by drawing is a poor
trade).

---

### D7 — One curve per insert; toggles pick which dimensions it lands on

**Decided:** an insert computes **one** shape across the harmonic axis, and three toggles decide whether
it is applied to Volume, Phase and/or Frequency. All three off is legal and means the insert does
nothing.

**Why, in the developer's own example:** a **filter emulation** — low-pass, high-pass, band-pass, notch —
has both a magnitude response *and* a phase response, so its natural pair is **volume + phase**, not
volume + frequency. The toggles let the user decide whether a filter contributes its amplitude curve, its
phase shift, both, or neither. **Phaser, flanger and comb emulations** work the same way: they are meant
to be used the way Serum's phaser/flanger/comb filters are, adapted to the additive domain, and they carry
the same toggles. The **remap** insert likewise drives all three from a single graph.

**"Pitch" and "frequency" are the same dimension here** — confirmed by the developer, resolving §22.8's
own inconsistency (it says "phase/volume/frequency" in one sentence and "volume / pitch / frequency" two
sentences later). The three dimensions are **Volume / Phase / Frequency**, matching the arrays.

**An insert reads all three arrays and writes the ones it targets** — a filter attenuating volume must
read frequency to know each partial's Hz — and the chain is a serial pipeline, each insert seeing
upstream's output. That falls out of D3 and D5 rather than needing its own decision.

*Rejected:* **an independent shape per ticked dimension** (one insert could roll volume off while shifting
frequency on an unrelated contour, but it triples parameters and editor surface per insert, and makes an
insert's cost depend on how many boxes are ticked — which fights §16's fixed pre-allocation).

### D8 — Targeting is a toggle; depth is an ordinary insert parameter

**Decided:** the three targets are **booleans**. Depth is **not** per-dimension: an insert has whatever
depth control makes sense for it — remap gets **one global depth knob**, and other effects may have none
at all.

**Why this needed deciding:** §22.8 describes "per-parameter 0–100% depth", which is a *continuous* control
and therefore an APVTS parameter under the tier rule — automatable and smoothly modulatable. A toggle is
boolean, so it is domain state: modulatable only, and needing threshold/gate semantics when modulated. The
developer chose toggles anyway, keeping depth as a normal parameter of the insert where the insert wants
one.

**Consequence:** an insert's parameter set is entirely its own; targeting is structural domain state
alongside bypass and the other booleans the tier rule already covers.

*Rejected:* **a depth per dimension, 0% = off** (strictly contains the toggle, makes targeting automatable,
and matches §22.8's wording — but costs the crisp on/off read of a checkbox) and **a toggle plus a depth
per dimension** (both controls, six per insert, with "ticked at 0%" meaning the same as unticked).

### D9 — The remap curve is breakpoints with per-segment tension

**Decided:** N draggable points, each segment bending through the tension model `EnvelopeCurve` already
implements.

**Why:** the plugin already has exactly one answer to "an editable curve" and this reuses it. `EnvelopeCurve`
(`src/Modulation/EnvelopeCurve.h`) is a single-segment shape — one tension number, `apply(phase, shape)` —
and its own header states the reason it exists: *"the code that produces the sound and the code that paints
the graph both call in here, so the drawn line and the heard envelope cannot disagree."* It is already
unit-tested and already drives the AHDSR graph's draggable points and bend handles. Reusing it gives the
§6.1 **Remap modulator** the same widget for free, under the shared-widget-shape convention.

Storage is domain state either way (D6), so this was decided on expressiveness and consistency, not budget.

*Rejected:* **512 discrete Y values drawn freehand** (literally what "512-harmonic X-axis" says, and the most
expressive for spectral gestures — a formant bump or a comb in one stroke — but it is a second bank of 512
bars under the first, reuses none of the existing curve arithmetic, and makes precise editing hard exactly
where additive work wants precision) and **breakpoints plus a freehand draw tool** (both interaction styles
on one model, at the cost of a point-reduction step whose choices will feel wrong to someone).

### D10 — Five insert slots allocated; content ships smaller

**Decided:** pre-allocate **5** insert slots per oscillator, per §16's 5-per-slot convention. The demo
populates **one** — the remap insert, confirmed by the developer as the demo module. V1 populates 1–2. V2
fills the rest.

**Why the three vision numbers were never actually in conflict.** §22.8 says five, §5 says 1–2 for V1, §21
says one for the demo — and they are describing **different things**. §16 pre-allocation is fixed at plugin
instantiation and cannot grow without a preset version-gate (§12), so the *allocation* must be sized for the
maximum now. What ships *populated* is content, and content is free to be smaller. Allocation versus content
resolves the ⚠ without any of the three numbers being wrong.

**The cost model that now governs the count.** Under D1 and D3 the chain's bill is
`inserts × 512 partials × sounding voices × control rate` — roughly 11M partial-updates/sec **per insert per
lane** at a 64-sample tick with 32 voices. Five inserts across eight lanes is not affordable naively. Two
things make it survivable, and both are now design requirements:
- **Per-insert, per-voice dirty flagging.** An insert whose parameters are not moving, on a voice whose
  fundamental has not changed, produces an unchanged output. **A static chain costs nothing after its first
  evaluation**; the bill is only paid for inserts that are actually modulating.
- **Nyquist culling**, which already bounds partial count and bites hardest exactly where the chain is most
  expensive — high notes.

*Rejected:* **allocating fewer now and version-gating a bigger number later** (honest parameter count, no
budget reserved for unbuilt effects — but a guaranteed future migration on a constant the vision explicitly
wants generous, and every early preset becomes unloadable at the version that raises it) and **allocating
more than five** (defensible, since §5 already flags five as needing reconciliation and §22.8 raises nested
inserts as an open question — but it costs a chain UI that has to stay legible at that width).

### D11 — The reserved slot is a fixed final chain stage; harmonic count moves out of it

**Decided:** the reserved slot is a **permanent, non-removable last stage** holding the three phase-domain
controls — master phase, phase randomization, progressive per-note phase offset. **User-selectable harmonic
count leaves it** and becomes a generator-level control beside the harmonic editor.

**Why the split.** Being last is what makes master phase mean "after everything" — applied before a phase
insert it is a different result, so its position carries meaning and a chain stage is the honest place for
it. Harmonic count is not a chain operation at all: it **bounds the arrays**, upstream of everything that
reads them. And under D10's cost model it is really the generator's **CPU dial** — halving the count halves
the chain's bill and the oscillator's with it. Filing the control a user reaches for when the plugin is too
heavy inside an effects chain that runs *after* the arrays would read as a bug to anyone reasoning about
chain order.

*Rejected:* **all four as §22.8 writes them** (one place to look, no split to explain — but it hides the CPU
dial inside the chain and misfiles a bound-the-arrays control downstream of the arrays) and **none of them
in the chain — a generator-level panel** (cleanest separation, the chain becomes purely user-populated, but
the ordering semantics of master phase and randomization become invisible, decided once by the design rather
than shown in the layout).

### D12 — The two placeholder blocks are the first plan

**Decided:** the first implementation plan out of this session is the **waveform display and the
per-oscillator output module** — the two grey `PanelComponent` placeholders in `OvertoneComponent`.

**The recommendation was different, and was not taken.** The recommended first plan was the **engine
benchmark prototype (D2)**, on risk-ordering grounds: everything above rests on the unmeasured assumption
that *some* oscillator shape can afford fully-live per-voice chain evaluation at 512 partials × 32 voices,
and if none can, **D1 and D3 both have to be revisited** and most of this session changes shape. It is the
only item whose answer can invalidate the others.

**The developer chose the placeholders instead**, which is consistent with the project's vision-first
methodology: build the visible surface, settle the deep technical decision later, and let the demo be the
checkpoint. **The risk is stated rather than argued away** — work built before the benchmark is work built
on an assumption, and the two placeholder blocks are the items least exposed to it, since neither depends on
which oscillator wins.

---

## Session 2 — the waveform display and the output module

Grilled 2026-08-25, immediately after the twelve decisions above. These two blocks are **D12's first
plan**, and they could not be planned until this was settled.

**Ownership note, not reopened.** §5 lists the "Output / routing component" among the *shared lane*
components that persist across a type switch, while §22.8 puts a per-oscillator output module inside the
generator. `_module.md` already flags this as a decision the developer deferred — *"once the demo is done
& V1 is being planned, we will make a better judgement here."* For the demo the **generator owns it**,
which is where the placeholder already sits and matches the stated lean.

### W1 — The display carries both computed and measured data — **FULLY BUILT 2026-08-29**

**Decided:** a settings-derived view and a real-time view both exist, as §22.8 stages them.

**Built in two steps, exactly as this entry predicted.** The computed half shipped first on 2026-08-28
— a pure function of the arrays, needing neither P1's outcome nor P2. The measured half followed on
2026-08-29 once P2's tap existed, as **two** views rather than one: the triggered oscilloscope (W5) and
the spectrum analyser (W3). **All three views the display was designed to carry now exist.**

**Why:** the computed half is a pure function of the three arrays — no audio-thread path, deterministic,
screenshot-baselineable, and correct before a note has ever been played. But under D1 the whole generator
is live and modulated, so a computed-only display would show something the user is demonstrably not
hearing the moment anything moves.

**This is the plugin's first audio→UI data path.** Nothing in `src/` currently reads audio-thread state
for display — no meters, no scopes, no FIFO; `TempoSource`'s single cached atomic is the only thing of
its kind. The measured views need a lock-free snapshot mechanism that does not exist yet.

**A useful irony:** a time-domain waveform drawn from 512 partials *is* an inverse Fourier transform. The
technique rejected for the **engine** (windowing across `processBlock()` boundaries, D2) is perfectly fine
for a **display**, where there are no block boundaries to carry a window across.

**That irony became the implementation**, and it brought one cost this entry did not anticipate: an FFT
bin is an **integer position**, so the reconstruction cannot honour D5's ratio array. Nothing can write a
non-integer ratio today, so the picture is currently exact — but **D9's remap insert is precisely what
will produce them**, and whatever plan builds it has to choose between a direct-summation path for the
display, a much longer transform, or a stated limitation. Recorded here because the choice was made
knowingly, with the alternative on the table.

**One trap worth carrying forward:** a real-only inverse transform conjugates the bin at exactly half the
transform size with itself, so that bin can hold no imaginary part. At 1024 points harmonic 512 lands
there and **silently loses its phase** — no crash, no warning, one wrong partial. The implementation uses
2048 and a `static_assert`, because nothing else would ever surface it.

### W2 — Two independent toggles: domain × source — **DEFERRED BY CONSTRUCTION 2026-08-29**

**Decided:** waveform-or-spectrum and computed-or-measured are **separate** switches, not one.

*Rejected:* **one toggle over the domain, with source automatic** (live while sounding, computed when
silent — one control, never stale, never blank; but it forecloses a live waveform and the view changes
underneath you at note-on) and **§22.8's literal pairing** (settings-waveform against measured-spectrum
as two fixed combinations).

**W4 subsequently removes one of the four cells**, so three combinations are reachable — which likely
wants a **3-way view selector** rather than two independent switches. Recorded as a UI consequence to
resolve when the block is laid out.

**Laid out 2026-08-29, and the question was deliberately not answered.** The block ships a **menu host** —
a caret icon button opening a `MenuListComponent` — rather than either a toggle pair or a selector. Its
only content today is a `Scale` folder with two leaves, which is over-built for one binary option by
construction and is the accepted cost. **The reason for building chrome now while declining to pick the
selector shape is that the two questions are different:** a menu host is *view-agnostic*, so it commits
to nothing about how many views there will be or what they are called, where a three-entry selector would
have had to name two views that do not exist. The block's chrome is therefore settled once, and W2's
actual question — toggles versus selector — is still open and now costs nothing to defer.

*Rejected at layout time:* clicking the trace to toggle (no new chrome, but a hidden gesture with no room
to grow) and a NORM/ABS button pair (visible, and matching the output module's toggles, but it does not
scale past three or four options and spends horizontal space the view selector will want).

### W3 — The spectrum is a fixed 20 Hz – 22.5 kHz analyser over the summed output — **BUILT 2026-08-29**

**Decided:** the spectrum view's X-axis is a **fixed 20 Hz – 22.5 kHz** frequency axis (limits changeable
later if a reason appears), measuring the generator's **summed output** across all voices.

**Built 2026-08-29** as `SpectrumMeasuredViewComponent`, on `SpectrumAnalyser` — a 4096-point Hann-windowed
FFT with **asymmetric per-bin smoothing**, fast attack and slow decay, because a raw frame redrawn at
30 Hz jitters several dB even on a steady tone and symmetric smoothing must choose between smearing
transients and staying twitchy. Both time constants are on the view's config from the start, in
milliseconds, so promoting them to menu options later is a config change rather than a refactor.

**The axis bounds shipped fixed, including where the sample rate cannot reach them.** At 44.1 kHz
everything above 22.05 kHz is unreachable and reads empty — stated in the header, because an axis that
narrowed with the host's rate would defeat the comparability argument that is this entry's whole
justification.

**Deliberately not shipped:** a **peak-hold trace**, which is the single most useful addition to an
analyser and was held back because it is a second trace, a second colour role, a reset rule and a hold
time, none of which is needed to answer whether the tap works.

**Why — the developer's own reasoning, which beat the alternative on its merits.** A standard full-range
axis "allows the user to actually put it into context — it would for example allow them to compare it to a
similar scope later in the effects chain and deduce what the effects & mixer in the middle are doing to the
sound." Showing what happens to individual partials *in relation to each other* is much less interesting
than showing the spectrum as a whole. **The comparability argument is the load-bearing one**: this view
exists to be read against other scopes in the signal chain, which makes it a *measurement instrument*
rather than a view of the generator's data.

*Rejected:* **harmonic index, one voice** (recommended at the time — it shares the harmonic editor's X-axis
exactly, so the pair would read as input-above/output-below on one aligned axis, and §22.8 does say
"harmonic spectrum view"; it loses to the comparability argument, and an index axis cannot be compared with
anything else in the plugin) and **index with all voices overlaid** (honest only when every voice is at the
same pitch).

**Consequence for D3:** because the chain is per-voice, an index-based view would have needed a
voice-selection rule. A summed Hz axis needs none — there is no voice to choose.

### W4 — There is no computed spectrum — **HELD 2026-08-28**

**Decided:** the spectrum view is **always measured**. The computed-spectrum cell of W2's matrix does not
exist.

**Held in the implementation, and stated as a constraint rather than left as an absence.** The
reconstruction's header says outright that the axis is phase and not time, that there is therefore no
sample rate, no fundamental and no Nyquist limit — and that the same absence is what rules the computed
spectrum out. Written that way so a later session cannot reintroduce a reference pitch without first
deleting a sentence that says not to.

**Why:** the Hz axis needs a fundamental. The arrays only say "harmonic *h* sits at ratio × f0" (D5), so
without an f0 there is no horizontal position to draw a partial at — and with no note sounding there is no
f0. Every candidate fix invented a reference-pitch concept that existed for this one view alone. The
developer's own verdict: *"I like the idea of a computed spectrum, but I see that designing that in a
useful way is rather difficult and most of the interesting information can be taken from the measured
spectrum too, so I'm OK with dropping that."*

**Nothing else in the design needs note information**, which is why this was the only cell affected.

*Rejected:* **a reference f0 from the last-played note** (would let computed and measured sit on the same
fundamental and be overlaid, at the cost of an axis position depending on play history) and **freezing the
last measured frame while silent** (no new concept and never blank, but it shows history rather than the
current patch — exactly when a preview was wanted).

### W5 — A real oscilloscope exists alongside the computed cycle — **BUILT 2026-08-29**

**Fully built 2026-08-29**, by `docs/plans/2026-08-29_measured-c-oscilloscope.md`, once P2's tap
existed to feed it. The computed one-cycle reconstruction had shipped on 2026-08-28; the triggered
oscilloscope is now beside it, selectable from a `View` menu folder, with the block drawing the current
view's name.

**The open branch this entry named — the triggering rule — is closed.** It is **signal-derived with
hysteresis**: a rising zero crossing that the signal has first fallen below a negative band to reach,
where the band is a fraction of the searched history's peak rather than an authored absolute.
`src/Core/Analysis/WaveformTrigger.h`/`.cpp`, with seven unit-test cases.

**The hysteresis turned out to be load-bearing rather than a refinement, and the measurement is worth
keeping.** A naive rising-edge search does not merely jitter on additive content — it lands **half a
cycle out**. On a 220 Hz sine plus a half-amplitude 15th harmonic, across four buffer offsets: with the
band, fundamental phase 0.94208 / 0.94208 / 0.94208 / 0.94333; without it, 0.061 / 0.542 / 0.542 /
0.539. The trace alternates between drawing a peak and drawing a trough.

*Rejected for the triggering rule:* a **synth-derived trigger**, where the engine publishes the newest
voice's period. It is genuinely the better scope *for this block* — exact, jitter-free, and nearly free
since `computeTunedFrequency()` already produces the number. It lost on two counts: the logic would not
travel with a general tap (a post-effects scope has no fundamental to ask for, so the plugin would hold
two implementations disagreeing about what "stable" means), and the tap sits after the output module
and the per-voice envelopes, so it is exact for one voice and quietly wrong for two. **It remains
available later as an additive "sync to note" option.**

**Decided:** the waveform view has **both** halves — a computed one-cycle reconstruction from the arrays on
a phase axis, and a **measured, triggered oscilloscope** of the generator's output.

**Why:** watching an actual bass or kick cycle evolve under the envelope is something a static one-cycle
view cannot show, and that is close to the developer's own psytrance/percussion use case.

**Costs, accepted:** zero-crossing (or equivalent) triggering to keep the trace stable, and a polyphonic
sum that is unreadable above one or two voices.

*Rejected:* **computed-only** (recommended at the time — it collapses neatly back to §22.8's original
pairing, *waveform = the patch, spectrum = the output*, and by W3's own comparability argument an
oscilloscope arguably belongs at the output stage where it can be compared against other scopes).

**So the three reachable views are:** computed waveform, measured waveform, measured spectrum.
**All three are built as of 2026-08-29.**

~~**Only the computed waveform is screenshot-testable.**~~ **This was believed and is false — corrected
2026-08-29.** The reasoning was that the measured views depend on live audio; the escape hatch was
already in this entry's own wording — *"cannot be baselined without a fixed synthetic state"* — and **a
posed tap is exactly that state.** `AudioTap` can be prepared and pushed to from a test thread, and
`WaveformMeasuredViewComponent::refreshNow()` captures a frame without a timer, so a headless render
produces a deterministic picture.

Two measured baselines now exist: one over **posed silence**, which pins the chrome and the label, and
one over a **posed 200 Hz sine**, which is the one that tests something — four whole cycles at the
default 20 ms window, where a partial cycle at either edge means the trigger moved. **Silence is posed
INTO the tap rather than the tap left unprepared**, which matters: an unprepared tap makes the view
return early, so the picture would be identical whether or not the read path worked at all.

The lesson generalises past this block: *"depends on live audio"* is not the same as *"cannot be
baselined"*, and the difference is whether the data source can be posed.

### O1 — The output module is volume + mute + polarity — **BUILT 2026-08-27**

**Decided:** three controls. **Volume** is an APVTS parameter (continuous and bounded — automatable and
modulatable); **mute** and **polarity** are booleans, so modulatable-only domain state under the tier rule.

**Why a third gain stage is justified at all.** Two already exist downstream — the matrix cell's bipolar
level per osc→destination connection (§3/§6.2) and the output mixer's per-bus volume — so this one needs
its own job, and it has two. An oscillator routed to **several** destinations otherwise has no single place
to change its level, only per-connection cells. And because the matrix is where FM/PM happens, **an
oscillator's level is its modulation index**, so this control scales every index it drives at once.

**Two things deliberately excluded.** **Pan**, because §5's stereo/mono architecture is still OPEN and the
oscillator front-end is currently mono. **Any routing control**, because §4.1 I12 keeps routing editable
only in the Mixer tab — putting an editor here would create the second editor of one state that the vision
explicitly avoids.

*Rejected:* **volume only** (zero overlap with anything downstream, but it loses the fast per-oscillator
A/B gesture, which in an 8-lane instrument is reached for constantly) and **adding a non-editable routing
readout** (orientation without becoming an editor — but it duplicates §4.1's navigational routing strip a
few hundred pixels away, two places showing one fact that must never disagree).

### O2 — The anchor AHDSR defaults to the oscillator's output volume — **LANDED 2026-08-27**

**Decided:** both the oscillator's output volume and the mixer bus are legal targets — the router is fully
composable, so this is only a question of default wiring — and the **default is the oscillator's output
volume**.

**Why this matters beyond defaults.** `OvertoneEngine`'s amp envelope is currently a **temporary VCA**: one
deliberately conspicuous multiplication inside `readSample()`, kept to one line so it is trivially
deletable. Its doc says the envelope is "supposed to arrive through the modulation router, targeting mixer
output". But this module is a **per-voice gain point on the oscillator** — which is exactly what that hack
already is. Defaulting the anchor here makes the module the VCA's permanent home, so **the hack is deleted
rather than relocated**, and the gain stays per-voice where it already lives.

**The audible consequence, stated:** enveloping the oscillator's volume also envelopes its **FM/PM
modulation index**, since that level *is* the index — so timbre evolves with the envelope, which is standard
FM behaviour and usually wanted. The cost is that an oscillator used purely as a modulator has its index
enveloped by default, which occasionally is not.

*Rejected:* **the mixer bus, as the engine doc currently states** (cleanest separation between "how loud
this oscillator is" and "how this note evolves", but the VCA seam moves rather than disappears and FM index
stops following the envelope) and **oscillator volume only, not a bus target** (impossible to misroute, but
it makes the protected anchor a special case that does not behave like other modulators).

**This supersedes the engine doc's stated intent**, which must be updated when this lands.

**Landed 2026-08-27** via `docs/plans/2026-08-25_oscillator-output-module.md`. The engine doc and the
header were both rewritten: the paragraph calling the VCA temporary is gone, replaced by a statement
that the envelope applies per voice because that IS the oscillator's output stage, with the old
reasoning relocated rather than deleted. What is still provisional is the envelope's **wiring** — it is
hardwired to that point rather than reaching it through a router connection — and that is the only part
left to replace. The FM/PM consequence is recorded in `docs/glossary.md` under *anchor AHDSR default
target*, since it outlives this plan.

**O1 shipped as specified, with one addition and one deferral.** Added: a draggable decibel readout
under the knob, which the implementation plan's key table did not list — without it the module shows no
number at all, and the −∞ floor would be visible only in the right-click popup. Deferred: §5 lists the
output/routing component among the *shared lane* elements, while what was built is generator-owned.
That conflict is left standing on purpose and is flagged in `docs/plugin-vision.md` §22.8 — it is the
same undecided lane-versus-generator ownership question this document already records, and V1 planning
is where it belongs.

---

## The demo slice, as it now stands

Cut from the decisions above rather than scoped independently, which is the ordering the developer asked for.

**In the demo:**
- The two placeholder blocks made real: waveform display and per-oscillator output module (**first plan**).
- **One** populated insert — **remap**, driven by a single breakpoint curve (D9) with three target toggles
  (D7/D8) and one global depth knob.
- 5 insert slots allocated, 4 empty (D10) — empty slots are the established grey "+" dummy squares.
- The reserved final stage with its three phase controls (D11).
- Harmonic count as a generator-level control (D11).
- The Frequency array (D5), which the remap insert forces into existence.
- Arrays as serialized domain state (D6), plus the typed-input façade that keeps the popup working on
  harmonic bars.
- The waveform display: three views — computed waveform, measured waveform, measured spectrum (W1–W5) —
  and the plugin's first lock-free audio→UI snapshot path, which the two measured ones require.
- The output module: volume, mute, polarity (O1), carrying the anchor AHDSR by default (O2).

**Not in the demo, and deliberately:** filter / phaser / flanger / comb / disperser / frequency-shifter /
formant / random inserts (V1 and V2 content, D10); nested inserts (§22.8's second ⚠, still ungrilled); the
Mod-Matrix tab (§4.4, already deferred to V1 by §21).

---

## Prerequisites — systems this design assumes that do not exist

Found 2026-08-25 while checking whether the first plan was writable. **Neither is a detail; both are
systems, and both gate large parts of the design above.**

### P1 — There is no domain-state infrastructure at all — **RESOLVED 2026-08-27**

`PresetSerializer`'s own doc describes it as "a pure transformation of an APVTS someone else owns", and
what it stores is "the raw normalised parameter tree". Nothing in `src/` holds, serializes, or modulates
non-APVTS state. `grep -ri "domain state" src/` returns nothing.

**What this gates:** D6 (the 512×3 arrays), D7/D8 (per-insert target toggles), D9 (breakpoint curves),
and **O1's mute and polarity**. The glossary's tier rule already names the other half of the dependency —
"requires the modulation router to be able to target domain state, not just APVTS" — and that router does
not exist either.

**So the output module cannot ship as designed.** Either it ships volume-only first, or mute and polarity
become APVTS parameters against the tier rule (16 parameters across 8 slots, so the rule's *budget*
rationale does not bite here — but its other rationale, that booleans need threshold/gate semantics when
modulated, still does). **Decided in Session 3 below.** The developer chose to build the domain-state infrastructure now
rather than ship the module volume-only — *"we are going to need it and it will only get more expensive
to implement later"* — which promoted this system ahead of both placeholder blocks. See DS1–DS13.

**Fully discharged 2026-08-27.** The layer landed first, and the output module then became its first
real consumer — mute and polarity are held, serialized, written through the single choke point and
polled by the UI, all by shipping code rather than by tests. P1 blocked O1's booleans specifically, and
that block is gone.

**Resolved by `docs/plans/2026-08-25_domain-state-layer.md`, finished 2026-08-27.** The layer now exists
as four source files: `DomainStateConfigs.h` (the layout), `DomainStateRegistry.h`/`.cpp` (storage, the
single write path, version counters, defaults and serialization), and `DomainStateWatcher.h`/`.cpp` (the
poll timer that turns version counters into UI callbacks). `PresetSerializer` gained `ValueTree`-taking
overloads, and the processor writes the domain-state node alongside the parameter tree — so the doc line
quoted above no longer describes it.

**What that unblocks, and what it does not.** D6, D7/D8, D9 and O1 now have somewhere to live, so the
output module can ship as designed. Two things it deliberately did *not* do: the harmonic arrays are
still on the APVTS (moving them is its own plan), and `ParameterEditable` is still hard-typed to
`juce::RangedAudioParameter*`, so right-clicking a domain-state control does nothing until that refactor
lands — DS13 put it with the plan that moves the arrays, where it has a real consumer. The modulation
router still does not exist; the layer only reserves for one (DS10).

### P2 — There is no audio→UI data path — **RESOLVED 2026-08-29**

No meters, no scopes, no FIFO; `TempoSource`'s single cached atomic is the only audio-thread-to-message-
thread path in the plugin. **What this gates:** the measured waveform (W5) and the measured spectrum
(W3) — two of the display's three views.

**Unchanged as of 2026-08-29, and the computed view shipped without it** — which is what the
buildable-today section below predicted. That is worth stating rather than leaving implicit: the block
now on screen is complete, carries four screenshot baselines, and touches nothing on the audio thread.
So P2 gates two of three views and nothing else about this block; it is not blocking a half-finished
widget.

**Grilled 2026-08-29, and a four-plan set was cut from it** — `2026-08-29_measured-a-view-host.md`,
`-b-audio-ui-tap.md`, `-c-oscilloscope.md`, `-d-spectrum.md`, to run in that order. **Plan B holds the
twelve decisions in full**, with their rejected alternatives; they are not repeated here. The shape, in
one paragraph: a **general, reusable N-channel tap** in `Core/Analysis/` rather than a bespoke path,
because more analyzers are coming and W3's own comparability argument already names the second consumer;
**raw samples cross and every transform happens on the reader's thread**; a **non-draining circular
history**, not a queue, because the two views are two independent readers and `juce::AbstractFifo` is
single-reader-with-consume; **tearing is caught by the write position doubling as a sequence counter**;
the **engine owns its tap behind a typed accessor**, no registry; each view is **its own component
behind a host**; and the views **average channels to mono**.

**Nothing here was blocked on missing systems** — P2 was open because it had never been grilled, not
because anything was in its way. That is the difference between P2 and what remains of this file's
chain work, which is blocked on D2's unrun benchmark.

**Fully discharged 2026-08-29 by `docs/plans/2026-08-29_measured-b-audio-ui-tap.md`.** The path now
exists as `src/Core/Analysis/AudioTap.h`/`.cpp` — an N-channel non-draining ring with a lock-free
single-producer `push()` and a validity-checked `readLatestMono()` — plus the capacity policy in
`Constants.h` and the wiring in `OvertoneEngine`, which owns a tap and publishes it through a `const`
accessor. Seventeen unit-test cases across two files cover it, and all three null-test fixtures are
bit-identical, since the tap only reads.

**What it unblocks:** the measured waveform (W5) and the measured spectrum (W3) — plans C and D of the
set, which now have their data source. Nothing else in the plugin was waiting on it.

**What it deliberately did not do.** It ships **no UI at all**, which was the point rather than a
shortfall: the tap is the only genuinely hard correctness in the set, and its failures produce
*plausible pictures* rather than crashes, so proving it in isolation means a failure is unambiguous.
It also does not enforce its own single-producer invariant (a second `push()` caller would corrupt
the ring silently), does not decide what a trigger fires on or what a spectrum analyses (neither has a
consumer, so both would be guesses), and does not settle where a tap belongs once the mixer matrix
makes "the generator's output" and "the plugin's output" different things.

**One decision was added during implementation that the plan did not contain**: `prepare()` allocates
once and never resizes. The plan's tearing protocol covers `push()` against a read and says nothing
about `prepare()` against one — but the host may call `prepareToPlay` off the message thread while a
view's timer is already inside a read, and a resizing `std::vector` would free the memory it is
reading. The consequence is that capacity is a **ceiling** sized for the highest supported rate rather
than a per-session count.

### What is actually buildable today, with no new infrastructure

- The **output module's volume** — an ordinary APVTS parameter (O1). **Built 2026-08-27.**
- The **computed waveform view** — a pure function of the existing arrays (W1), needing neither P1 nor P2.
  **Built 2026-08-28/29.**

That is a genuinely small, self-contained first plan. The rest of both blocks queues behind P1 and P2.

**Both items are now built, and the prediction held exactly** — neither needed anything that did not
already exist, and P2 is untouched. What remains of the two placeholder blocks is the two measured
views, and nothing else.

---

## Open branches — not yet grilled

- The control rate the chain evaluates at, and how it relates to the existing `PitchUpdateStrategy`.
- Per-insert, per-voice dirty flagging — named as a requirement by D10, not designed.
- Serialization of bulk array domain state, and of breakpoint curves (D6 and D9 both make this new).
- The domain-state façade the typed-input popup needs (D6 cost 1).
- What goes in the reserved 2/5 band beyond the insert row itself — the chain's right→left flow arrows and
  its wiring up into the two pitch components (§22.8).
- Nested inserts — §22.8's second ⚠, a performance assessment.
- ~~**The lock-free audio→UI snapshot mechanism** (W1/P2)~~ — **CLOSED 2026-08-29.** Grilled; see P2
  above and plan B for the design.
- ~~The oscilloscope's triggering rule (W5)~~ — **CLOSED 2026-08-29, and BUILT the same day** as a *signal-derived* rising
  crossing with hysteresis relative to the window's own peak, rejecting a synth-derived trigger off the
  voice's known fundamental. See plan C decision 6. **Its behaviour above one or two voices stays
  exactly as W5 accepted it** — a polyphonic sum, unreadable, unmitigated by design.
- ~~Whether W2's three reachable views are two toggles or a 3-way selector~~ — **CLOSED 2026-08-29 as
  neither: they are a `View` folder in the menu the block already hosts**, with the current view's name
  drawn in the block because a menu-only selector leaves nothing on screen saying which view is showing,
  and the computed and measured waveforms look similar by design. A visible three-way selector was
  rejected on horizontal space. See plan C decision 8.
- **NEW, from the same session — the trace's time base is user-selected, not detected**, and the reason
  generalises past this view: **the generator's output is not guaranteed to be harmonic**. D5's ratio
  array exists precisely to allow a stretched series and D9's remap insert is what will write one, so
  anything in this design that relies on detecting a period will work today and silently degrade exactly
  when the remap insert lands. Recorded as a standing constraint rather than only as plan C's decision 7,
  because it applies to any future feature tempted to infer a fundamental from this signal.
- **Whether the harmonic ratio array can be honoured in the computed view at all** (W1/D5/D9). An FFT bin
  is an integer position, so today it cannot be. D9's remap insert is what forces the question, and the
  options are a direct-summation path, a much longer transform, or a stated limitation.
- Where the anchor AHDSR's *bus* targeting lives once the router exists (O2).

---

## Consequences for existing documents

*To be applied once the design settles, not before.*

- **`docs/plugin-vision.md` §16** — bulk array data is domain state; the 12,288 figure is the reasoning.
- **`docs/glossary.md` → parameter tiers** — add the third kind (D6).
- **`docs/plugin-vision.md` §22.8** — the insert-count ⚠ resolves as allocation-versus-content (D10); the
  "volume / pitch / frequency" wording resolves to Volume / Phase / Frequency (D7); the reserved slot loses
  harmonic count (D11).
- **`docs/plugin-vision.md` §5** — its "1–2 inserts for V1" is content, not allocation; say so.
- **`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`** — the "third array is missing" open
  question gains its answer (D5), the note-on snapshot becomes a design decision that D1/D4 reverse, and the
  VCA seam's stated destination changes from mixer output to the oscillator's own output module (O2).
- **`docs/plugin-vision.md` §22.8** — the waveform display's description gains the three-view model (W1–W5);
  the spectrum is a fixed-axis analyser, not a harmonic view. **Applied 2026-08-29.**
- **`docs/plugin-vision.md` §5** — its "Output / routing component" is a *lane* component; §22.8's output
  module is generator-owned for the demo. The conflict is deferred, not resolved — say so.

---

## Session 3 — the domain-state layer

Grilled 2026-08-25, immediately after Session 2. This session exists because **P1 blocked everything**:
the developer's answer to "how should the output module handle mute and polarity" was *"build the
domain state infra now, we are going to need it and it will only get more expensive to implement
later"* — which promoted a system with no design into the first plan, ahead of both placeholder
blocks.

Scope was set deliberately narrow: design the layer against its **three known consumers** — the output
module's two booleans (O1), the 512×3 per-harmonic arrays (D6/D5), and D9's breakpoint curves — and
**not** design the modulation router. Where a router question was unavoidable, DS10 records only what
the layer reserves, not how modulation works.

Thirteen decisions. Four were settled by reading the vendored JUCE rather than by argument, which is
noted per decision.

### DS1 — Typed structs are the runtime truth; a ValueTree exists only at save and load

**Decided:** a `DomainStateRegistry` holds plain typed members. A child `ValueTree` under `apvts.state`
is *built* in `getStateInformation()` and *consumed* in `setStateInformation()`, and exists at no other
time.

**Why:** verified in the pinned submodule (`juce_AudioProcessorValueTreeState.h:410-417`) — *"You can
replace this with your own ValueTree object, and can add properties and children to the tree."* A custom
child rides through `copyState()`/`replaceState()`, so **`PresetSerializer` needs no change at all**,
and neither does the packed/plain-text split its fixtures depend on. That is the entire benefit of the
ValueTree option, and this shape keeps it without paying its cost.

**The cost it avoids is the arrays.** A ValueTree cannot be read on the audio thread, and under a
ValueTree-as-truth model a drag across the harmonic bars is hundreds of property writes per mouse move,
each allocating and each notifying.

*Rejected:* **a ValueTree IS the truth, with an audio-thread mirror** (serialization, undo and
notification all free, no hand-written machinery at all — but the arrays make it untenable, and it needs
the mirror anyway) and **per-owner state with no central store** (smallest first step, nothing to design
— but nowhere to serialize from, and the router will need one registry to enumerate, so it gets built
later with consumers already scattered).

**Amendment, same session, found while writing the plan.** *"`PresetSerializer` needs no change at
all"* above is **too strong** — corrected here rather than left to be trusted. JUCE's `copyState()` doc
names this exact case: *"there may be cases when you may want to access the state from a different
thread (**getStateInformation is a good example**). This method flushes all pending audio parameter
value updates and returns a copy of the state in a thread safe way."* A host may call
`getStateInformation()` off the message thread, so mutating `apvts.state` in place to attach the
domain node before packing would race the message thread. The tree must be **copied first, then
augmented**.

What survives unchanged is what actually mattered: the **representation** (one ValueTree), the
**packed/plain-text split**, and every existing fixture. What changes is narrow — `PresetSerializer`
gains `ValueTree`-taking overloads (`savePacked(const ValueTree&)` and a `parsePacked()` returning a
tree), and its existing APVTS-taking functions stay, reimplemented in terms of them, so
`PresetSerializerTests` and every current call site keep working.

### DS2 — One entry per array, addressed by `(id, index)`; a scalar is length 1

**Decided:** the unit of domain state is an *entry*, which is always an array. `osc0_mute` is an entry of
length 1; `harmonic_volume` is an entry of length 512. Notification carries the index, so element
granularity survives.

**Why:** the three consumers pull in three directions and this is the only shape that serves all three.
The typed-input popup right-clicks **one bar**, so element addressing is required. The router wants
targets it can **enumerate**, and 12,288 of them is absurd. Serialization wants **one blob per array**,
not 1,536 properties.

**This is a change from the status quo, not a preservation of it.** Today each of the 1,024 harmonic
sliders registers its own string-keyed `APVTS::Listener` and holds its own `setEditableParameter()`
handle (`HarmonicEditor.cpp:207`, `:262`). Under this model `HarmonicEditor` registers 2–3 watches
instead of 1,024.

*Rejected:* **uniform scalars, 512 entries per array** (preserves today's wiring almost unchanged — but
reproduces the 12,288 arithmetic D6 rejected APVTS for in the first place) and **two explicit kinds,
scalar and bulk-array** (follows D6's own framing that bulk array data is a third kind — but costs two
APIs, two serialization paths and two router stories).

### DS3 — `atomic<float>` storage, a declared `Kind`, and a stride

**Decided:** every entry stores `std::atomic<float>`. The entry carries its **Kind** (Bool / Int / Float /
Enum) as metadata, and a **stride** saying how many floats make one logical element.

**Why float storage:** JUCE already does exactly this — `AudioParameterBool` and `AudioParameterChoice`
are floats with a step count, and `ParameterRegistry::getRawParameterPointer()` hands back
`std::atomic<float>*` for the four `AudioParameterInt` tuning parameters as readily as for a harmonic
volume. One read idiom across both systems, one serialization path, one concurrency model.

**Why the stride — and this one came from the developer pushing back.** The recommendation was
float-plus-Kind with no stride, which makes D9's curve *four* entries (`x`, `y`, `tension`, `count`) that
must agree about their length — an invariant nothing enforces, and exactly the class of bug with no
compiler error and no test. The developer asked why the structured-entry option was not recommended;
the honest answer surfaced that the objection to structs was **concurrency, not shape**: a 3-float
`BreakpointPoint` is 12 bytes, `std::atomic<BreakpointPoint>` is not lock-free on MSVC, so it falls back
to a mutex and cannot be read on the audio thread at all. The stride resolves both — a curve is **one**
entry of N points with **one** count that cannot desync, while storage stays `atomic<float>`.

*Rejected:* **genuinely typed storage behind a variant** (a boolean reads as a boolean with no `0.5f`
threshold anywhere — but costs variant dispatch on the audio-thread read path and three serialization
branches) and **a structured-entry escape hatch** (most faithful to how a curve editor thinks — but a
second entry species, a second serialization path, a second *concurrency design*, and no answer to what
"modulating a `BreakpointPoint`" would mean).

### DS4 — Fixed at construction; consumers resolve a string id once into a stable handle

**Decided:** the whole entry set is declared at construction. A consumer resolves an id **once** and
keeps the handle forever.

**Why this needed deciding rather than assuming:** `ParameterRegistry` is fixed at construction and
states its reason — *"a host's parameter list is fixed for the lifetime of a plugin instance."* **That
reason does not transfer**, because domain state is invisible to the host. So it was decided on its own
merits: pre-allocating everything is ~40 entries and ≈49 KB of harmonic storage across §16's eight
slots, which is nothing, and it buys the property `OvertoneEngine`'s contract already depends on — *"no
path reaching the audio thread looks a parameter up by name."* No registration, no resize, no handle
invalidation, ever.

*Rejected:* **dynamic registration** (nothing allocated for effects nobody instantiated, and the entry
list always describes what actually exists — but synchronisation against audio-thread readers at every
registration, plus handle invalidation) and **pre-allocated capacity claimed at runtime** (the router
enumerates only real targets, at the cost of a claimed/unclaimed state on every entry).

### DS5 — Version counters polled by the UI, not push notification

**Decided:** a write bumps an atomic version counter. The UI polls and refreshes what moved.

**Why — settled by a verified fact, not a preference.** `juce::MessageManager::callAsync` is
`(new AsyncCallInvoker{...})->post()` (`juce_MessageManager.h:127`) — a raw heap allocation per call.
The tier rule defines domain state as **modulatable-only**, so the router will eventually write these
values from the audio thread at control rate; `HarmonicEditor`'s current receive-then-`callAsync`
pattern would become one heap allocation per modulated value per tick. That is precisely what
`src/Tests/AllocationCounter.cpp` exists to catch and what `OvertoneEngine`'s contract forbids. **So the
APVTS-consistent option is the one with a known failure mode, not the safe default.**

**It also coalesces for free:** a preset load changing all 512 bars is one refresh, not 512 callbacks.

**Cost:** up to one tick (~16 ms) of latency, and a poll that runs whether or not anything changed.

*Rejected:* **push on the writing thread, listeners marshal** (one notification idiom in the plugin
rather than two, zero latency — but the RT violation above) and **a registry-owned queue guaranteeing
message-thread delivery** (nicest API, listeners get a plain callback with no threading rules — but it
is a lock-free queue plus a drain mechanism the plugin does not have).

### DS6 — Extract an `EditableParameter` interface; APVTS and domain state both adapt to it — **BUILT 2026-08-28**

**Decided:** `ParameterEditable::getEditableParameter()` returns an abstract `EditableParameter*`
carrying the nine operations the popup actually uses. `RangedAudioParameter` gets a thin adapter; a
domain-state `(handle, index)` gets another.

**Built 2026-08-28**, and deliberately in its own commit *before* any storage moved, so a popup
regression could only be attributed to one of the two. Both adapters exist; the popup branches on
nothing. Three things the design did not anticipate, all now in
`docs/conventions.md` and the mirrored docs: the two adapters cannot share a self-write guard (the
APVTS echo arrives *inside* the write, the polled one a tick later, so the latter remembers the version
its write produced instead of raising a flag); a widget owning its adapter must dismiss its popup in its
own destructor, because the `ParameterEditable` base outlives the derived class's members; and the
APVTS adapter notifies synchronously when already on the message thread, because the test executable
runs no dispatch loop and a `callAsync`-only path is unobservable from a unit test.

**Why the obvious cheap alternative is dead, verified rather than argued.** Faking a
`RangedAudioParameter` for domain state fails on JUCE's own assertions: `beginChangeGesture()` and
`endChangeGesture()` both carry `jassert(parameterIndex >= 0)` with the comment *"This method can't be
used until the parameter has been attached to a processor!"* (`juce_AudioProcessorParameter.cpp:65-90`).
An unattached parameter has index −1, so it asserts on **every typed entry** in Debug — and the gesture
calls would have to be edited out regardless, so it saves nothing.

**The popup's real dependency is small** — `getName`, `getLabel`, `getNormalisableRange`, `getText`,
`convertTo0to1`, `getValue`, the three gesture calls, and `add`/`removeListener`. After this, APVTS and
domain state are equal citizens and every future widget works against both with no branching, which the
inserts will need.

**One consequence to carry:** the popup also calls `parameter.addListener(this)`, and under DS5 domain
state deliberately has no `AudioProcessorParameter::Listener`. So the popup grows a polled-refresh path
alongside its listener one.

*Rejected:* **a second construction path inside the popup** (smallest diff, and the APVTS path provably
cannot regress — but every future widget wanting both sources repeats the branch) and **an unattached
`RangedAudioParameter` subclass** (leaves `ParameterEditable`'s signature literally unchanged — rejected
on the assertion evidence above).

### DS7 — Readable properties for scalars, one packed blob per array

**Decided:** an entry of one element writes a readable property; a multi-element entry writes one packed
binary property. The rule is mechanical — element count > 1 — so there is no per-entry judgement call.

**Why not blobs everywhere:** `PresetSerializer`'s plain-text path exists for one stated reason —
*"it is readable and git-diffable, so a fixture can be hand-authored, reviewed, and diffed when a test
breaks."* A base64 blob is opaque to all three. Splitting on element count keeps fixtures hand-editable
exactly where a human reads them (mute, polarity, counts, insert toggles) and compact exactly where a
human never would.

**Why not properties everywhere:** one property per element is 1,536 XML attributes per oscillator,
~12,288 across eight slots, and presets in the hundreds of kilobytes — parsed on every preset load and
every host session restore. Packed, the same array is ~2.7 KB of base64.

**Verified:** a `juce::var` holding a `MemoryBlock` stringifies via `toBase64Encoding()`
(`juce_Variant.cpp:440`), so binary properties survive the XML round-trip with no encoder of our own.

### DS8 — A version stamp written from day one, not yet gated; explicit, tested tolerance rules

**Decided:** the `DOMAINSTATE` node carries a `version` property, written always and read by nothing
yet. Load follows stated rules and returns a `LoadResult`.

The rules, each one a unit test:
- in the layout, absent from the tree → **reset to default**
- in the tree, absent from the layout → **ignored**
- element-count mismatch → **copy `min()`, remainder to default**
- malformed blob → **default, and counted**

**Why the stamp now:** domain state is new data with zero presets in the wild, so this is the cheapest
moment a stamp will ever cost — one property. It gives §12's preset version-gating something to switch
on later for the whole preset at once, with no migration.

**Why not gate now:** §12 is a *whole-preset* decision. Gating this node while the APVTS half stays
ungated would make a preset half-checked, and would settle §12 piecemeal by whichever node happened to
need it first.

**The `LoadResult` is a deliberate departure from existing behaviour**, which `PresetSerializer`'s own
doc flags as a defect: *"Loading is failure-tolerant and completely silent… A corrupt preset is
indistinguishable from one that loaded."* New code does not inherit that for free.

*Rejected:* **silent tolerance matching `PresetSerializer`** (one consistent story across the whole
preset — at the cost of carrying a known defect into code that could avoid it for free) and **stamp and
gate now** (strongest correctness, no deferred work — but two halves of one preset obeying different
rules).

### DS9 — All storage private behind one write choke point, split by thread; undo added later

**Decided:** no undo is built. All storage is private, and every write goes through a single `set()` —
stated as an enforced invariant, not a convention.

**Why the retrofit is cheap here when it was not for APVTS.** `ParameterRegistry` carries an unused
`UndoManager` constructor purely as groundwork, because *"undo has to be wired in at construction, and
retrofitting it later would mean changing every construction site."* That is **JUCE's** constraint, not
ours. With one choke point, adding undo later is one function's worth of change and no call site moves.
Without one, it is exactly the expensive search-and-replace that constructor exists to avoid.

**The thread split is structural, not documentary.** A `juce::UndoableAction` is a heap allocation, so an
audio-thread write must never record one. Separating the paths by signature means an RT caller cannot
reach the recording path by accident.

*Rejected:* **wire undo now** (domain state and APVTS could share one `UndoManager` from the start, and
mixed transactions get settled while the surface is small — but it builds undo before any consumer asked,
against an `UndoManager` the plugin uses nowhere) and **no shaping at all** (least code, no invariant to
police — but it forfeits the cheap retrofit and leaves the two write paths undistinguished).

### DS10 — Entries hold the base value only; a modulated read stays additive

**Decided:** the layer stores exactly what the user set and what gets serialized. Modulation is applied
downstream by whoever reads. There is no `setFromModulation()`.

**Why — decided by D3, not by the router.** Under D3 the chain evaluates **per sounding voice**, and D4
makes the base arrays that chain's input. So a per-harmonic value's modulated result is per-voice:
**32 different values for one entry element at one instant**. A single modulated mirror in the registry
cannot represent that, and would be wrong for exactly the headline case this whole design is built
around.

**Nothing is foreclosed.** All reads already go through `get(handle, index)`, so a modulated accessor is
additive whenever the router lands.

**This corrects a shape approved one decision earlier.** DS9's illustration carried a
`setFromModulation()`; it was carrying an assumption that had not been tested against D3, and it does
not survive. Recorded rather than quietly dropped.

*Rejected:* **base plus a modulated mirror per element** (simplest consumer code, and §4.4's live value
line reads straight from the registry — but correct only for global, non-per-voice targets, so
per-harmonic modulation needs a second mechanism anyway) and **no shaping at all** (most honest about
the router being ungrilled — at the cost of re-opening this file rather than slotting an accessor in).

### DS11 — Defaults are declared as a generator and materialised into an array at construction

**Decided:** the layout declares a `float(int index)` generator. The entry evaluates it **once** at
construction into a stored default array. Reset is a `std::copy`.

**Why a generator at all:** "an entry has a default value" is false here. `ParameterConfigs`'
`harmonicVolumeDefault(h)` is `0.67f/(h+1)` — the saw — and its own doc calls that expression
load-bearing in more than one place; `harmonicPhaseDefault(h)` alternates. D5 states the requirement
plainly: **the plugin must still open by default on a saw wave.** A single float cannot express that.

**Why materialise rather than keep calling it:** DS8's tolerance rules lean on reset hard — every
missing, mismatched or malformed entry resets — so reset must be correct *and* cheap. A stored array
makes it a `memcpy`, identical in cost for a constant and a formula, and callable from anywhere.

**Cost:** a second copy of each array (49 KB → 98 KB) and one `std::function` per entry, both at
construction only.

*Rejected:* **store the generator and call it per reset** (one representation of a default, no copy to go
stale — but 512 indirect calls per reset, and reset unusable from any real-time path) and **a plain
default float per entry** (simplest declaration — but the saw formula moves outside the layer that owns
the data, and DS8's reset rule can no longer restore it).

### DS12 — One `DomainStateWatcher` owned by the editor, with per-consumer rate divisors

**Decided:** a single `juce::Timer` compares version counters and fires only the consumers whose entries
moved. Each registration names a rate divisor.

**This is the plugin's first `juce::Timer`** — `grep` finds none anywhere in `src/`, and `BaseComponent`
is `juce::Component + LayoutParticipant` with no periodic hook. Worth stating the same way §22.8's
display work is flagged as the first audio→UI path.

**It also rules out a tempting non-answer:** "check the version during `paint()`" cannot work, because
JUCE only calls `paint()` when something invalidates — with no timer, nothing would ever trigger the
repaint.

**Why the editor owns it:** a headless instance, or one with its window closed, then runs no timer at
all — which is most of a plugin's life in a session. The divisors exist because the rate spread is real:
a mute button wants ~15 Hz, and the measured views of W3/W5 will want ~60.

*Rejected:* **each component inherits `juce::Timer`** (self-contained, the pattern most JUCE code uses,
nothing central to build — but N timers, the tick rate decided N times, and no single place to see what
is watched) and **a poller owned by the processor** (independent of whether a window is open, useful if
anything non-UI ever wants notification — but it ticks with nothing to refresh most of the time).

### DS13 — The layer ships as pieces 1–4; the façade lands with the arrays — **DISCHARGED 2026-08-28**

**Decided:** the infrastructure plan delivers `DomainStateRegistry`, `DomainStateConfigs.h`,
serialization, and `DomainStateWatcher`. **DS6's `EditableParameter` refactor is not in it** — it moves
to whichever plan moves the harmonic arrays off APVTS.

**Discharged as decided.** The layer shipped 2026-08-27 without the façade; the façade shipped
2026-08-28 as the first chapter of the plan that moved the arrays, where it had a real consumer to be
shaped by. The staging held up: had the façade landed with the layer, it would have been designed
against one adapter and no user.

**Why:** piece 5 is different in kind. It has *no consumer* until the arrays move — mute and polarity are
buttons, not typed-input widgets — and it refactors code that plans A–D shipped and that works today.
Landing it beside its real consumer means it can be verified by right-clicking a bar, instead of being a
regression risk taken early against an interface nothing uses yet.

*Rejected:* **all five pieces in plan 1** (the layer ships complete, the arrays plan becomes pure data
movement — but it refactors `ParameterEditable`, `ParameterPopupComponent`, `KnobComponent`,
`TextLabelDraggableComponent` and the harmonic bars against an interface with no domain-state user) and
**pieces 1–3 only, watcher with the module** (best verification story — fully unit-testable, no UI, no
timer — but a layer that cannot notify anyone until plan 2, and a watcher shaped by one consumer).

### The resulting plan order

1. **`2026-08-25_domain-state-layer.md`** — pieces 1–4. *Active.*
2. **`2026-08-25_oscillator-output-module.md`** — O1 + O2, the first consumer. ⛔ blocked on 1.
3. **`2026-08-27_harmonic-arrays-to-domain-state.md`** — the Frequency array (D5) and the arrays off
   APVTS (D6), carrying DS6's façade. *Finished 2026-08-28*, six chapters.
4. **`2026-08-28_computed-waveform-display.md`** — the waveform display's computed view (W1).
   **Finished 2026-08-29.**
   *Written 2026-08-28, not started.*

Plans 3 and 4 were deliberately unwritten at the time: the 1–2 cap applied, and both depended on how 1
and 2 landed. Plan 3 was written on 2026-08-27 from a further grilling session that settled its ten
migration decisions, and plan 4 on 2026-08-28 from a short question round that settled the three things
W1–W5 had left open — the reconstruction technique, the vertical scale, and where the block's options
live.
