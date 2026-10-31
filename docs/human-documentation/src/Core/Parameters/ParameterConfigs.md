# ParameterConfigs.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- Its consumer: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- The engine whose behaviour the strategy fields switch: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- Sibling constants file with the same origin date and the same open centralization question: [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md).
- [`docs/lessons.md`](docs/lessons.md) — the 2026-07-16 pitch-modulation entries, which are where the strategy fields came from.

## Role
A header-only class -- a named scope with a deleted constructor, never instantiated -- holding every parameter's ID, range, step and default, plus the harmonic ID-construction/parsing helpers and the engine's pitch-update strategy switches.

## Design reasoning

**Two group-level facts joined the file 2026-07-26, and both are about the parameter set rather than any one parameter.** `parameterTreeID` (`"PARAMETERS"`) was a string literal repeated in both `ParameterRegistry` constructors; it is part of the **saved state**, so a preset written under one tree name will not load under another, which makes it exactly the kind of value that should not be retyped per constructor. `tuningParameterCount` (5) was the `5` in `OvertoneEngine`'s `std::array<float, 5>` snapshot, which appeared in two places plus a five-element initializer list — adding a sixth tuning parameter needed all three changed together, with nothing to catch a miss. Both live here rather than in [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md) because they are parameter-system vocabulary, not plugin-wide facts.

**IDs are constructed, not enumerated.** With 512 harmonics there is no listing 1024 parameter names, so `harmonicVolumeID(i)`/`harmonicPhaseID(i)` build them (`harmonic_<i>_volume`), and `harmonicIndexFromVolumeID()`/`harmonicIndexFromPhaseID()` parse the index back out. The round trip matters because JUCE's listener callback hands back a `juce::String` ID, so [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) has to recover *which* harmonic changed — the parse functions exist for exactly that callback.

**Defaults are formulas, and they encode musical intent.** `harmonicVolumeDefault(i) = 0.67f / (i + 1)` is a **sawtooth** amplitude series — this is the "standard series" the slope control blends toward and that the 0.5 snap in [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) snaps to, so the same expression is load-bearing in three places. `harmonicPhaseDefault(i)` alternates `0.5f`/`0.0f` on even/odd harmonics: the alternating-sign construction that gives the default preset a deliberately **low peak-to-RMS crest factor**. That is not incidental tidiness — it is why applying `frequencyOffset` was once reported as a volume bug, and the investigation confirmed RMS stays flat while the peak moves because the offset breaks the exact-integer ratios that phase relationship depends on.

**Ranges are stated as separate min/max/step/default values rather than range objects**, so the same numbers can be read by both the registry (to build parameters) and any UI that needs to display or clamp them, without either owning the other's representation.

**Steps became explicit 2026-07-26, and the reason is that an interval is not cosmetic.** `juce::RangedAudioParameter::convertFrom0to1()` wraps its result in `snapToLegalValue()`, and `AudioParameterFloat::setValue()` calls *that* inherited overload rather than `NormalisableRange`'s own non-snapping one — so a range's interval rounds the value the engine reads, and separately decides what `getNumSteps()` reports to the host. Before this, `coarsePitch` was built through `AudioParameterFloat(id, name, min, max, default)`, whose 3-argument form delegates to `{min, max, 0.01f}`: the parameter was quantized to a hundredth of a semitone by a number written nowhere in this project. The change is behaviour-preserving — `coarsePitchStep` is exactly the `0.01f` JUCE was already supplying — and all three null-test baselines stayed bit-identical, which is what makes that claim checkable rather than asserted.

**A coincidence the explicit step converts into a stated relationship — and which stopped being a coincidence entirely on 2026-08-24.** `coarsePitch`'s tuning field printed two decimal places from `TextLabelDraggableConfig::getDecimalPlaces()`, while JUCE's implicit interval happened to be `0.01` — also two decimals. They agreed by accident: the component read the config, the parameter read a JUCE default, and neither knew the other existed. Stating the step here made the relationship visible but still unenforced. It is now *derived*: `ParameterRegistry`'s `decimalsForStep()` turns each parameter's step into its printed decimals, so there is one number rather than two that happen to match. **The harmonic parameters are the stated exception** — their `0.0000001f` step is the deliberately-kept alternative described below, so there is nothing meaningful to derive from and they state 3 places outright.

