# DomainStateConfigs.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The automatable tier's equivalent file, which this one deliberately mirrors: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- Its consumer, the registry that allocates from these declarations: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md).
- The serialization path the node/property names below are written through: [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md).
- The tier rule this file's existence turns on: [`docs/glossary.md#automatable-and-modulatable-vs-modulatable-only`](docs/glossary.md#automatable-and-modulatable-vs-modulatable-only).
- [`docs/conventions.md`](docs/conventions.md) — the write-choke-point and polling rules that govern the layer this file declares.

## Role
A header-only class -- a named scope with a deleted constructor, never instantiated -- holding every domain-state entry's ID, kind, shape, range and default generator, plus the `ValueTree` node and property names that state is serialized under — and, because the declarations need them to state themselves, the `Kind` enum and the `DefaultGenerator` alias.

## Design reasoning

**Why a second declaration file exists at all.** The plugin has two value tiers. The automatable one is host parameters, declared in [`ParameterConfigs.h`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) and held in an APVTS. This is the other: state a preset must carry and a modulator must be able to reach, but that is invisible to the DAW's automation list. The split is not stylistic — it is a budget. The vision pre-allocates eight oscillator slots, and the per-harmonic arrays alone would be 12,288 host parameters across them, against roughly 800 for a five-insert effect chain on every lane. The insert count was never the problem; bulk array data is.

**Bulk continuous array data is a third kind the tier rule was never written against.** The glossary's rule splits *continuous and bounded* (→ APVTS) from *discrete, structural or boolean* (→ domain state). Per-harmonic volume is continuous and bounded, so the rule as written says APVTS — but the rule's own stated rationale is keeping the parameter budget for real sound parameters, and arrays break that rationale by an order of magnitude. So the rule gained a third case: *arrayed* continuous values are domain state however continuous and bounded each element is.

**One `Kind` alongside uniform float storage, rather than genuinely typed storage.** Every entry stores `float`; the kind is carried as metadata so the UI and serialization can still interpret a value. The precedent is JUCE's own: `AudioParameterBool` and `AudioParameterChoice` are floats with a step count, and `ParameterRegistry::getRawParameterPointer()` already hands back `std::atomic<float>*` for the integer tuning parameters as readily as for a harmonic volume. One read idiom across both tiers, one serialization path, one concurrency model.

*Rejected:* **typed storage behind a variant** — a boolean would read as a boolean with no `0.5f` threshold anywhere, but it costs variant dispatch on the audio-thread read path and three serialization branches.

**The stride exists because of a concurrency limit, not a shape preference.** The recommendation during design was float-plus-`Kind` with no stride, which makes a breakpoint curve *four* entries — position, value, tension, count — that must agree about their length, an invariant nothing enforces and exactly the class of bug with no compiler error and no test. The developer pushed back and asked why the structured-entry option was not recommended. The honest answer surfaced that the objection to structs was **concurrency, not shape**: a three-float breakpoint is 12 bytes, `std::atomic` of that is not lock-free on MSVC, so it falls back to a mutex and cannot be read on the audio thread at all. The stride resolves both — a curve is *one* entry of N points with *one* count that cannot desync, while storage stays plain atomic floats.

*Rejected:* **a structured-entry escape hatch** — most faithful to how a curve editor thinks, but it buys a second entry species, a second serialization path, a second *concurrency design*, and has no answer to what modulating a whole breakpoint would mean.

**A default is a generator, not a float, because "an entry has a default value" is false here.** The saw the plugin must open on is `0.67f / (element + 1)` across 512 harmonics, and the default phase series alternates. A single float cannot express either. Declaring the default as a function of `(element, lane)` keeps the formula inside the layer that owns the data — the rejected plain-float-per-entry option would have moved the saw formula outside it, at which point a reset could no longer restore it.

**Shapes are stated as separate `elementCount`/`stride`/`min`/`max` values rather than as range or array objects**, for the same reason the automatable tier states its ranges as loose numbers: the registry allocating storage and the UI clamping a value both read the same numbers without either owning the other's representation.

**`Kind` and `DefaultGenerator` are declared here rather than on the registry, which is a deviation from where the design plan first put them.** The plan declared both as nested types of `DomainStateRegistry`. That could not work once the layout builder lived in this file: the builder has to name a kind and a generator to state a declaration, so this file would have had to include the registry, while the registry includes this file for the layout — circular, and the reverse of the one-way direction the automatable pair already uses. Declaring them here and aliasing them back into the registry's scope keeps callers spelling `DomainStateRegistry::Kind` while the includes stay one-way.

**IDs are flat and carry no section prefix**, following the existing precedent rather than pre-solving it: they are unique only as long as there is one generator. Making both declaration files slot-aware is one change to two files and belongs in the change that introduces the eight slots, not half-built here.

**The layout version is written and read by nothing.** Whether a preset is rejected, migrated, or loaded blind is a whole-preset decision that has not been made, and gating this one node would leave a preset half-checked — a load that verified the domain-state node while ignoring every parameter would be worse than one that verified nothing, because it would look like it had checked. Writing the stamp now costs nothing and means the information exists when that decision is made.

**Two entries are declared, and they belong to a module this file's own plan does not build.** `osc_mute` and `osc_polarity` are the oscillator output module's booleans. They are here because a layout with nothing in it cannot be tested: the registry's construction, defaults, reset and serialization all need real entries with real defaults to be verifiable end to end. The module's plan then only has to build UI and engine wiring against entries that already exist and already persist.

### A fresh LFO curve rises, and snap starts off

The default curve was a falling ramp from one down to zero, and `lfo1SnapID` defaulted to on.

**Rising rather than falling** because a fresh assignment should start at the base value and move
away from it — that is what a depth reads as. A falling default starts a newly assigned modulator at
full deflection, which looks like the assignment has already changed the value before anything moved.

**Snap off rather than on** because a fresh curve should be drawn freehand; snap is a constraint the
user reaches for, not one they have to notice and switch off before the first drag behaves.

The generator was renamed `fallingRamp` → `risingRamp` in the same commit. It forwards to
`lfo1CurveDefault()` rather than restating the shape, so the card's double-click reset and the
registry's default cannot drift apart.

## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**Created 2026-08-26**, as the first file of the domain-state layer. It has no history before that.

Its content comes from a design session held 2026-08-25 that settled the OvertoneGenerator's architecture and hit a wall it recorded plainly: there was no domain-state infrastructure at all — nothing in `src/` held, serialized or modulated non-APVTS state. That single gap blocked four separate parts of the settled design, and the developer's decision was to build the layer immediately rather than ship the output module volume-only: *"we are going to need it and it will only get more expensive to implement later."*

**The chapter order changed before the first line was written.** The implementation plan ordered the registry first and this file second. That could not be executed as written — the registry's constructor builds its entries from this file's layout, and the registry's own tests need real entries with real defaults, so nothing about the registry could compile, be tested or be committed before this file existed. The developer chose to swap the two rather than fold them into one commit or decouple the registry from its layout, keeping both chapters as separately-verified commits.

**What is deliberately absent, and is not an oversight:** the harmonic arrays are not declared here. Moving them off APVTS is a separate change with its own consumer — the typed-input popup, which is hard-typed to `juce::RangedAudioParameter*` and would break the moment a harmonic bar stopped being a host parameter. Declaring the arrays here before that façade exists would leave right-clicking a bar silently dead.

## Open questions / friction with Plugin-vision

- **The eight-slot pre-allocation is not reflected here.** The vision's §16 gives every oscillator lane every parameter type, which makes flat IDs ambiguous the moment a second generator exists. This file follows the automatable tier's existing flat-ID precedent instead of pre-solving it, on the grounds that making both files slot-aware is one coordinated change rather than two independent ones. It is a known, dated debt, not a decision that this is correct long-term.
- **`Kind::Enum` is declared but nothing uses it yet.** It exists because the per-insert target toggles and the oscillator type selector both want it, and adding an enumerator later is cheaper than discovering the read idiom cannot express one.

## Reference

Everything in `class DomainStateConfigs`, exhaustively. Members are `static inline` / `static constexpr` data and `static` functions; nested `Kind`, `EntryDeclaration` and `DefaultGenerator` are member types, so every call site still spells them `DomainStateConfigs::Kind` and so on.

**Types:**
- `Kind` — enum class, four values: `Bool`, `Int`, `Float`, `Enum`. What a value means, not how it is stored.
- `DefaultGenerator` — `std::function<float(int element, int lane)>`. Produces one default; evaluated once per element/lane at registry construction.
- `EntryDeclaration` — struct holding `id`, `kind`, `elementCount`, `stride`, `rangeMin`, `rangeMax`, `defaultGenerator`. Everything the registry needs to allocate and initialise one entry.

**Serialized names** (every one of these is part of the saved state and cannot be renamed freely once presets exist):
- `domainStateTreeID` — `"DOMAINSTATE"`, the node attached to the parameter state tree.
- `entryNodeID` — `"ENTRY"`, one entry's node inside it.
- `entryIdProperty` — `"id"`, matched against the declared layout on load.
- `entryValueProperty` — `"value"`, readable text, written only for single-float entries.
- `entryDataProperty` — `"data"`, a packed little-endian float blob, written only for multi-element entries.
- `entryCountProperty` — `"count"`, how many elements the blob was written with.
- `entryActiveProperty` — `"active"`, how many of those were meaningful at save time.
- `versionProperty` — `"version"`, where `layoutVersion` is stamped.
- `layoutVersion` — `1`. Bumped when an existing entry's meaning changes, not when one is added.