**The four `AudioParameterInt` parameters deliberately have no step constant.** `AudioParameterInt`'s constructor builds its own `NormalisableRange` with `interval = 1.0f` and a round-to-int snap lambda internally, ignoring anything a caller passes — so `octave`/`semitone`/`cent`/`frequencyOffset` have a step of 1 *structurally*, not by authorship. An `octaveStep = 1` would look like configuration while changing nothing, which is the rejected option here: **a constant nobody can honour invites a change that silently does nothing**, so the fact is stated as prose in the header instead. The same rule was applied twice more in the same pass, to the slope control's `0..1` domain and the zoom slider's integer step.

**Volume and phase get separate range constants despite sharing `0..1`.** `harmonicVolumeMin`/`Max`/`Step` and `harmonicPhaseMin`/`Max`/`Step` duplicate the same three numbers. The rejected alternative was one shared set, which is less typing but assumes the coincidence is permanent: a gain and a fraction of a cycle are different quantities that happen to occupy the same interval today. Separate constants mean either can gain a dB range or a skew by changing a number, instead of needing the shared set unpicked first.

**These six constants also closed a coverage gap, not just a step gap.** Until 2026-07-26 the 1024 harmonic parameters' min and max lived in a `range0to1` local inside `ParameterRegistry::createParameterLayout()` — not here at all, despite this file's own header promising "every parameter's ID, range and default, in one place". That claim only became true when they moved.

**The four pitch parameters are four independent controls over one quantity, not a hierarchy.** `computeTunedFrequency()` sums them into a single semitone offset and applies one `2^(n/12)` ratio, so nothing is applied in stages and all four sitting at 0 is what "no transposition" means. Units: `octave` in octaves, `semitone` in integer semitones, `cent` in hundredths of a semitone, `coarsePitch` in semitones as a float.

**`coarsePitch` and `semitone` share a unit and a range on purpose — the difference is continuity, not scale** (confirmed by the developer 2026-07-26). `coarsePitch` is a float "for the ability of smooth pitch slides"; `semitone` steps. Stepped transposition and continuous pitch movement are different musical acts, so they get separate controls rather than one control with a configurable step size — which would have forced every user of it to pick a side.

That also explains why the live-retuning machinery exists at all. A parameter that only ever lands on integers does not need a mid-note retune to sound right; a sliding one does. So `coarsePitch` is the parameter [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md)'s `retuneHarmonics()` and the `pitchUpdateStrategy` switch below have to keep up with, and the reason `SampleAccurate`'s host-block granularity limit is a real constraint rather than a theoretical one.

**The three trailing fields are not parameters at all — they are engine strategy switches**, and they are mutable (`inline`, non-`const`) rather than `constexpr`: `pitchUpdateStrategy`, `pitchRetunePeriodSamples`, and `frequencyOffsetAliasingEnabled`. They live here because they are *about* parameters (how parameter changes propagate to sound), but they are compile-time-authored developer switches, not user-facing values.

- **`pitchUpdateStrategy`** selects `SampleAccurate` (dirty-check every sample) or `Periodic` (check every `pitchRetunePeriodSamples`). Both exist because the trade-off is real and unsettled: sample-accurate response versus per-sample cost.
- **`pitchRetunePeriodSamples = 64`** is deliberately **independent of the host buffer size**, so behaviour does not change when a user changes their audio device's block size.
- **`frequencyOffsetAliasingEnabled = false`** makes negative-frequency fold-back an **explicit opt-in**. When `frequencyOffset` pushes a harmonic's frequency to zero or below, the choice is between silencing it and letting it fold back to its positive mirror. Silence is the default because the fold-back is an aliasing artifact; the flag exists so the artifact can be enabled deliberately rather than happening unnoticed.

**The anchor amplitude envelope's eight parameters joined 2026-08-23, and the decision that shaped them is that they are real APVTS parameters at all.** The envelope's Phase-1 interface was built *before* anything read it, which only works because the knobs and graph handles bind genuine `juce::RangedAudioParameter`s from the start. The rejected alternative was dummy state — a temporary non-parameter constructor for the knob widget plus plain floats behind the graph — and it lost because every binding would then have to be written twice and the first set deleted. Registering them early costs nothing in audio terms, since nothing consumed them until the engine hookup, and it makes the drag behaviour genuine rather than simulated.

**Three tensions, not five.** Hold and sustain are flat by definition, so there is no curve between two equal levels to bend and therefore no parameter to bend it with. `0.5` is the linear midpoint rather than an endpoint, which is what makes the default a neutral resting position instead of one extreme of the travel.