**Entry IDs:**
- `oscMuteID` — `"osc_mute"`. Boolean, defaults false.
- `oscPolarityID` — `"osc_polarity"`. Boolean, defaults false.

**Functions:**
- `createEntryDeclarations()` — returns the complete entry set in allocation order. The single place the layout exists; called once from the registry's constructor. Allocates; message thread only.

## The two harmonic arrays (2026-08-28)

**The first array entry, and the first entry whose default is a formula rather than a constant** --
which is what `DefaultGenerator` was designed for and had, until now, no real user. 512 elements,
stride 1, 0..1, defaulting to the sawtooth the plugin opens on.

**Its default is snapped onto a 1e-7 grid, and that is not this tier's idea.** These values were APVTS
parameters until this date, carrying a `harmonicVolumeStep` of `0.0000001f` -- so
`juce::NormalisableRange::snapToLegalValue` rounded every stored value onto that grid. That is what the
engine has always read and what the three null-test fixtures were recorded with. Domain state has no
step and clamps only, so reproducing the grid here is what keeps those baselines valid across the move.

**The developer chose that deliberately, over the cleaner alternative.** Measured across the 512
elements: 494 of them differ between the raw formula and the snapped one, by at most 5.96e-08, which
works out to roughly 4.5e-07 RMS in the rendered signal -- comfortably under the null tests' 1e-04 fail
threshold, and it would have printed as `0.000000` either way. Storing the raw formula would have given
domain state the precision the step was costing and left no trace of a host-parameter artifact here;
the cost was that Chapters 2-4 of the migration would be "passing well under threshold" rather than
"bit-identical", weakening the attribution the migration's verification strategy rests on. Bit-identity
won.

**The snap is expressed through `juce::NormalisableRange` rather than by hand, and that detail is
load-bearing.** The obvious `std::round(v * 1e7f) / 1e7f` form disagrees with JUCE's own
`start + interval * std::floor((v - start) / interval + 0.5)` on **81 of the 512 elements, by up to a
full step**. Verified against all three fixtures, not reasoned about.

**`harmonicVolumeDefault()` is a named function, not just the generator's body**, because the harmonic
editor needs the same number for a bar's double-click reset target. Two copies of a series described as
"standard" would be exactly the pair that drifts.

**`harmonicVolumeDisplayName()` lives here too.** The rule that display names count partials from one
while elements count from zero came from the retired parameters, and it outlived them -- so it moved
here rather than being restated at the one place that builds an adapter. It is asserted in
`EditableParameterTests`, which no longer needs a UI to check it.

### And the phase array beside it

**Phase is declared as a second entry, not as a second lane of a strided one**, and three separate
reasons each carry that on their own: the two have different defaults, they could be given different
ranges, and **a version counter belongs to an entry** -- so two entries are what keep a phase edit from
telling the volume bank to repaint all 512 of its bars. There is a unit test asserting exactly that
independence.

**Its default is *not* snapped, and that is the interesting half.** Phase came off the same 1e-7 APVTS
step that forced volume's grid, but its defaults are 0.5 and 0.0 -- both exactly representable and both
exactly on that grid, so snapping them would change nothing. Verified against all 512 elements of all
three null-test fixtures rather than reasoned about. Reproducing a grid with no effect would only make
it look load-bearing, so `harmonicPhaseDefault()` is the plain alternating formula and says why.

**The alternating construction is a sound decision, not a formatting one.** 0.5 on even elements and
0.0 on odd gives the default preset a deliberately low peak-to-RMS crest factor, and it depends on the
partials sitting at exact integer frequency ratios -- so anything that breaks those ratios,
`frequencyOffset` in particular, moves the peak while leaving RMS flat. That has been reported as a
volume bug before; it is this relationship coming apart, working as designed.

### And the ratio array, which is new rather than moved (2026-08-28)