**Sustain is stored in decibels, not as a linear gain**, and the reason is perceptual rather than notational: a linear sustain control spends most of its travel across a region the ear barely separates, so most of the knob would do almost nothing audible. The `−60 dB` floor was chosen partly because it doubles as silence for free — `juce::Decibels::decibelsToGain(db, −60.0f)` returns exactly `0` at the floor, so a silent sustain needs no special case anywhere downstream. Conversion to a linear gain belongs once per block in the engine, never per sample.

**Sustain is skewed as well as being in decibels, and the two do different jobs** (2026-08-23). Decibels stop a linear *gain* control wasting its travel on a region the ear barely separates. They do not stop every decibel being equally wide — and a decibel near 0 dB matters far more than one near the floor. Unskewed over `-60..0 dB`, the drop from -30 to -40 dB got **five times** the travel of the drop from -2 to -4 dB, which is exactly backwards for a control a player reaches for to set how loud a held note sits.

`ampEnvSustainCentreDb = -6.0f` fixes it by anchoring half the travel on half the perceived volume. Measured against the old linear range, -2..-4 dB goes from 3.3% of the control to **16.5%**, while -30..-40 dB goes from 16.7% to **1.0%**. **The cost is accepted knowingly and is at the quiet end:** below roughly -25 dB the travel compresses hard, and the last 20 dB occupies well under a percent — dialling an exact -45 dB sustain is effectively impossible. That is the trade, not an oversight: precision is spent where notes actually sit.

It changed no audio and no preset behaviour — the skew affects only how a control's travel maps to the value, and the test presets carry no `ampEnv` entries so every one of them uses the unchanged 0 dB default. It *did* move the sustain knob's drawn arc, since the arc reads the normalised position: -12 dB now sits at 23% of travel where it used to sit at 80%.

**The four times are skewed, and the skew is authored as a *centre* rather than as a skew factor.** A linear `0.1 ms – 16 s` range puts every musically ordinary time inside the first few percent of a control's travel. `ampEnvTimeCentreMs = 400.0f` is fed to `juce::NormalisableRange::setSkewForCentre()`, so half travel lands on 400 ms — stating the musical fact ("the middle of the knob should be 400 ms") instead of the arithmetic consequence of it (a skew of ≈0.188, a number nobody can sanity-check).

**Only the minimum varies between the four times; max, step and skew are shared.** Hold floors at `0` where attack/decay/release floor at `0.1 ms`, because a five-stage envelope has to be able to behave as a four-stage one, so "no hold" must be reachable rather than merely approachable. Everything else is one shared constant each, so the rejected shape — four independently hand-built ranges — cannot drift apart stage by stage. The range *object* is built in [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md), not here, because this file states ranges as separate numbers and deliberately vends no range objects.

**These constants carry a unit suffix (`Ms`, `Db`) where no other group in the file does.** This is the first group that mixes units — four milliseconds values sitting beside one decibel value — and an unsuffixed `ampEnvSustainMin` reads as another time. The suffix is therefore doing disambiguation work rather than decoration; the three tensions are unitless and carry none, which keeps the suffix meaningful.