**The third of the three per-harmonic arrays the plugin was specified with at its inception**
(2025-10-26 — "3 arrays for `Volume[X]`, `Phase[X]` & `Frequency[X]`"), and the last to exist. Volume
and phase *moved* here from the APVTS; this one had never existed anywhere. It was dropped
provisionally for two reasons, both recorded in
[`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md):
to test pure saw setups, and because nothing in the algorithm had a use for it yet.

**A ratio of the fundamental, not a frequency in Hz.** A ratio keeps a partial's relationship to the
note when the note moves; storing frequencies would mean rewriting all 512 on every pitch change, and
would make "the fifth partial" something recomputed rather than something stored.

**The default is `element + 1` and the exactness is load-bearing.** Every integer up to 1024 is exactly
representable as a float, so `fundamental * (double) ratio[h]` reproduces the `fundamental * (h + 1)`
the engine computed before the array existed, **bit for bit** — which is what let a third array arrive
without moving a single null-test baseline. There is a unit test asserting both halves of that: exact
equality per element, and the multiply itself comparing equal in double.

**The range is `0 .. 2 × harmonicAmount`, and the width is forced rather than chosen.** The registry
**clamps generated defaults to the entry's range** — there is a test for exactly that — so any range
narrower than the top harmonic number would silently collapse every default onto the fundamental and
destroy the saw the plugin must open on. The octave of headroom above that is free: a stretched or
inharmonic series needs to place a partial *above* its harmonic number, and the engine already
silences anything past Nyquist, so the headroom polices nothing new.

**Storage only, deliberately: nothing edits it.** Its real consumer is the remap insert, and designing
a third bar row against no user is what that decision declines to do. It has no display-name or
decimals helper for the same reason — those exist for the two arrays that have an editor. What it does
have from day one is serialization, a modulation target, and an engine that reads it.

## The three chain entries (2026-09-05)

`osc1_chain_occupant`, `osc1_chain_order` and `osc1_chain_target_enable` are the harmonic chain's
topology: which effect sits in each of the five insert blocks, what order those blocks are processed
in, and which of each block's three targets are engaged. All three are five-element entries, and the
first two are what make drag-to-reorder automation-safe.

**Topology, not values — which is why they are on this tier at all.** What occupies a slot is a
discrete structural choice a preset must carry, and there is no meaningful continuous range between
one effect type and another for a host to sweep. The same argument the patcher's cable graph makes
for itself, and the same one the scale enums already made.

**`osc1_chain_order` holds block indices, and that indirection is the entire mechanism.** Element `p`
says which *block* is processed at position `p`. A reorder permutes this array and touches no
parameter whatsoever, so a producer's automation lane keeps pointing at the effect it was written
for. The rejected alternative — storing the effect type per position — is simpler and moves every
automation lane onto a different effect the first time anything is dragged. A reader who does not see
why the indirection exists will be tempted to remove it.

**Its invariant is that it is always a permutation of `0..4`**, and nothing at the storage layer
enforces that. A duplicated block index would process one effect twice and silently drop another, so
the permutation property is asserted in the unit suite rather than in the registry.

**Occupant `0` means empty rather than meaning the first effect type.** One value carries both "is
anything here" and "what is here", so a fresh chain, a reset chain and a chain loaded from a preset
that predates a given effect all read identically — with no separate occupied flag that could fall
out of sync with this one.

**The occupant's range ceiling is authored wide (63) rather than derived from the insert library's
enum**, which is the opposite call to the one `oscScaleTypeID` makes. Deriving it would mean this
file including a header from `Generate/`, inverting the layering. The reason the scale entry derives
its own max still applies in full — the registry clamps to the declared range, so a value outside it
is silently lost on load, presenting as an effect the user placed and cannot get back — so the
ceiling is simply set far above any plausible library size, with a `static_assert` in the insert
library holding it honest.

**`chainSlotCount` is restated here rather than taken from `ParameterConfigs::insertBlockCount`**, for
the same one-way-include reason, and because the two describe different things that merely happen to
agree: one is how many parameter blocks exist, the other is how long these arrays are. A
`static_assert` in
[`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md)
holds them equal.

**`osc1_chain_target_enable` is the layout's first STRIDED entry, three lanes per block.** The three
targets are one control group: a face redraws all three together, and a version counter per target
would tell it three times that its own row changed. Three separate entries would also have made the
face's three identical columns three different code paths.

**It defaults to TRUE — the second entry in the layout that does, after the scale's coarse toggle.** A
freshly placed effect is already inert, because its depths are zero; defaulting the toggles off as well
would mean raising a depth did nothing until a second control was found and switched, which reads as a
broken control rather than as a safety.

**A disengaged target's depth reaches the engine as exactly zero while its parameter keeps the value
the user set.** That is the whole argument for a toggle existing at all rather than the face simply
zeroing a depth: the value survives the A/B. Exactly zero matters, not nearly zero — the chain walk's
skip is an equality test, so a block with all three targets off has to be indistinguishable from a
block at zero depth.