**The steps were chosen as display precision (developer's call, 2026-08-23):** `0.01` ms, `0.01` dB, `0.001` tension. The rule applied is the one `coarsePitchStep` already states — a step matches the decimals its field prints, so the stored value and the shown value cannot disagree. Two alternatives were put up and lost: effectively-continuous steps in the harmonic parameters' `0.0000001f` style (snapping never observable, but the step/display relationship is given up), and coarser host-friendly steps of `0.1`/`0.1`/`0.01` (smaller `getNumSteps()` counts for hosts that expose it as a keyboard increment, at the cost of visible quantization in a field).

**The `ampEnv` prefix sidesteps the per-slot naming question rather than answering it.** It marks this as the *anchor* envelope, distinct from the generic AHDSR modulators that will be slot-numbered when they arrive. Because the anchor has no slot, it needs no slot-numbering scheme — so this deliberately is **not** an attempt to settle the open per-slot parameter-naming question below.


## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**A gap-period file.** Its header dates it **2026-05-03**, but it first enters git at `d01275f` (2026-06-26) — created after the old repository's last commit and only tracked once the CMake repo began. In the old repo, parameter IDs were **raw string literals built at the call site**: `OvertoneEngine::noteOn()` read `registry.getParameterValue("Harmonic " + juce::String(harmonicIndex) + " volume")`. So this file's real contribution was replacing an ad-hoc string convention duplicated across engine and editor with one authoritative construction point — and the ID format changed in the process (`"Harmonic 3 volume"` → `harmonic_3_volume`).

**The idea predates the file by five months, and it was asked for explicitly — 2025-12-25.** Recovered
from the ChatGPT export 2026-07-25: while debugging MIDI iteration, the developer broke off to ask for
exactly this file, and named its model outright:

> "instead of using strings in place, a much better approach for me would be to have a singular place
> where these strings are initialized, such that I can reference them **in a similar vein I do my
> ColorManager or FontManager** … I'd like being able to do that in some sort of ParameterManager that
> does the same thing but allows for **dynamic assignment**, so if I ever update the harmonicAmount
> parameter, it just works"

Three things follow. This was a **deliberate 2025 decision**, not incidental tidying during the
repo migration — the gap-period file above is the *implementation* of a request made months earlier.
It is another instance of the **Manager pattern spreading by precedent** rather than by fresh argument
(see [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md)).
And the **"dynamic assignment"** requirement — IDs that keep working when `harmonicAmount` changes — is
the direct ancestor of the centralization work in `docs/plans/2026-07-17_codebase-cleanup.md` Chapter 4,
which is still finishing the job he described here.

**A casing fix came with the convention pass**: `FrequencyOffsetID` → `frequencyOffsetID` at `cb3710c` (2026-06-27), part of the same standardization sweep that renamed `ColourManager`.

**The tuning parameter definitions arrived at `00dbac6`** (2026-06-27), alongside [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) — the five ID/min/max/default groups.

**The three strategy fields are the newest content and came out of a debugging arc**, not a design session. They were added at `8cbc7dd` (2026-07-16) with the live-retuning work, and each is a decision forced by a bug found in manual testing:
- `pitchUpdateStrategy`/`pitchRetunePeriodSamples` exist because live retuning needed a dispatch policy at all.
- **`frequencyOffsetAliasingEnabled` exists because of a corrected mistake.** `frequencyOffset` had originally been folded into the *fundamental* before the per-harmonic multiply — which kept the harmonic series perfectly harmonic no matter what the offset was, defeating the control's purpose. Moving it to a **per-harmonic additive Hz shift** produced the intended detune/atonal effect and, as a side effect, made negative frequencies reachable. The flag is the decision about what to do when that happens, made explicitly rather than left as unguarded behaviour.

## Open questions / friction with Plugin-vision

- **This file is a named target of the Chapter 4 centralization pass**, together with [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md). What earns a place here versus staying local to a component is not yet a stated criterion — see `docs/plans/2026-07-17_codebase-cleanup.md` Chapter 4.
- **The strategy fields are mutable globals with no synchronization.** They are read on the audio thread (`OvertoneEngine::processBlock`) and are non-`const`, so anything that ever writes them at runtime — a future console command, per [`docs/plugin-vision.md`](docs/plugin-vision.md) §14 — would be a data race. Today nothing writes them, which is why it is latent rather than broken.
- **`SampleAccurate` does not deliver what its name promises.** Pitch updates are capped at host-block granularity by JUCE's own VST3 wrapper, not by this code — a constraint traced and recorded in the active plan (Chapter 6.5), awaiting an accept-versus-bypass decision. The enumerator name will be misleading until that is settled.
- **IDs are flat and unnamespaced — for the original group only, as of 2026-09-05.** §17's section separability requires section-namespaced stable IDs, and `octave` still carries no section prefix, so a second generator would collide on it. The harmonic chain's three parameters are the first that do not: they are `osc1_basics_*`, carrying the oscillator index before a second oscillator exists. The old names are deliberately *not* being migrated — a host derives its own parameter id by hashing the string one, so renaming repoints saved automation at nothing, and that cost applies to them exactly as it would later apply to these. See [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).

## Reference

All members are `static inline` / `static constexpr` data members of `class ParameterConfigs`, whose constructor is deleted.

**Harmonic helpers — this whole group is gone as of 2026-08-28.** Both arrays moved to domain state,
taking their IDs, ranges, steps, defaults and index-recovery helpers with them: `harmonicVolumeID`,
`harmonicPhaseID`, `harmonicIndexFromVolumeID`, `harmonicIndexFromPhaseID`, `harmonicVolumeDefault`,
`harmonicPhaseDefault`, and both `Min`/`Max`/`Step` trios. They are declared as two entries in
[`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md)
now, so there is no per-harmonic ID to build and nothing to recover an index from. **Nothing in this
file is per-harmonic any more**, which is why it no longer reads the harmonic count either — the two
`Min`/`Max`/`Step` trios were kept deliberately separate right up until they left, on the grounds that
a gain and a fraction of a cycle are different quantities that happened to coincide.

**Tuning parameters** (one line per parameter; each contributes an ID plus min/max/default, and a step where one is authorable):
- `octaveID` — int, −4..4 **octaves**, default 0. Step of 1, structural.
- `semitoneID` — int, −48..48 **semitones**, default 0. Step of 1, structural.
- `centID` — int, −100..100 **cents** (hundredths of a semitone), default 0. Step of 1, structural.
- `coarsePitchID` — float, −48.0..48.0 **semitones**, step **0.01**, default 0.0. Continuous, for smooth pitch slides; see Design reasoning for why it is not redundant with `semitoneID`, and for why the step is spelled out.
- `frequencyOffsetID` — int, −10000..10000 Hz, default 0. Step of 1, structural.

**Anchor amplitude-envelope parameters** (added 2026-08-23; five stage values plus three curve tensions):
- `ampEnvTimeMaxMs = 16000.0f` / `ampEnvTimeStepMs = 0.01f` / `ampEnvTimeCentreMs = 400.0f` — the maximum, interval and skew centre shared by all four times. The centre is fed to `setSkewForCentre()`, not read as a value.
- `ampEnvSustainCentreDb = -6.0f` — sustain's own skew centre, fed to `setSkewForCentre()` the same way. Half the control lands on half the perceived volume.
- `ampEnvAttackID` — float, `0.1`..`16000` **ms**, default `2.0`. Skewed.
- `ampEnvHoldID` — float, `0.0`..`16000` **ms**, default `0.0`. Skewed; the only time reaching 0.
- `ampEnvDecayID` — float, `0.1`..`16000` **ms**, default `500.0`. Skewed.
- `ampEnvSustainID` — float, `−60.0`..`0.0` **dB**, step `0.01`, default `0.0`. Skewed on `ampEnvSustainCentreDb`; `−60` means silence and prints as `-inf`.
- `ampEnvReleaseID` — float, `0.1`..`16000` **ms**, default `50.0`. Skewed.
- `ampEnvTensionMin`/`Max`/`Step`/`Default` — `0.0`/`1.0`/`0.001`/`0.5`, the unitless range shared by all three tensions; `0.5` is linear.
- `ampEnvAttackTensionID` / `ampEnvDecayTensionID` / `ampEnvReleaseTensionID` — the three bendable stages. Hold and sustain are flat, so they have none.

**Oscillator output parameters** (added 2026-08-27):
- `oscVolumeID` — float, `−60.0`..`0.0` **dB**, step `0.01`, default `0.0`. Skewed on `oscVolumeCentreDb`; `−60` is silence and prints as `-inf`. Deliberately the same shape as `ampEnvSustainID` — same quantity, same unit — with the two constant sets kept separate only so one could later move without dragging the other.
- `oscVolumeCentreDb = -6.0f` — its skew centre, fed to `setSkewForCentre()`. Same reasoning as sustain's.

**Harmonic chain — the locked slot** (added 2026-09-05; the first parameters carrying an oscillator index):
- `basicsPhaseID` = `"osc1_basics_phase"` — float, `0.0`..`360.0` **degrees**, step `0.1`, default `0.0`. Added to every harmonic's phase in the shared cook. Degrees on the outside, a 0..1 cycle fraction everywhere inside the engine, converted exactly once at this boundary. The range stops at 360 rather than wrapping, because a control whose two ends mean the same thing is easier to read than one that keeps going.
- `basicsRandomizeID` = `"osc1_basics_randomize"` — float, `0.0`..`100.0` **percent**, step `0.1`, default `0.0`. The **half-width** of a symmetric per-note phase roll, not a range: 100 % is ±half a cycle. Symmetric so raising it widens the spread without dragging the average start point off the phase setting; exactly 0 at the default, which is what keeps a null baseline reproducible.
- `basicsCountID` = `"osc1_basics_count"` — int, `1`..`Constants::harmonicAmount`, default `Constants::harmonicAmount`. Step of 1, structural. Truncates at the **end** of the chain, after every insert.

All three are APVTS rather than domain state because each is a scalar a producer would plausibly automate — sweeping harmonic count is a classic additive gesture, which is the specific argument for it being a parameter despite being an integer. Phase and randomization are **floats** despite showing whole numbers on their faces: both become modulation targets once the router exists, and a modulated value snapping to whole degrees or whole percent would quantise an LFO sweep audibly.

**Parameter-set facts** (not any one parameter):
- `juce::String parameterTreeID = "PARAMETERS"` — the APVTS root node's type name; part of saved state.
- `constexpr int tuningParameterCount = 5` — size of the engine's per-block tuning snapshot.
- `constexpr int ampEnvParameterCount = 8` — the envelope group's size, for anything snapshotting it as a fixed-size array.

**Engine strategy switches** (not parameters):
- `enum class PitchUpdateStrategy { SampleAccurate, Periodic }`.
- `PitchUpdateStrategy pitchUpdateStrategy` — currently `SampleAccurate`.
- `int pitchRetunePeriodSamples = 64` — `Periodic` only; independent of host buffer size.
- `bool frequencyOffsetAliasingEnabled = false` — when true, harmonics driven to non-positive frequency fold back to their positive mirror instead of being silenced.

## The insert blocks (2026-09-05)

Forty parameters arrived at once — five blocks of three depths plus five generic values — and the
single idea behind all of them is a split that costs nothing to get right now and cannot be fixed
later.

**A block is an identity; a position is where that identity currently sits.** `osc1_ins2_depthVol`
names a parameter that an *effect* owns, not one that the second slot from the right owns. Chain order
is separate state (an array of block indices in
[`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md)),
so dragging a slot permutes that array and rewrites no parameter at all.