## The five curve entries (2026-09-06)

`osc1_ins1_curve` .. `osc1_ins5_curve` are one drawable curve per insert block: sixteen points of
three lanes -- position, value and the bend leaving that point -- of which only the first few are
live. They are the remap insert's shape, and the layout's first VARIABLE-LENGTH entries.

**One entry per block rather than one entry with a block lane**, and the deciding reason is the
active count: it is a per-entry number, so two blocks sharing an entry could not hold curves of
different lengths at all. Separate entries also give each block its own version counter, so editing
one block's curve does not tell the other four's editors to repaint -- the same argument that keeps
the harmonic volume and phase arrays apart.

**They are declared in a loop rather than written out five times**, exactly as the automatable tier's
forty insert parameters are, and for the same reason: the only thing that varies is the block number
in the ID, and one loop cannot paste the wrong ID beside the wrong block.

**`EntryDeclaration` gained `defaultActiveCount` for these**, and that is a change to every entry's
declaration rather than a curve-specific hook. `resetToDefault()` had nothing else to restore an
active count from, so it restored the element count -- correct for every fixed-length entry that
existed, and wrong for the first variable-length one: a reset curve would have come back with sixteen
live points rather than the two it starts life with. A negative value means "all of them", so every
declaration written before this behaves exactly as it always did.

**The rejected alternative was defaulting a curve to all sixteen points**, spread evenly across the
axis and flat. It is a perfectly legal curve and it needs no registry change at all. It lost because
a user opening a fresh editor would meet fifteen handles to clear before adding one of their own.

**One range, 0..1, covers all three lanes**, because an entry declares one and the three happen to
agree: a position is a fraction of the way across, a value is a 0..1 amount, and an `EnvelopeCurve`
shape lives inside 0..1 with room to spare. The shape is therefore stored slightly wider than
`EnvelopeCurve`'s own bounds and clamped where it is *read* rather than where it is written, which is
what keeps a stored shape surviving a round trip unchanged.

**`insertCurveDefaultShape` duplicates `EnvelopeCurve::linear` on purpose.** This file is the
parameter tier; reaching into `Modulation/` from here would be the first upward include in `Core/`.
The duplication cannot drift because
[`docs/human-documentation/src/Core/Curve/DrawableCurve.md`](docs/human-documentation/src/Core/Curve/DrawableCurve.md)
includes both and `static_assert`s that they agree.

**The default value is 1, which is neutral for the VOLUME target only.** The three targets cannot all
be satisfied at once -- phase offsets and is neutral at zero, ratio maps exponentially and is neutral
at its middle -- so one of them owns the default and volume is the one a remap is reached for first.
Nothing is broken by the other two disagreeing, because a freshly placed effect holds all three depths
at zero; the choice only decides which target stays inert once a depth is raised.

**Points past the live count are parked ON the last endpoint rather than spread across the axis**, so
that an active count arriving from a build with a different maximum names points that are still
sorted, still flat and still neutral -- rather than a shape nobody drew.

## Counts as an edit (2026-10-24)

- 2026-10-24: `EntryDeclaration::countsAsEdit` is false for the keyboard highlight scale and the LFO grid and snap, because the developer wants a preset to save view state without panning or tweaking it ever marking the preset modified.

## Source files

**Documents this file:**
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)

## The clip entries (2026-09-30)

`oscHardClipID` and `oscSoftClipID` are booleans in domain state, like mute and polarity, because a modulator gating them needs threshold semantics.

## Glide overlap default (2026-10-03)

`glideOverlapID` defaults to Overlap, the developer's call.

## Legato's meaning (2026-10-03)

`legatoID` now applies at every voice count, carrying the envelope as well as the modulations.

## The trigger's ceiling (2026-10-03)

`lfo1TriggerMax` is 3, for `LfoTrigger::Envelope`.

## Mod Matrix strips (2026-10-24)

2026-10-24: `modStrips` holds each modulated target's Mod Matrix amount and bypass, because the developer wanted per-parameter state beside the assignments rather than derived from them.

**`chainPhaseCyclesID` (2026-10-29).** One Bool per insert block, default off, so a remap's Phase Cycles choice is saved with the patch; it is domain state rather than a parameter because the developer settled that it is not modulatable.

**2026-10-31:** Per-generator entries are declared in one loop, and `generator_roster` and `osc_amp_env` join them for the multi-generator design.

The standard series gain moved from 0.67 to 0.54 because the default saw peaked at +1.85 dB, and the fixed trim on the output was rejected.

## Layout version 2 (2026-12-05)

- The layout version is 2 because unison Blend changed meaning, 0 now being the middle copy alone rather than every copy equal.