**The rejected version is the obvious one, and it is why this is worth writing down.** Binding the
parameters to positions — slot 2's depth is slot 2's depth — is simpler, needs no order array, and
breaks the first time anything is dragged: every automation lane a producer wrote would silently
re-point at whichever effect slid into that slot. The developer caught this during the 2026-09-05
grilling session, correcting the planning session's own assumption. Do not "simplify" the indirection
away.

**All five blocks are declared whether or not anything occupies them**, because a host fixes its
parameter count at instantiation — there is no such thing as allocating a block when an effect is
placed. The cost is an inert lane in the automation list per empty block, which is the cheapest half
of the trade.

**The IDs carry `osc1_` from the very first release**, though only one oscillator exists. Naming is
frozen now and allocation is not: adding oscillator two later is new IDs, where *renaming* the
existing ones would break every saved automation lane pointing at them.

**Five generic parameters per block is an authored budget, not a derived number.** An effect maps its
own controls onto `p1..p5` and declares what they mean; the APVTS entry stays generic because what a
value measures depends on which effect occupies the block, and that changes at runtime while the
parameter list cannot. They are continuous rather than stepped for the same reason — a step chosen
here would quantise a control belonging to an effect that has not been written yet.

**Display names name the block, not the effect** — "Insert 3 Volume Depth", never "Remap Volume
Depth". The host builds its automation list once; a name mentioning the occupant becomes a lie the
moment that occupant is removed.

**The depths are percentages defaulting to 0**, so a freshly placed effect is inert until its depth is
raised. That is what lets an effect be placed and inspected without changing the sound, and it is what
keeps every existing null-test baseline valid once the engine starts walking the chain.

**Built in a loop where every other parameter group is written out by hand.** The forty differ only by
an index, so writing them out would be forty near-identical lines with forty chances to paste the
wrong ID beside the wrong name. Building IDs by concatenation is safe here and was not for the 512
harmonic parameters this pattern replaced: forty strings built once at construction on the message
thread is nothing, where 512 built inside note-on was the 2026-08-19 allocation bug.

## Counts as an edit (2026-10-24)

- 2026-10-24: `countsAsEdit()` excludes the pitch bend and mod wheel, because the developer treats them as performance gestures a preset saves but never as edits.

## Source files

**Documents this file:**
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h) *(header-only class; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Inserts/HarmonicChainState.h`](src/Generate/Overtone/Inserts/HarmonicChainState.h)
- [`src/Generate/Overtone/Inserts/HarmonicChainState.cpp`](src/Generate/Overtone/Inserts/HarmonicChainState.cpp)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

**2026-10-31:** `generatorID()` keeps generator 1's names frozen and derives the other seven, because a renamed parameter loses its saved automation.
