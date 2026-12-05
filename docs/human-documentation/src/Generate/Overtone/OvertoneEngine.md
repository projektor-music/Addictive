# OvertoneEngine

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The harness enforcing its real-time claim: [`docs/human-documentation/src/Tests/AllocationCounter.md`](docs/human-documentation/src/Tests/AllocationCounter.md).
- Parameters it reads: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md), [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- `harmonicAmount` and the reference constants: [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md).
- The abandoned intermediate implementation: [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md).
- The UI that writes the parameters it reads: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).
- The insert chain it walks: [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §7 "Voice Model", §5 "Oscillator Types".
- [`docs/lessons.md`](docs/lessons.md) — five 2026-07-16 entries covering the bugs below.

## Role
The additive DSP engine: a fixed pool of voices, each holding up to 512 harmonic oscillators driven by a two-pole recurrence relation, summed to a mono signal.

## Design reasoning

**Every modulatable value is read through `ModulationRouter`, and the read is per voice wherever the
value is.** The five tuning values and the output level are asked for a voice index, so a per-voice
modulator gives each note its own pitch and its own level. The locked slot's three and the five insert
blocks' forty are read *voicelessly*, because they feed the cook and the cook's output is one set of
arrays shared by every voice — modulating them per voice would need per-voice spectra, which is a far
larger decision than this one.

**The output-level multiply moved off the sum and into the voice loop on 2026-09-13, and that is the
expiry of a shortcut rather than a change of mind.** Applying a per-oscillator scalar to the sum was
correct only while the scalar was the same for every voice: `Sum(x_i) * v == Sum(x_i * v)` holds, and
costs one multiply per sample instead of one per voice per sample. A per-voice modulator is exactly
what makes `v` differ, so the equivalence no longer holds. The conversion goes through a one-entry
cache per voice, because `decibelsToGain` is a `std::pow` and the value it converts moves at most once
per modulation chunk — so 31 samples in 32 reuse the answer.

**Mute and polarity stayed on the sum, read voicelessly.** Both are oscillator-level gestures:
rhythmically gating the whole oscillator is the wanted effect, where gating one note of a chord is not.
Reading them in `readSample()` rather than caching them per block also made them chunk-granular, which
is what a rhythmic gate needs.

**The global tuning latch is gone, replaced by a per-voice comparison.** `tuningParametersChanged()`
snapshotted the five parameters and reported a change once. It cannot answer the question any more:
with pitch per voice, two voices can disagree about whether anything moved. Each note is now compared
against its own cached frequency *and* its own cached frequency offset — both halves, because the
offset is applied per harmonic as an additive Hz shift and so changes the sound without changing the
tuned frequency at all.

**This class drives the modulation chunk grid, and the counter is carried across blocks.** Resetting it
per block would make a 64-sample buffer advance modulation twice as often as a 128-sample one, and two
renders of one preset would stop matching. The engine drives it rather than the processor because the
processor would have to slice the MIDI buffer per chunk to do it — which allocates, and is unworkable
at a chunk size of one. **The call moves above the engine the moment a second renderer exists.**

**The recurrence relation is the whole performance story.** Each harmonic is a two-pole resonator: `y[n] = 2·cos(θ)·y[n−1] − y[n−2]`. The cost that matters is what happens *per sample* — one multiply and one subtract, no trigonometry at all. Trig is paid **only at note-on and at retunes**, where each harmonic needs one `cos()` and two `sin()` to establish its coefficient and its two seed samples. That is the difference between this and every approach that preceded it: the alternatives were constant-factor improvements on per-sample trig, and this removes per-sample trig entirely.

**`activeHarmonicCount` gates the inner loop instead of a per-sample Nyquist test.** `readSample()` loops to that count and tests nothing. Until 2026-09-06 the count was produced by walking harmonics until one exceeded Nyquist and stopping — valid only because harmonic frequency was **monotonic in `h`**, which a constant additive offset does not change. The remap insert's ratio target is the first thing that can break that ordering, so the walk is now a **full scan returning the highest audible index plus one**. The bound is therefore an upper bound with gaps allowed below it, not a run.

**Voices are a fixed pool, allocated once.** `prepareToPlay()` sizes `activeNotes` to `maxNotes` and nothing resizes it afterwards — no allocation ever happens on the audio thread. `allocateNote()` takes the first free slot, or steals the **oldest-triggered** note (tracked by a monotonically increasing `noteOnSequence`) when full.

**Gain is applied at two points, and which one a value uses follows from what the value is** (settled 2026-08-27). The anchor amplitude envelope applies **per voice**, because its *stage* is per voice — one named multiplication in `readSample()`'s voice loop. The **output level** applies to the **sum**, after the loop, because it is one per-oscillator scalar: `Σ(noteOut_i × env_i) × volume` equals `Σ(noteOut_i × env_i × volume)` exactly, so applying it to the sum is arithmetically identical and costs one multiply per sample instead of one per voice per sample.

**Mute and polarity join the level on that same sum, and mute silences the OUTPUT rather than the voices.** Every envelope still advances and every finished voice still retires while muted, so unmuting resumes what is actually playing rather than a snapshot frozen at the moment mute engaged — and a note released during a mute does not come back when it ends. The early return sits after the voice loop for exactly that reason.

**All three are read once per block, not per sample.** The two domain-state reads are allocation-free and safe from the audio thread, so per-sample would be *legal*; it would just be wasteful. Reading them beside the level's decibel conversion also means the three change on the same block boundary, so they cannot land at different samples within one block.

**Both domain-state handles are resolved in the constructor**, alongside every parameter atomic, because no path reaching the audio thread may look a value up by name. `resolve()` is message-thread only and hashes and compares a string.

**That last point corrected the registry's own contract rather than following it.** The engine's `processBlock()` was added to the allocation guard on the assumption that `resolve()` allocates — its contract said so. Measured, it allocates *nothing* when handed one of the `DomainStateConfigs` ID constants: `juce::String` is reference-counted so binding the parameter copies nothing, and the map lookup allocates nothing either. What allocates is *building* an id, the way a per-index parameter name has to be. The contract was corrected, and a unit test now holds the corrected version. Resolving per block is still wrong — for cost, not for malloc.

**Booleans are read as `>= 0.5f`, not `!= 0`.** The entries are `Kind::Bool` over a 0..1 range and nothing stops a modulation source later landing one somewhere between, so "past half" is the reading that stays meaningful when it does. An invalid handle reads 0, which comes out as *off* — the benign answer, and the one that keeps a broken lookup audible rather than silent.

**That equivalence has an expiry date, and it is written at the call site as well as here.** It holds only while the level is a static scalar. Once the modulation router exists and the anchor envelope can actually *target* the level, the modulated value becomes per-voice and the multiplication has to move back inside the loop.

**The envelope's position was never wrong — only its description was** (reversed 2026-08-27). From 2026-08-23 until then this file and the header both said the multiplication was a *temporary VCA*: that the envelope was "meant to reach the signal through the modulation router, targeting mixer output, like every other modulator", that the router did not exist yet, and that shipping a silent-by-design envelope until it did was judged worse than a knowing stand-in. **The destination in that reasoning was reversed when the per-oscillator output module was designed** — the module *is* the oscillator's output stage, and per-voice gain is exactly where it belongs, so what had been described as a stand-in turned out to be the real thing in the right place.

What survives from the original reasoning, and still holds: keeping the envelope to **one** multiplication at **one** commented point, rather than threading envelope reads through the harmonic loop, which would have spread it across the hottest code in the plugin. That was originally argued as making a stand-in *deletable*; it is now what makes the gain point *findable*, which is the more durable version of the same property. **What is still provisional is the WIRING, not the position:** the envelope is hardwired to this point rather than reaching it through a router connection, and that is the only part left to replace.

**`AhdsrEnvelope::Settings` is built once per `processBlock()`, not per voice and not per sample.** The eight parameters are global while the envelopes are per-voice, so one resolution per block serves every voice: eight atomic loads and one decibel-to-gain conversion per block, rather than eight per voice per sample. The parameter is dB because that is what a knob wants, and the envelope is linear because that is what a signal wants.

**The output level's conversion is a sibling function, `refreshOutputGain()`, not an extra line inside that one.** It is called from the same place for the same reason — one decibel conversion per block, never per sample — but `refreshEnvelopeSettings()`'s subject is the envelope's eight parameters, and folding a ninth unrelated value into it would have made its name a lie. Two small functions called together beat one function whose name no longer describes it.

**One note-off releases exactly one voice: the oldest still sounding on that pitch (2026-08-20).** Until then `noteOff()` looped the whole pool and cleared `isActive` on *every* slot whose `midiNote` matched, with no `break`, while `allocateNote()` ignored the pitch entirely and never checked whether it was already sounding. Two note-ons on one pitch therefore occupied two slots, and the first note-off silenced both. Recorded as unconfirmed when it was first spotted; confirmed by construction during the 2026-08-19 grill, and reachable from any overlapping same-pitch MIDI — trivially drawn in a piano roll, and entirely legal.
- **FIFO, and the reason was the envelope that did not exist yet.** Releasing the oldest voice pairs each note-off with the note-on that preceded it in arrival order, which is what overlapping notes in a piano roll imply and what most polysynths do. It also reuses `noteOnSequence`, which the pool already maintains for voice stealing. When it was chosen the difference was **very nearly inaudible** — with no release phase both candidates cut instantly, and two same-pitch voices differ only in phase — so it was made for the code that came next. **That code arrived 2026-08-23**, and the choice is now audible exactly as anticipated: the released voice rings out over its release while the newer one keeps sounding.
- **Rejected: LIFO / newest-first.** Pairs one-for-one just as well, but once the AHDSR exists it starts releasing the note the player just struck while holding the older one, which reads as wrong to a player.
- **Rejected: refuse to double-allocate**, i.e. have `allocateNote()` hand back the already-sounding slot. This is the strongest option on paper — it makes the bug unrepresentable rather than handled, and would have left `noteOff()` safe unchanged. It lost because a second note-on would then retrigger and reset the sounding voice's phase, so same-pitch notes could never layer: a mono-per-pitch model adopted by accident rather than chosen.
- **Rejected: keep killing every match and document it as intended.** Under the AHDSR a fast repeat would cut both the previous note's ring-out and the new note.
- **`midiNote` is deliberately stale on a finished slot, and the fix is to make the *match* explicit rather than to scrub the state.** Resetting `midiNote` on release looks like cheap hygiene, but it would have to be undone when the AHDSR arrives: a *releasing* voice's pitch is exactly what voice stealing, legato and same-note restrike all need to know. So the invariant is that no lookup ever tests `midiNote` alone — written at the member's own declaration, since nothing else enforces it.

  **That prediction was right, and the rule it came with was outgrown four days later (2026-08-23).** `isActive && midiNote` was the whole invariant only while `isActive` meant "held". Once note-off began a *release*, a let-go voice satisfies `isActive` too — so the match is now **per purpose**: a retune wants `isActive && midiNote` (every voice still producing sound), and a note-off wants `isActive && isHeld && midiNote` (only voices still held down). Getting that wrong is not subtle in its effects: a second note-off would answer the already-releasing voice, cutting its tail short *and* leaving the genuinely held voice sounding forever.
- **The unit test is the sole guard, not a supplement.** Ableton — the DAW used for manual testing here — does not send a second note-on for a pitch without an intervening note-off, so neither the defect nor a regression of it is reachable by hands-on play. The null tests are equally blind: every existing baseline is a single non-overlapping note, and all three stayed bit-identical across the fix.

**A voice sounds from note-on until its envelope reaches Idle, not until note-off** (2026-08-23, with the anchor AHDSR). This is the single change with the widest blast radius in the engine's history, because it redefines what a voice *is* rather than what it sounds like.

- `isActive` now means "producing sound, release included". It is cleared in exactly one place — `readSample()`, one sample after the envelope goes Idle — and nowhere else.
- `isHeld` is new and means "has not received its note-off yet". `isActive && !isHeld` is precisely "releasing".
- `noteOff()` no longer stops anything. It clears `isHeld` and calls `envelope.noteOff()`; the slot stays busy for the whole tail.

**Voice stealing prefers a releasing voice over a held one, regardless of age.** The old rule was purely oldest-triggered, which was the only information available when every active voice was equally held. Now that a voice can be audibly finished-with, taking that one first is strictly better: stealing a key the user is *still holding down* is a far more noticeable failure than cutting short a fade-out they have already let go of. Age only decides among held voices.

**Assigning a default `ActiveNote` over a slot resets the envelope's sample rate too**, back to `AhdsrEnvelope`'s own 44100 assumption — so `prepare()` has to be re-called after every such reset, in `prepareToPlay()`, `clear()` and `noteOn()` alike. Missing it would render every stage at the wrong length by exactly the ratio between the two rates, which is a mistake subtle enough to pass for a design choice.

- **How `OvertoneEngineVoiceTests` sees a voice count without an accessor.** The engine exposes no voice inspection, and adding one purely for a test would widen the public surface for the test's convenience. Instead each case renders a **reference engine in lockstep** with the engine under test. Voices started on the same sample at the same pitch are identical to each other — same parameter snapshot, same retune, same recurrence — so N sounding voices are exactly N times the reference, and "neither released", "one released" and "both released" fall out as scale factors of 2, 1 and 0. Everything is driven through `processBlock()` with a constructed `juce::MidiBuffer` rather than by calling `noteOn()`/`noteOff()`, because the dispatch inside `processBlock()` is the path a host actually takes.

**Live retuning is a dirty-check, not a listener.** `tuningParametersChanged()` compares five cached atomics against their last-seen values; only a real change triggers `retuneAllActiveNotes()`. `ParameterConfigs::pitchUpdateStrategy` selects whether that check runs every sample (`SampleAccurate`) or every `pitchRetunePeriodSamples` (`Periodic`) — a deliberately buffer-size-independent period.

**Every parameter the engine reads is addressed through a pointer resolved in the constructor.** The five tuning parameters got this treatment at `ddd39da`; the 512 harmonic volumes and 512 harmonic phases did not, and stayed on `registry.getParameterValue(ParameterConfigs::harmonicVolumeID(h))` — a `juce::String` built by concatenation, then a string-keyed map lookup, 1024 times per note-on, on the audio thread. `juce::String` has no small-string optimisation, so each of those built a heap allocation into `noteOn()` that was invisible at the call site. Completed 2026-08-19; the two `std::array<std::atomic<float>*, harmonicAmount>` members are the whole fix.
- **The constructor, not `prepareToPlay()`.** A `ParameterRegistry` cannot exist without its full parameter set — the APVTS is built in its member-initialiser list, and `createParameterLayout()` creates all 1024 harmonic parameters in a loop — so the pointers are resolvable the moment the engine is constructed. `prepareToPlay()` would work equally, but keeping both resolutions in one place is one rule to remember instead of two, and it matches the precedent `ddd39da` set. The "what if the registry is rebuilt" worry is not live: APVTS parameters are never re-created during a processor's lifetime, and if that ever changed it would invalidate the tuning pointers identically — one problem, not a new one.
- **Engine-wide, not per-voice.** The pointers address parameters, not per-voice state, so they are identical for every `ActiveNote`. Storing them on `ActiveNote` would duplicate ~8 KB per voice for nothing and would have to be repopulated on every allocation.
- The constructor `jassert`s each pointer, because `getRawParameterPointer()` returns `nullptr` for an unknown name — without the assert a typo becomes an audio-thread null dereference on the first note instead of a failure at construction.
- **The claim is now enforced, not just documented.** `OvertoneEngineAllocationTests` measures one `noteOn()` inside an [`AllocationCounter`](docs/human-documentation/src/Tests/AllocationCounter.md) scope and expects zero. This is the only instrument in the project that can observe the defect at all — **every null test passed throughout the entire lifetime of the bug**, because a null test compares output samples and is completely blind to how they were produced.

**`retuneHarmonics()` is the subtle part, and every branch of it is a fixed bug** (see History). Three cases:
- **Silenced** (frequency ≤ 0 with aliasing disabled): zero both state samples. Zero is a **fixed point** of the recurrence — `2cos(θ)·0 − 0 = 0` — so a silenced harmonic costs nothing extra and needs no per-sample branch.
- **Newly active**: seed from the **live phase accumulator**, not from note-on defaults or elapsed time.
- **Already running**: recover the harmonic's true current amplitude and phase algebraically from its existing state plus the **outgoing** angle (still in the not-yet-overwritten coefficient), then rebuild `secondLastSample` for the new angle. `lastSample` is untouched, so the waveform never jumps.

**The already-running branch recovers the outgoing sine's *sign*, not just its magnitude (2026-08-20).** `sinOld` was `sqrt(max(0, 1 - cosOld^2))`, which is always non-negative — correct only while the angle is in `(0, pi)`. A harmonic driven to **negative** frequency has a negative angular frequency and therefore a negative sine, so the recovered value took the wrong sign and the rebuilt `secondLastSample` was wrong for that harmonic on every retune. The fix is `std::copysign` against the outgoing harmonic frequency, recomputed in the loop from the two fields `retuneHarmonics()` has not overwritten yet.
- **No new state was needed.** The sign source is `note.frequency * (h + 1) + note.frequencyOffsetAtLastRetune` — the same expression that produced the coefficient `cosOld` is read back out of, so it names exactly that angle. It is only valid because those two fields still hold the **outgoing** values at that point; the function overwrites them after the loop, which its own contract already required of callers.
- **`sign(sin θ) == sign(f)` needs `|f| < Nyquist`, and nothing in the engine enforces the lower half of that.** The count tests only `< sampleRate / 2`, which every negative number passes. What actually bounds it is `ParameterConfigs::frequencyOffsetMin` being `-10000`: no harmonic falls below −10 kHz, so none can wrap past −π at any real sample rate. Widening that parameter range would break the sign recovery silently, so the dependency is now written into `computeActiveHarmonicCount()`'s own contract rather than left implicit.
- **The symptom mimicked a bug that was already documented as fixed.** Wrong-signed state recovery makes a harmonic's amplitude misbehave across retunes — which is what `8cbc7dd` is recorded as having *solved*. Anyone enabling the fold-back would have hit what looked like a regression of a closed bug.
- **How wrong it actually was, measured.** The error is not a small offset. `sinNew` comes from a correctly-signed `std::sin`, while `sinOld` did not, so the rebuilt sample became `sin(p + a)` where it should have been `sin(p − a)` — the harmonic mirrored rather than continuing. Reverting the `copysign` and re-rendering the aliasing fixture fails at **RMS diff 1.105820**. This was worth measuring: a first reading of the code predicted the same-angle retune would be an exact algebraic identity in which the sign cancels, and that prediction was wrong precisely because only *one* of the two sines was mis-signed.

**Why this was fixed before the fold-back is reachable, and why it is not wired to a setting.** The developer's position (2026-08-19) is that the fold-back is **not merely an artifact to switch off** — it is a **sound-design feature candidate**, because letting harmonics fold through zero produces a partially inverted harmonic sequence generated by the oscillator itself. So the maths has to be right before the path is exposed, not after.
- **Where the switch will live: `Constants.h`, as part of the configurable-constants system** (infrastructure priority P4). Stated 2026-08-20.
- **Rejected: moving it behind `UserSettingsManager`**, the mechanism the test harness already uses to select an oversampling factor. It would have made the aliasing null-test case runnable unattended, which is a real cost to give up — but it would put the flag in the wrong home and have to be undone once P4 lands. **Rejected for the same reason: having the null-test runner write the global directly from a test-case field.** `ParameterConfigs.h` documents these developer switches as read on the audio thread and written by nothing; that stays true.
- **The consequence is accepted, not overlooked.** Until P4, the aliasing fixture only passes in a build with the flag hand-edited to true, so it lives in its own `tests/audio/overtone_aliasing_tests.json` rather than in the default suite, and the default suite stays green.

**The phase accumulator is advanced for *all* harmonics regardless of activity**, using cheap arithmetic and no trig, so a dormant harmonic's phase still tracks its real frequency path and can be resumed exactly.

**`frequencyOffset` is a per-harmonic additive Hz shift, not a fundamental shift.** Adding it to the fundamental before the harmonic multiply would keep the series perfectly harmonic at every offset — defeating the control. Applied per harmonic it detunes the series inharmonically, which is the intended effect.

**Mono by construction.** `processBlock()` computes one sample and writes it to every channel; its `/** */` block says so at the declaration, where a caller sees it. (It was a `//` above the definition in the `.cpp` until 2026-07-26 — it survives any rewrite, so it is contract, not implementation.) This matches [`docs/plugin-vision.md`](docs/plugin-vision.md) §5's current lean that oscillators stay mono until the mixer output stage.

**It publishes its own output, and where the push sits is the whole of that decision.** Since
2026-08-29 the engine owns an [`AudioTap`](docs/human-documentation/src/Core/Analysis/AudioTap.md) and
writes one block into it at the end of `processBlock()`, handing out a `const` reference so no
consumer can push — a second producer would break the tap's single-producer invariant silently.

**The push reads the buffer this engine just filled, not the processor's buffer at a later stage.**
Today those are the same samples, because the generator *is* the plugin's output. They stop being the
same the moment the mixer matrix exists, and a tap fed from downstream would then silently start
measuring something else. Pushing from inside `processBlock()`, from the region this call filled,
keeps "this is the generator's output" true by construction rather than by coincidence.

**The tap point is after the output module**, which needs no extra work: `readSample()` already
applies mute, output volume and polarity before returning, so the tap sees the generator's summed
output exactly as the measured views specify.

**Block-granular, after the sample loop.** One copy per block instead of an atomic store per sample,
and the block's content is finished by then because the loop above wrote every sample of every
channel. **One channel**, not the buffer's count: the engine is mono by construction and duplicates
one value across every channel, so a second row would store the same numbers twice.

**A second `prepareToPlay()` does not re-prepare the tap's storage.** The voice pool is reallocated
as it always was, but the tap keeps the ring built by the first call and only learns the new rate —
because a view's timer can be inside a read while the host reconfigures the transport on another
thread. Its capacity is therefore a ceiling sized for the highest supported rate, taken from
`Constants::analysisTapCapacitySamples`, rather than a count derived from the incoming rate.

- **Steals are counted, not logged:** the engine exposes `getStealCountThisBlock()` and the processor, which owns the log, turns it into a line (2026-09-30).

## History & evolution

**2026-09-13 — rewired onto the modulation router.** Every cached `std::atomic<float>*` that names a
modulation target became a `ModulatedRead`; tuning and output level became per-voice; the output
multiply moved inside the voice loop; `refreshOutputSettings()` was deleted, having nothing left to
cache; and the sample loop gained the chunk advance. `ActiveNote` gained its pool position as
`voiceIndex`, which is the name the router knows a voice by.

**Created 2025-11-01, first committed 2025-11-02** (`0b13e01`, "Added Tab system & started additive generator") in the old repository — but as an **empty stub**: the `.h` and `.cpp` were 11 lines each, a header comment and a `#pragma once`, landing in the same commit as [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) (see [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md)). **The first actual implementation arrives seven weeks later at `8c99041`** (2025-12-21), alongside `Cordic`. That version is barely recognizable: `std::array<float, 256>` phases and volumes, a hardcoded `baseFrequency = 440.0f`, `Cordic::sin()` evaluated per harmonic per sample, **no note or voice concept at all**, output written to channel 0 only, and a phase-wrap bug where both branches subtracted `twoPi`.

### The four implementations

The oscillator was rewritten four times. Dates come from the old repository's git history and from the
ChatGPT export, which agree with each other — git's author dates are identical to its commit dates, so
there is no rebase distortion to account for.

1. **`std::sin` per harmonic per sample** — rejected on cost: roughly **10 million calls per second** for one 100 Hz note.
2. **CORDIC** — worked and was faster, but only took CPU from about **400% to 300%**. See [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md). *(Discussed 2025-12-03 and 12-18→20; commits `8c99041` 12-21, `5c1d917` 12-27.)*
3. **The recurrence relation** — the winner, and what is still here. *(2025-12-25 → 12-31; commit `d726e8c` 12-29.)*
4. **Fourier/IFFT** — tried **after** the recurrence relation was already working, and abandoned. Rejected on two grounds: the mathematics was beyond what he was willing to build the core generator on without being able to reason about it, and **windowing** — the optimal block size depends on the frequency being generated, with no clean way to carry a partial window across a `processBlock()` boundary. *(Threads "FFT IFFT Issue" 2026-01-13, "FFT Points Explanation" 01-20, "IFFT Phase Continuity Fix" 01-21; commits `daf07d8` 01-09, `f3a3369` 01-21.)*

**That is not four candidates weighed in advance, then a winner.** It is a viability crisis (below), then
two attempts at *removing per-sample cost* which landed on the recurrence relation, and then — with a
working implementation already in hand — a **late excursion into a fundamentally different synthesis
method**, which is what the Fourier/IFFT work was. That excursion failing is why the recurrence relation
is not merely the last thing tried but the thing that survived being competed against.

### The viability crisis — 2025-12-25

The pivot has a date, and the ChatGPT export is the only place it is recorded. CORDIC was already under
discussion from **2025-12-03** and committed on **12-21**; **12-25** is the day the per-sample
*computational model itself* was ruled out — the pivot that produced the recurrence relation, not the
opening of the search.

Step 1 was not abandoned on a quick estimate. The developer had **already spent two days optimizing it** —
stripping trig, moving to recursive oscillators, adding normalization and block processing — before
establishing that the *computational model itself*, not his implementation of it, could not carry
Harmor-like harmonic counts with polyphony in real time on a consumer CPU. In his own words at the time:

> "an algorithm that doesn't run on any consumer CPU is flawed when working on a consumer synth. did you
> think I was coding this for a supercomputer? … I specifically asked about performance of this approach
> earlier on and you suggested optimizations, not a redesign."

**This is what shapes the list above.** Steps 2 and 3 are both about *removing per-sample cost* rather than
exploring synthesis techniques, because they are the recovery from having optimized inside a model that was
never viable. (Step 4, the January Fourier/IFFT excursion, is the one that *does* leave the per-sample
model — and it comes after the crisis was already solved, not during it.) It also explains why
`computeActiveHarmonicCount()`'s frequency-dependent limiting exists at all: the CPU boundary found here is
the thing it defends against.

**A working practice came out of it too**, stated by the developer in that same exchange and still
followed: settle **architecture and feasibility before implementing**, precisely so a design cannot absorb
two days of optimization before revealing it was never going to work. That principle is why this project
grills a design before building it.

### The old repository's ending

The old repo's `HEAD` sits on the abandoned FFT branch: `renderBlockIFFT()` still present, the recurrence
fields stripped from `ActiveNote`, unresolved conflict markers in the header, and the `.cpp` deleted by the
last merge. Work moved between a laptop and a desktop, and the recurrence implementation did not survive
the move intact — it was **recovered from the ChatGPT threads and reimplemented cleanly** once this
repository began. So the old repo preserves the wreckage of the project's ending, not a working snapshot of
it; the code here is a clean reimplementation rather than a continuation.

**The recurrence work was measured, not guessed.** `ScopedTimer` was added in the *same commit* as the recurrence relation (`d726e8c`), alongside inline high-resolution-tick instrumentation bracketing `readSample()` and a per-block `"render time"` log line — i.e. it existed specifically to benchmark this against the CORDIC baseline. It did not survive the migration to this repo.

**At `d01275f` the engine returns in cleaner form**: coefficients and running state promoted `float` → `double` (volumes and phases stay `float`), the harmonic count moved out to [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md) and **doubled from 256 to 512**, and the `reccuranceCoefficients` typo still present (fixed at `cb3710c`). Parameter IDs changed from ad-hoc strings (`"Harmonic 3 volume"`) to [`ParameterConfigs`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) helpers.

### The pitch-modulation arc (2026-07-13 → 07-16)

Four commits, each fixing something real, and the abandoned approach is recorded in every case:

- **`e2cb1cb` — unbounded voice growth.** `activeNotes` grew via `push_back` on **every note-on ever played** and was never shrunk on note-off, **reallocating on the audio thread**. Replaced with the fixed pool and oldest-note stealing described above.
- **`ddd39da` — per-read string lookup.** The five tuning parameters were resolved by string on every read. Replaced with atomic pointers cached in the constructor — a direct application of the 2025 "don't read the APVTS per sample" rule.
- **`3e1ac84` — a latent silent-mute bug.** `noteOn()` read harmonic volume/phase *conditionally*, gated by the same Nyquist check as the expensive coefficient math. Harmless while frequency never changed after note-on — but a harmonic that only crossed below Nyquist mid-note would have kept its zero-initialized volume. Fixed by decoupling the cheap unconditional UI-value read from the expensive frequency-dependent state computation.
- **`8cbc7dd` — live retuning plus five correctness bugs found across three rounds of manual testing:**
  1. **"A coefficient swap preserves amplitude" is false** — an assumption the original research doc made and this work initially built on. Working through the angle-sum algebra showed the same two raw samples only reproduce the same amplitude when θ is unchanged; any real retune introduces error that compounds. In `SampleAccurate` mode this was audible within seconds as wandering harmonic volume. Fixed by the algebraic amplitude/phase recovery now in `retuneHarmonics()`. *The general trap: "swapping a coefficient produces no click" (true — the sample never jumps) is a weaker claim than "swapping a coefficient preserves amplitude" (false).*
  2. **`frequencyOffset` folded into the fundamental** — kept the series perfectly harmonic regardless of offset. Moved to the per-harmonic additive shift, with `frequencyOffsetAliasingEnabled` making negative-frequency fold-back an explicit opt-in.
  3. **Reactivated harmonics reset to their note-on phase.** A first fix approximating from elapsed-time-since-note-on **shipped, was tested against a real pitch-bend sweep, and broke**: any harmonic that left and returned mid-sweep landed at a phase uncorrelated with those that never left, because the approximation knows only the *current* frequency and total elapsed time — it has no record of the path taken while dormant. Symptom: a sawtooth turning audibly noisy after any bend. Fixed with the true live accumulator.
  4. **Octave drag sensitivity was 25× too small**, needing thousands of pixels per step. Sensitivity is normalized-value-per-pixel, so a *narrower* range needs a *larger* constant — the opposite of what the in-code comment claiming "finer sensitivity" implied.
  5. **A `frequencyOffset` peak-level swing of up to +13 dB was investigated and confirmed *not* a bug.** RMS stayed flat within 0.02 dB across every offset tested; the offset breaks the default preset's tuned low-crest-factor phase relationship, landing on a different but still-bounded peak. Logged as expected behaviour for a planned output normalizer.

### The output level arrives, and the VCA stops being temporary (2026-08-27)

The per-oscillator output module's first chapter added a single APVTS parameter, `oscVolume` — decibels over
−60..0 with a −6 dB skew centre, the same shape as `ampEnvSustain` — cached as one atomic pointer in the
constructor, converted to a linear gain once per block by `refreshOutputGain()`, and multiplied into the
finished sum in `readSample()`.

**No boost above 0 dB, decided rather than defaulted.** The argument for headroom was that this level becomes
the oscillator's FM/PM modulation index once the mixer matrix exists, and an index capped at unity is a real
limitation. It lost because that is speculative until the matrix is built, and a ceiling can be raised later
without breaking a preset, whereas shipping headroom nothing needs invites patches authored against a
behaviour that has not been designed.

**The floor is silence rather than a quiet value, and it says so.** `juce::Decibels::decibelsToGain(db, -60.0f)`
returns exactly 0 at −60, so no special case is needed to make the bottom of the fader silent — and the same
day, `ParameterFormats` gained its first unit-specific rendering so a decibel value at the floor prints `-inf`
instead of `-60.00`. See [`ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md).

**The audio is provably unchanged.** The default is 0 dB, which is exactly unity, so the null-test suite renders
bit-identical (RMS diff 0.000000 on all cases) across this change — which is what makes it safe to say the new
multiply is inert until someone turns the knob.

### Mute and polarity arrive from domain state (2026-08-27)

The next chapter of the same plan gave the engine a `DomainStateRegistry&`, two handles resolved in its
constructor, and two more per-block reads. Both defaults are false, so the null tests stayed bit-identical
across this change too — the same evidence, for the same reason.

**It forced a declaration-order change in `PluginProcessor`.** `domainState` sat last among its members with a
comment saying its position carried no meaning, because nothing held a reference to it at construction. The
engine now resolves handles in its own constructor, so the registry has to be fully built first; `domainState`
moved above `overtoneEngine` and the comment now says why, the same way `TempoSource` sits above the parameter
registry.

### The scale snap arrives, between the stepped and the fine contributions (2026-09-05)

`computeTunedFrequency()` used to be one sum. Every pitch contribution -- octave, semitone, cent, coarse pitch -- went into a single semitone total applied as one `2^(n/12)` ratio, and the whole function was five lines. The scale correction is what stopped that being enough, because it has to sit **inside** the sum rather than before or after it.

**The order is the whole decision, and both alternatives are worse in ways that are easy to miss.** The snap consumes the *stepped* transposition -- octave and semitone -- plus coarse pitch when the component's new toggle says so; cent is applied afterwards, on top of the corrected pitch. *Rejected: snapping the raw MIDI note before the tuning is applied.* That is the conventional order and it defeats the feature outright -- the transposition then happens **after** the correction and walks straight back out of the scale, so any non-zero semitone setting silently switches the whole thing off. *Rejected: snapping the tuned total including cents.* It silently zeroes both fine controls whenever a scale is active, so they keep moving in the UI and change nothing. Cent is excluded rather than made toggleable because a detune control's entire purpose is being off-pitch; one that snapped would be a control that does nothing.

**The coarse-pitch toggle was the developer's own addition**, not one of the offered options. The recommendation had been to snap only the stepped part and always let coarse pitch slide; the toggle makes both behaviours reachable. On -- the shipping default -- sliding coarse pitch walks the scale in steps, which is a scale-locked pitch slide. Off, coarse pitch glides freely over the snapped note.

**The arithmetic is applied as a delta, and that detail is load-bearing rather than stylistic.** The obvious form is to snap an absolute pitch and return `snapped - midiNote + cent/100`. It is correct mathematically and **not** bit-identical to the old sum in floating point: adding a note number in the 60s to a hundredth of a semitone and subtracting it again rounds the small term away. The implemented form keeps the original sum untouched and adds `snap(stepped) - stepped`, which is exactly `0.0` whenever no collection is selected -- so adding it changes nothing at all, and the three recorded null-test baselines stayed at RMS `0.000000` rather than merely passing under threshold. It also happens to express both toggle positions in one expression, because whichever contribution the snap consumed is already inside the untouched sum.

**The rule was extracted as a public static, `tunedSemitoneOffset()`, rather than left inside the private method.** It is pure -- it reads nothing and takes the tuning values as arguments -- which is what makes the pitch chain testable as arithmetic instead of inferred from rendered audio. That mattered concretely here: "cent survives the snap" is a 20-cent difference and "the coarse toggle changes what the snap consumes" is a staircase-versus-ramp comparison across many coarse values, and neither is a question a frequency estimate over a 512-partial signal answers cleanly. It is the same split [`WaveformTrigger`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md) and [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md) already made. One case is still an engine-level render, deliberately: the pure function can be perfect while the engine never resolves a handle, and a wire is a separate claim from the arithmetic it carries.

**`frequencyOffset` sits outside the snap, and gained its own lock instead (2026-09-05).** It is applied per harmonic as an additive Hz shift rather than as a transposition, so it is not something the snap can consume. But it *does* move the fundamental — harmonic 1 gets the shift like every other partial — so a non-zero offset drags the sounding pitch off whatever note the scale just chose.

The answer is not to fold it into the snap but to **exempt harmonic 1 from it** while a collection is active and the lock is on. The note then stays exactly where the scale put it, and every partial above it still spreads by the full offset. The developer's framing: the sound stops being harmonic either way; what this decides is whether the pitch goes with it. *Rejected: snapping the pitch the offset produces* — it corrects the note but makes sliding the offset a staircase, turning an inharmonicity control into a pitch control.

Three details make it correct rather than merely plausible. The exemption is a helper, `offsetFor(element, ratio, locked)`, applied at **every** site that builds a harmonic frequency — the phase-advance pass, the incoming pass, the outgoing reconstruction inside the already-running branch, and the Nyquist count — because those must agree or a retune rebuilds state for an angle the voice never had. The outgoing sites pair it with a flag remembered **on the note** (`fundamentalLockedAtLastRetune`), beside `frequencyOffsetAtLastRetune` and for the same reason: toggling the lock mid-note must not make the reconstruction describe a path the voice never took. And `computeActiveHarmonicCount()`'s early exit assumed the offset was one constant added to every ratio, which the exemption breaks at exactly one place — between elements 0 and 1. The exit survives: element 0 exempt sits at the fundamental itself, so a break at `h == 0` means the played note is above Nyquist and there is genuinely nothing to sound; from element 1 upward the offset is uniform again.

**The lock is inert while the collection is Off**, tested before the toggle is even read. Locking to a key that is not selected is meaningless, and it is what keeps a scale-less patch arithmetically untouched — all four pre-existing null baselines, including the one with `frequencyOffset` active, stayed at RMS 0.000000.

**Still deliberately outside everything: the A4 = 440 reference.** It stays hardcoded in `juce::MidiMessage::getMidiNoteInHertz()` — a separate open question that a scale system is exactly the feature to make a user notice, and that this work does not open.

**The scale state is read per note, not per block.** `computeTunedFrequency()` already runs on note-on and on every retune and nothing else needs the values, so a per-block snapshot would add state to keep in step for no gain. `noteOn()` still allocates nothing -- `MusicalScale::snap()` allocates nothing either, and the allocation suite is unchanged.

**The null-test harness had to learn to apply domain state at all.** `NullTestRunner::render()` called `PresetSerializer::loadXmlFile()`, which applies only the APVTS half of a preset -- so a fixture setting a scale, a harmonic array or the output mute was silently rendered as though it had not. It now parses the tree and calls `readFrom()` before `replaceState()`, mirroring the processor's own load order. The three existing fixtures carry no domain-state node, and a preset without one resets every entry to its default, which is exactly what they were relying on implicitly; all three stayed bit-identical across the change.

### The harmonic chain arrives as a shared cook plus a per-voice tail (2026-09-05)

`noteOn()` used to read the three harmonic arrays straight out of domain state, one element at a time, and that was the whole of what the engine did with them. The harmonic-effects chain is what ends that: once several inserts can rewrite volume, phase and ratio, doing the work per voice means doing identical work up to 32 times.

**The split is between what every voice shares and what cannot be shared.** Phase offset and harmonic count produce the same answer for every sounding voice, so they are computed once into three private *cooked arrays* and every note-on copies them. Randomization is different per note by definition, so it is applied in the tail, at note-on, as one roll folded into the copy. *Rejected: a message-thread recompute published lock-free* — cheapest on the audio thread, but it forecloses ever modulating an insert parameter, since modulation is an audio-thread signal. *Rejected: a note-on-only chain* — editing while a note is held would then do nothing until the next note.

**The dirty check is the same pattern `tuningParametersChanged()` already uses**, and deliberately not a new one: a small tuple compared against a remembered copy, latching as it goes. What it holds is the two shared parameters plus the three arrays' `DomainStateRegistry` version counters, which are documented as compare-for-inequality-only. **Randomization was deliberately absent from that tuple until 2026-09-06** — a note has already rolled its value, and moving the control afterwards must not move a note that is already sounding. That reasoning was overturned by the section below: the note now keeps its raw *draw*, the roll is re-derived from it on every push, and the depth is therefore an input like any other.

**It runs once per block, not once per sample, and that is a departure from the tuning check beside it.** The cook touches 3 × 512 values and its push retunes every sounding voice, which is far too much to consider at sample rate — and it would buy nothing, because every input to it is either a host parameter (capped at block granularity by JUCE's VST3 wrapper regardless) or a domain-state entry written from the message thread. It sits *before* the sample loop, because a note-on dispatched inside that loop reads the cooked arrays.

**A re-cook is pushed into voices that are already sounding, and the cost is not uniform.** A volume change is free — `readSample()` multiplies by the array every sample anyway. A ratio change costs a `retuneHarmonics()` per voice. **A phase change used to reach only harmonics that were not currently running**, on the reasoning that `retuneHarmonics()` rebuilds a running harmonic's state from its own current amplitude and angle rather than from `note.phases`, which is exactly what stops a retune clicking — so the obvious test, "changing phase retunes sounding notes", was true of the call and inaudible in the output. **That was reversed on 2026-09-06**; the mechanism above is still the mechanism, but see the section below for why a phase now takes the jump deliberately.

**Each voice keeps its own roll** (`ActiveNote::phaseRoll`) rather than discarding it once applied. A re-cook re-derives every harmonic's phase from the cooked array, so without the stored roll a note would silently snap back onto the phase setting the first time anything else in the chain moved. Since 2026-09-06 it keeps the raw draw (`ActiveNote::randomUnit`) *as well*, for the reason in the section below.

### The Nyquist count stops early-exiting (2026-09-06)

The remap insert's ratio target is the first thing in the plugin that can write a ratio array which is
not monotonic in `h`. A drawn curve can push harmonic 5 above Nyquist while leaving harmonic 6 below
it, and the early exit would then have silenced a partial that sounds — with nothing anywhere to
report the mistake. The exit's own comment had named this exact moment in advance.

**The fix is not "scan all 512 and return 512".** That count is `readSample()`'s per-sample loop bound.
Returning the array's length would be equally correct and would make every high note pay for hundreds
of silent harmonics on every sample — a real per-sample regression traded for a retune-time
correctness problem. The scan runs at retune time and returns the **highest audible index plus one**,
so the bound stays exactly as tight as it was in the common case.

**The plan for this change contained a claim that turned out to be false, and it mattered.** It said
gaps in the middle were already handled, because `retuneHarmonics()`'s `isAudibleNow` zeroes a
silenced harmonic's state. `isAudibleNow` tested `frequencyOffsetAliasingEnabled || frequency > 0` —
which is about **negative** frequencies, not Nyquist. While the count stopped at the first miss,
everything below it was below Nyquist by construction, so the Nyquist half had never needed to exist.
With gaps allowed, a harmonic above Nyquist would have been left running: aliasing loudly, and worse,
breaking the sine-sign recovery in the already-running branch, whose entire premise is that
`|f| < Nyquist` puts the angle inside (−π, π).

So `isAudibleNow` gained the Nyquist test, and **both it and the count now call one shared
`isBelowNyquist()`**. That is the load-bearing part rather than a tidy-up: if the two predicates could
disagree, a harmonic could be inside the bound and not zeroed, which is the failure the scan would
otherwise have introduced. With monotonic ratios the added condition is always true, which is why
every recorded null baseline stayed bit-identical.

**Harmonic count truncates by zeroing a volume rather than by shortening a loop.** A zero-volume harmonic already costs nothing meaningful downstream and the retune path already has a zeroed-state branch, where a loop bound would have to agree with `computeActiveHarmonicCount()` — a second place to get it wrong.

**Three rules were extracted as pure statics** — `wrappedPhaseCycles()`, `cookedHarmonicVolume()`, `phaseRollCycles()` — for the same reason `tunedSemitoneOffset()` was. The cooked arrays are private and stay private, because nothing outside the engine may observe an intermediate stage of a chain that later work will insert stages into; so without the statics the only observable surface is rendered audio, and a rule can only be checked where the audio happens to be sensitive to it. `phaseRollCycles()` takes the random draw rather than making one, which is what lets the mapping be tested without a seeded generator.

**The generator is seeded with a fixed value at `prepareToPlay()`**, so a render is reproducible and a recorded null baseline means something. Preparing the engine *is* the reset — there is no user-facing seed and no separate hook. The consequence worth knowing: every freshly prepared engine draws the same *first* value, so a test comparing two note-ons has to take them from one engine, not from two prepared side by side.

**Nothing about a default patch moved.** At phase 0, randomization 0 and count 512 the cook is a pure copy — `wrappedPhaseCycles()` returns an in-range input bit-identically rather than routing it through `fmod` — and all five pre-existing null baselines stayed at RMS `0.000000`.

### The insert chain arrives, and the cook grows a middle (2026-09-05)

**The cook became three stages instead of one:** copy the drawn values out of domain state, walk the
insert chain, then apply the locked slot. Before this the copy and the locked slot were the same loop
— the phase offset and the harmonic-count truncation happened as each value was read. The inserts run
between them, so the copy became a plain copy and the locked slot became a tail.

**Nothing about the arithmetic changed in that move**, and that was the constraint rather than a happy
outcome: same operations, on the same values, in the same order. All six null baselines stayed
bit-identical at RMS `0.000000` across it.

**The whole cook was extracted as a fourth pure static, `cookHarmonicArrays()`.** The cooked arrays
are private and stay private, so the only way to assert what the chain *did* — that a block at zero
depth is skipped, that two blocks apply in the order list's order and not in block order, that the
locked slot lands after everything — is to hand the arithmetic its inputs directly. *Rejected: a
test-only accessor onto the cooked arrays*, which would have made an intermediate stage of the chain
observable from outside the engine, against this file's own stated rule that later work inserts more
stages into it. `recookArrays()` is now the reads that feed that static, and nothing else.

**The engine reads the chain's topology through its own two handles**, not through
[`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md).
That class is message-thread only, so putting it between the audio thread and its data would have
introduced a threading question where there was none.

**Every effect instance is built in the constructor, one per library type per block**, and the
occupant value only ever *selects* one. Placing or removing an effect therefore never constructs,
destroys or transfers ownership of anything while the cook might be running — an effect's lifetime is
kept off the audio thread rather than made safe on it. *Rejected: constructing on placement and
publishing the pointer*, which is the version that has a lifetime question at all.

**`ChainInputs` grew the two topology versions and all forty block values.** The consequence is worth
stating plainly: touching any insert parameter re-cooks, and if phase or ratio moved it retunes every
sounding voice. That is intended, and it is the same cost a tuning change already pays.

**It grew five more version counters on 2026-09-06, one per block's remap curve.** An effect's own
bulk state lives in its own domain-state entry and is read *inside* the cook, so nothing else in the
tuple would notice a curve edit — the editor would move a line and the sound would not change until
some unrelated parameter did, which reads as a broken control rather than as a caching bug. The engine
holds those five handles itself rather than asking an effect for them, because an empty block has no
instance to ask.

**Depths are converted from percent to a 0..1 fraction at the parameter boundary**, in
`readInsertBlocks()`, exactly as the locked slot's degrees become a cycle fraction in `recookArrays()`.
An effect never sees a producer's unit.

### A phase rotation becomes a rotation, and becomes audible (2026-09-06)

The testing sweep reported the harmonic phase control as "only applying to the first harmonic". It
was not a UI problem and not a range problem — the arithmetic was wrong, in all three places a phase
is written, and two comments had been asserting the wrong model confidently enough that nobody
re-derived it.

**Adding the same cycle offset to every harmonic does not rotate a waveform.** A time shift of τ
seconds delays a harmonic of frequency `f_h` by `f_h · τ` cycles, so with `f_h = f0 · ratio[h]` the
phase advance for harmonic *h* is `Δ · ratio[h]`. A *constant* offset instead advances the
fundamental by the whole Δ and progressively less of a cycle for every partial above it — which is
exactly what a listener hears as the control touching the fundamental alone. The rule now lives in
one pure static, `rotatedPhaseCycles(phase, ratio, rotation)`.

**Scaled by the ratio, not by `h + 1`.** Those are equivalent only while the series is perfectly
harmonic, and the remap insert can already write a non-integer ratio. Stated as a *time shift* the
rule generalises correctly to an inharmonic series, where there is no wavecycle to rotate but there
is still a delay. It reads `arrays.ratios[h]` — the **final** ratio, after every insert, because the
locked slot runs last, which is what makes a rotation *correct* after a ratio remap rather than
merely plausible.

**The zero case is exact, and that is load-bearing.** `phase + 0.0f * ratio` is `phase` bit for bit,
and `wrappedPhaseCycles()` returns an in-range value untouched by its own early-return contract. So
the init preset — phase 0, randomize 0 — renders the samples it always did, and only patches that
actually set a phase or a randomization move.

**How the fix was *verified* is worth more than the fix.** A rotation is a time shift, so it must
leave every partial's magnitude alone and change only their phases: same spectrum, different
waveshape, and therefore a different **crest factor**. Measured on the 90°-phase null baseline —

| render | peak | RMS |
|---|---|---|
| phase 0 (init preset) | 1.228 | 0.604 |
| phase 90, new rule | 1.225 | 0.606 |
| phase 90, old rule | **3.178** | 0.602 |

— the new render is the drawn waveform merely rotated, while the old rule had been collapsing 64
partials into a coherent spike and nearly tripling the crest factor. Per-harmonic magnitudes agree
within 3.7 % across the first 24 partials, which is the analysis window rather than the signal.
**Same-spectrum-different-crest is a mechanical test for "is this a rotation", and it needs no ears.**

#### The randomize depth becomes live

A note still **rolls once**, at note-on — re-rolling per block would scramble a sounding voice
continuously. What changed is that the voice keeps its raw **draw** (`randomUnit`) alongside the
scaled roll. The draw is what makes a voice's randomization its own; the roll is only that draw at
whatever depth the knob currently reads. Storing the roll alone froze the depth at the value it had
when the note started, so the control was dead for anything already sounding.

*Still rejected: a per-harmonic draw.* It would scramble the spectrum rather than rotate the
waveform, which fights the harmonic editor instead of complementing it — a separate effect's job.

#### The reseed, and a guard that turned out not to guard

Making a phase change audible inside a held note means deliberately taking a discontinuity.
`retuneHarmonics()` leaves a running harmonic's oscillator state alone precisely so a retune does not
jump; `phasesNeedReseed` is the one condition under which it must. *Rejected: a threshold below which
the jump is suppressed, and a per-block slew toward the new phase.* During a drag the reseed happens
at block rate with a small delta each time, which reads as a gritty sweep; a large jump is meant to
click.

**And then the plan's own claim about the gate failed its neutering.** The plan said an unconditional
reseed would make pitch drags clicky — the regression the running-harmonic branch exists to prevent.
Measured, it does not: with the reseed made unconditional the pitch-continuity case is **bit-identical**,
over a fresh note and over one held four seconds alike. The two agree because `phaseAccumulator` is
maintained along the voice's real frequency path, so `sin(2π·phase + accumulator)` is exactly where
the recurrence already was.

So the gate is **not** what keeps a pitch retune click-free. The running-harmonic branch is — breaking
its amplitude-and-phase reconstruction moves the boundary step from 0.006 to 1.25 against 0.025 within
the block. The gate was kept: it states when a jump is *wanted*, and saves two `sin()` calls per
harmonic on every retune that is not a cook push. The comment claiming otherwise was rewritten rather
than left to be trusted.

### Depth ceilings split per target (2026-09-06)

One `insertDepthMax` served all three insert targets, which made two of them soft for a reason that
only applies to the third.

- **Volume keeps 0–100 %.** A curve value cannot exceed 1, so `v · (1 + d(c − 1))` can only
  attenuate. Depth past 100 % buys no boost and instead drives the volume negative below `c = 0.9`,
  which is a polarity flip rather than a level.
- **Phase goes to 1000 %.** At 100 % a curve value of 1 is a *whole cycle* and therefore a no-op, so
  only the middle of the axis did anything and the maximum effect sat at `c = 0.5`. That is why the
  phase target read as soft.
- **Ratio goes to 1000 %, asymmetrically, by acceptance.** `r · (1 + d(m − 1))` with
  `m = 2^(2c−1) ∈ [0.5, 2]` is a straight line through (0, `r`) and (1, `r·m`); past 100 % it
  extrapolates, crossing zero at `d = 1/(1 − m)` — worst case depth 200 %. Upward it keeps going
  (about 3.5 octaves at 1000 %, until Nyquist); downward it never passes one octave and more depth
  buys **dropout** instead of pitch, because a negative frequency is silenced rather than folded back.
  *Rejected: exponential depth*, which would be symmetric — the dropout is wanted as an effect. It is
  pinned as a test rather than left to be rediscovered as a bug.

**The depth default reverses from 0 to 100**, so a freshly placed effect is audible immediately. The
old default let an effect be placed and inspected without changing the sound, and it kept every
recorded null baseline valid once the engine started walking the chain. The first reason lost to the
second: an effect that does nothing on placement makes a user engage with the idea of a no-op before
they hear anything. The baselines were re-approved instead.

*A fixture consequence worth carrying:* `remap_overtone.xml` stated only its volume depth, so the new
default silently switched its phase and ratio targets on and the case stopped testing what its name
said. A null-test preset must pin every value its claim depends on, not only the ones it varies.

## Open questions / friction with Plugin-vision

- ~~**No envelope, and that is known.**~~ **Resolved 2026-08-23** — the anchor AHDSR is wired in, notes fade in and out, and `noteOff()` begins a release instead of stopping mid-cycle. See Design reasoning for the seam and the lifetime change. [`docs/plugin-vision.md`](docs/plugin-vision.md) §7's framing held up: "global" and "per-voice" are different axes, identity versus scope, and this envelope is global in identity and per-voice in scope.
- ~~**The VCA is in the wrong place, knowingly.**~~ **Reversed 2026-08-27** — the per-oscillator output module made per-voice gain the right place, so the position stands. What remains is narrower: the envelope is **hardwired** rather than reaching this point through a router connection, so the engine still has a modulation path nothing else can see or reroute. That is a wiring gap, not a placement one.
- **The output level cannot be modulated yet, and the code that applies it assumes it never is.** It is multiplied into the *sum*, which is only valid while it is one static scalar for every voice. The router landing is what makes that assumption false, and the comment at the site says so — but nothing enforces it, and a modulation source wired to the level without moving the multiply would apply one voice's modulated value to all of them.
- **No audio baseline covers the release tail.** The null-test fixtures send a note-on and never a note-off, so the whole release stage — the most complex part of the new behaviour — is guarded only by the unit tests. Closing that needs the fixture format to gain a note-off, which is out of this work's scope.
- **Velocity is still `juce::ignoreUnused`.** The envelope arriving does not change that: velocity would scale the envelope's output, and nothing does yet.
- **`noteOff()` silencing two voices at once: resolved 2026-08-20**, before the AHDSR rather than alongside it, so the envelope is designed against correct voice semantics instead of inheriting broken ones. See Design reasoning. `allocateNote()` still ignores its `noteNumber` argument — double allocation is *handled*, not prevented, and that was the deliberate choice.
- **Voice handling may move to `Core/`** as a separated system rather than each oscillator owning its own — see [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- **`maxVoices` is 32, now in [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md)** (moved and renamed 2026-07-26 from `PluginProcessor.h`'s `maxNotes`). §7's other requirement is still unmet: voice count should be user-selectable 1–32 with a default of 8, and today 32 is both the ceiling and the fixed pool size. Note the engine's own parameter is still named `maxNotes`, matching its `ActiveNote`/`noteOn()` vocabulary.
- ~~**The third array is missing — deferred, not rejected.**~~ **Resolved 2026-08-28: it exists.** The design specified three per-generator arrays, `Volume`, `Phase` and **`Frequency`**, with data-level effects manipulating them; the engine had two, and derived frequency as `fundamental × (h+1) + offset`. It now reads a stored ratio per harmonic instead, snapshotted into `ActiveNote::ratios[]` at note-on beside volumes and phases. **Nothing sounded different**, because the default ratio is exactly `h + 1` and the multiply is bit-identical. The history below is kept because it is the reasoning behind the gap, not a live question — with one part of it now live rather than hypothetical, called out at the end.
  - **Three arrays were the intent from day one.** The specification traces to the project's inception message — "Additive synth project vault", **2025-10-26**, the first thing the developer ever wrote about the plugin — which asks for "3 arrays for `Volume[X]`, `Phase[X]` & `Frequency[X]`" and frames the oscillator as data rather than audio: *"this oscilator to look like a wavetable oscilator but internally not generate a sound yet just this data."*
  - **Why the third was dropped** (the developer, 2026-07-25) — two reasons, both provisional rather than architectural: **(1) to test pure saw setups**, and **(2) nothing in the algorithm had a use for the array yet.** It is absent because nothing had asked for it, not because the design changed its mind.
  - **Those two reasons hang together technically.** A saw needs only integer-multiple partials at 1/n amplitude, which the derived frequency already produces. A per-harmonic `Frequency[]` only starts earning its keep once partials are detuned away from the harmonic series — and `frequencyOffset` is explicitly only a partial stand-in for that, "not to the extent I have in mind for the plugin." The **demo's remapper effect** edits all three arrays, and is what will force the third into existence.
  - **Live requirement carried forward: the plugin must still open by default on a saw wave.** That constraint outlives the missing array and applies to whatever replaces the current defaults. It holds today — `DomainStateConfigs::harmonicVolumeDefault()` returns `0.67f / (h + 1)` snapped onto a 1e-7 grid, the 1/n amplitude series of a sawtooth, and the harmonic volume entry's default generator calls it when the registry materialises its defaults. It lived in `ParameterConfigs` and was read by `ParameterRegistry::createParameterLayout()` until 2026-08-28.
  - **Cost of adding it, as predicted and as it turned out:** the recurrence relation was **already fully per-harmonic** and needed no change — correct. Memory cost was predicted as +512 doubles per voice; it is +512 **floats**, since the ratios are stored the way volumes and phases are. The two predicted breakages are both still ahead rather than paid: `computeActiveHarmonicCount()`'s monotonic early `break` is **now resting on an assumption nothing enforces** (the ratios being non-decreasing in h, which the defaults are and nothing can yet violate), and the five-value dirty check still does not scale to 512 independently editable frequencies. Both come due with the remap insert — the first thing that can actually write a ratio. A dirty-flag push from the editor is still the obvious replacement for the engine-side poll.
- **Both harmonic arrays moved to domain state on 2026-08-28**, volume first and phase immediately after, and the engine's reads moved with them: `noteOn()` now takes `domainState.get(handle, h)` twice where it took two atomic loads through cached pointers. **No arithmetic changed in either step**, which is what let the null-test fixtures stay bit-identical across both — and that bit-identity was the migration's own proof that nothing else moved with them. The engine reads no per-harmonic host parameter at all now; the two `std::array<std::atomic<float>*, harmonicAmount>` members that were the whole of the 2026-08-19 allocation fix are gone, replaced by two handles.
- **`frequencyOffset` folded into the ratio on 2026-08-28**, and this is the one change in the whole array migration that moved a rendered sample. Every frequency is now `fundamental * (ratio + offset / fundamental)` where it was `fundamental * ratio + offset` — algebraically identical, different only in rounding.
  - **The offset stays an APVTS parameter in Hz, and the stored ratios stay pitch-independent.** The fold is a *per-voice evaluation*, not a stored form. Baking an Hz offset into the stored ratios would make a patch pitch-dependent, since `f0` differs per note — destroying the exact property ratios were chosen for. One division per voice per retune is what that costs, hoisted out of the per-harmonic loops.
  - **Four sites, not two, and they pair off by which fundamental they belong to.** `computeActiveHarmonicCount()` and the rebuild loop convert against the *incoming* fundamental; the accumulator advance and the outgoing-angle reconstruction convert against the *outgoing* one, and share a single hoist because neither `frequency` nor `frequencyOffsetAtLastRetune` is overwritten until the end of the retune. Converting only some of them would have broken the invariant the sine-sign recovery depends on: that its reconstruction is *the same expression* that produced the coefficient it is reading back.
  - **A zero fundamental now divides, where the additive form never did.** No MIDI note produces one, but a default-constructed `ActiveNote` does — `offsetAsRatio()` answers 0 there.
  - **Measured drift, on the one case that has an offset:** 36 of 176,400 samples differ, by at most **1.19e-07** — one ULP of a 32-bit float — for an RMS difference of 4.5e-10, or **−146 dB** below the signal peak. The two zero-offset cases came back **byte-identical**, which is the check that makes the approval safe rather than blind: `offset / f0` is exactly 0 there, so the extra add must change nothing, and it did not.
- **`SampleAccurate` is capped at host-block granularity** by JUCE's own VST3 wrapper, not by this code — traced and filed in the active plan (Chapter 6.5), awaiting an accept-versus-bypass decision.
- **No oversampling here**, consistent with §18's exemption for additive (partials are computed directly).

## Reference

Every member of `OvertoneEngine`, one line each, grouped by role.

**Public interface**
- `OvertoneEngine(ParameterRegistry&, DomainStateRegistry&)` — resolves and caches everything the engine reads by name: the five tuning parameters, the envelope's eight, the output level, the locked slot's three, and handles for mute, polarity, all three harmonic arrays and the four scale entries.
- `void prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes)` — stores the sample rate, sizes the voice pool, prepares the output tap, reseeds the randomization generator and cooks the harmonic arrays for the first time. `samplesPerBlock` is unused. Re-calling it reallocates the pool but **not** the tap's ring, which only learns the new rate. Preparing IS the random reset; there is no separate hook.
- `void clear()` — resets every slot to a default `ActiveNote`.
- `void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&)` — once before the loop: refresh the envelope and output settings, then re-cook the harmonic arrays if any chain input moved. Per sample: dispatch any MIDI at that position, run the retune strategy, call `readSample()`, and write the result to all channels. Then once, after the loop: push channel 0 of the filled buffer into the output tap.
- `static double tunedSemitoneOffset(int midiNote, int octave, int semitone, int cent, float coarsePitch, MusicalScale::Choice, bool snapConsumesCoarsePitch)` — the semitone offset from `midiNote` that a given set of tuning values and scale settings produces. Pure and thread-agnostic. The snap consumes the stepped transposition, plus coarse pitch when the flag says so; cent is applied afterwards. With the collection `Off` the result is **bit-identical** to the plain four-term sum, not merely close. Public and static so the pitch rule can be tested as arithmetic; see Design reasoning for why both alternative orderings lose.
- `const AudioTap& getOutputTap() const noexcept` — the generator's summed output, after mute, level and polarity, published for display. Const because a caller that could push would break the tap's single-producer invariant. Safe to read from any thread; silence until a block has been rendered.
- `void noteOn(int noteNumber, float velocity)` — allocates a slot, resets it, stamps `noteOnSequence`, draws this note's phase roll, copies all three cooked arrays unconditionally with the roll folded into the phases, then calls `retuneHarmonics()`. **This is the chain's per-voice tail**, and the only place randomization is applied. **`velocity` is ignored.** Allocates nothing, and advances the generator by exactly one draw.
- `void noteOff(int noteNumber)` — **begins the release** of exactly one slot: the lowest `noteOnSequence` among those that are **active, held**, and match that note number. Clears `isHeld` and calls `envelope.noteOff()`; does not clear `isActive`. A pitch with no *held* voice is a no-op, including one still ringing out on that number. Allocates nothing.
- `double readSample()` — sums every active voice's active harmonics through the recurrence, advancing each harmonic's two-sample state, each voice's envelope, and each voice's `samplesSinceLastRetune`. Applies the envelope per voice, returns 0 if muted, otherwise scales the finished sum by `outputVolumeGain` and inverts it if polarity is engaged, and **retires** any voice whose envelope has reached Idle — the only place `isActive` is cleared. Uses the settings from the last `processBlock()`.

**Voice allocation** *(private)*
- `struct ActiveNote` — per-voice state: `midiNote`, `frequency`, `isActive`, `isHeld`, `envelope`, `activeHarmonicCount`, `noteOnSequence`, `samplesSinceLastRetune`, `frequencyOffsetAtLastRetune`, `fundamentalLockedAtLastRetune`, `randomUnit`, `phaseRoll`, `phasesNeedReseed`, plus eight `Constants::harmonicAmount`-sized arrays (`volumes`, `phases`, `ratios`, `recurrenceCoefficients`, `lastSample`, `secondLastSample`, `harmonicIsAudible`, `phaseAccumulator`). `phaseRoll` is kept rather than discarded after it is applied, so a re-cook can re-apply it instead of snapping the note back onto the phase setting; `randomUnit` is the raw draw it was scaled from, kept *as well* since 2026-09-06 so the depth can be re-derived live rather than frozen at the value it had when the note started. `phasesNeedReseed` is set only by `applyCookedArraysToActiveNotes()` and cleared by the retune that consumes it.
- `void refreshEnvelopeSettings()` *(private)* — re-reads the eight envelope atomics into `envelopeSettings`, once per `processBlock()`. Sustain's dB-to-gain conversion happens here.
- `void refreshOutputSettings()` *(private)* — re-reads the level, the mute and the polarity into their cached per-block form, once per `processBlock()`. A sibling of the above rather than part of it, so that function's name keeps describing its eight parameters.
- `DomainStateRegistry::Handle outputMuteHandle` / `outputPolarityHandle` / `harmonicVolumeHandle` / `harmonicPhaseHandle` / `harmonicRatioHandle` *(private)* — resolved once in the constructor. The audio path never looks a value up by name. The last three are one handle each for all 512 values: an entry is addressed as (handle, element), so the harmonic index is the only thing that varies.
- `bool outputIsMuted` / `outputIsInverted` *(private)* — one block's cached domain-state reads.
- `std::atomic<float>* outputVolumeParam` *(private)* — the output level's atomic. A bare pointer rather than a struct, because the module's other two values (mute, polarity) are domain state and will never sit beside it.
- `float outputVolumeGain` *(private)* — one block's output level as a linear gain, applied to the summed output. Unity before the first refresh.
- `struct AmpEnvelopeParameterPointers` *(private)* / `ampEnvParams` — the envelope's eight atomics, resolved by name in the constructor like the tuning five.
- `AhdsrEnvelope::Settings envelopeSettings` *(private)* — one block's settings, shared by every voice.
- `ActiveNote& allocateNote(int)` — first free slot, else the lowest `noteOnSequence`. The argument is ignored.

**Tuning and retuning** *(private)*
- `double computeTunedFrequency(int midiNote) const` — MIDI note to Hz, then `2^(totalSemitones/12)`, where the offset comes from `tunedSemitoneOffset()`. Reads the four tuning parameters and the four scale entries and defers the whole ordering rule, so the rule is stated in one place rather than here.
- `MusicalScale::Choice currentScaleChoice() const` *(private)* — the key, collection and rotation the three handles currently hold. Rounds rather than casts: the entries hold whole numbers but are stored as floats like every other domain-state value, and a truncating cast would turn a value a hair below an integer into the index beneath it.
- `bool snapConsumesCoarsePitch() const` *(private)* — the coarse toggle, read with the same `>= 0.5f` test every boolean domain-state entry uses.
- `static int audibleHarmonicCount(const std::array<float, 512>&, double, double, double bool, double)` — the rule, as arithmetic: the highest harmonic below Nyquist, plus one, scanning the whole array. Public and pure for the same reason `wrappedPhaseCycles()` is, and because the voice it would otherwise be read out of is private.
- `int computeActiveHarmonicCount(const ActiveNote&, double, bool) const` — the engine-side wrapper: reads the frequency-offset parameter and this engine's sample rate, and calls the rule. Takes the voice since 2026-08-28, because where a harmonic sits is a property of that voice's ratio snapshot rather than of its index.
- `void retuneHarmonics(ActiveNote&, double newFrequency)` — advances all phase accumulators over the elapsed interval at the *old* frequency, then rebuilds each active harmonic's state via the silenced / newly-active / already-running branches described above. Hoists two offset-to-ratio conversions, one per fundamental it works with: the outgoing pair serves both reads of the outgoing frequency, the incoming pair serves the rebuild loop.
- `double offsetAsRatio(double offsetHz, double fundamentalFrequency)` *(file-local)* — the offset expressed as a multiple of the fundamental, answering 0 when there is no fundamental to divide by.
- `bool tuningParametersChanged()` — compares the five current values against `lastSeenTuningValues`, updating it.
- `void retuneAllActiveNotes()` — retunes every active voice to its freshly computed tuned frequency.

**The harmonic chain**
- `static float wrappedPhaseCycles(float cycles)` — reduces any value into the 0..1 cycle fraction every phase here is expressed as. A value already in range comes back **bit-identical**, which is what keeps a default patch rendering exactly the samples it always did; negative inputs wrap into the top of the range, which a bare `fmod` does not. Exactly 1.0 becomes 0.0.
- `static float cookedHarmonicVolume(float drawnVolume, int harmonicIndex, int harmonicCount)` — the drawn volume below the count, zero at or above it. Truncating by zeroing rather than by shortening a loop, so no bound has to agree with `computeActiveHarmonicCount()`.
- `static void cookHarmonicArrays(CookedArrays&, const std::array<InsertSlot, 5>&, const std::array<int, 5>&, float phaseOffsetCycles, int harmonicCount)` — the whole shared cook as arithmetic: every insert in chain order, then the locked slot. Walks by position reading which block sits there; skips a block whose depths are all zero and an order entry naming no real block. Audio thread, allocation- and trig-free.
- `static float rotatedPhaseCycles(float phaseCycles, float ratio, float rotationCycles)` — a phase rotated by a rotation of the whole *waveform*, which is a time shift and therefore scales with the harmonic's own ratio rather than being added equally. Takes the ratio, not `h + 1`, because the remap insert can write a non-integer one. Exact at zero rotation, bit for bit.
- `static float phaseRollCycles(float randomUnit, float randomizePercent)` — a uniform draw mapped onto a symmetric interval whose half-width is the depth's share of half a cycle. Exactly 0 at zero depth for every draw. Takes the draw rather than making one, so the mapping is testable without a seeded generator.
- `bool chainInputsChanged()` *(private)* — compares the phase, count and **randomize** parameters plus the three arrays' `DomainStateRegistry` version counters against `lastSeenChainInputs`, latching as it goes. Randomization was deliberately *out* of the tuple until 2026-09-06, on the reasoning that a note rolls at note-on; it is in now, because the roll is re-derived from the stored draw on every push and a depth change therefore has to mark the cook dirty.
- `void recookArrays()` *(private)* — reads the drawn arrays, the five blocks and the order list, then calls `cookHarmonicArrays()`. The one place degrees become a cycle fraction. Allocation- and trig-free, but it touches 3 × 512 values, so it belongs behind the dirty check.
- `const HarmonicInsert* liveInsertFor(int block)` *(private)* — the effect occupying a block, or nullptr. Answers nullptr for any occupant this build's library does not hold, since a preset from a later build is a normal input.
- `std::array<InsertSlot, 5> readInsertBlocks()` *(private)* — the five blocks' live effects, depths and generic values. The one place a depth percentage becomes a 0..1 fraction.
- `std::array<int, 5> readChainOrder()` *(private)* — the order list as five block indices.
- `void applyCookedArraysToActiveNotes()` *(private)* — copies the fresh arrays into every sounding voice, re-deriving that voice's roll from its stored draw at the current depth, and retunes it. A volume change is free; a ratio change costs a `retuneHarmonics()`. It is also the only setter of `phasesNeedReseed`, which is what makes a phase change audible on a harmonic that is already running.
- `struct BasicsParameterPointers { phase, randomize, count }` *(private)* — the locked slot's cached atomics.
- `struct ChainInputs` *(private)* / `lastSeenChainInputs` — the dirty check's snapshot. Compared with a defaulted `operator==`.
- `std::array<float, Constants::harmonicAmount> cookedVolumes / cookedPhases / cookedRatios` *(private)* — the arrays after the shared half of the chain. Private and staying private: nothing outside may observe an intermediate stage of a chain that later work inserts stages into.
- `struct InsertBlockPointers` *(private)* — one block's eight cached parameter pointers: `depthVolume`, `depthPhase`, `depthRatio` and five `params`.
- `std::array<InsertBlockPointers, 5> insertBlockParams` *(private)* — the forty insert parameters, cached at construction like every other parameter here.
- `std::array<std::array<std::unique_ptr<HarmonicInsert>, libraryCount>, 5> insertInstances` *(private)* — every effect this engine could ever run, built once in the constructor. Empty today. One instance per block rather than one shared, so per-instance state can never be shared by two blocks.
- `DomainStateRegistry::Handle chainOccupantHandle / chainOrderHandle` *(private)* — the chain's topology, read on the audio thread and written only from the message thread.
- `juce::Random harmonicRandom` *(private)* — seeded from the file-local `phaseRandomSeed` at `prepareToPlay()`, so a render is reproducible. Every freshly prepared engine therefore draws the same first value.

**Private fields**
- `struct TuningParameterPointers { octave, semitone, cent, coarsePitch, frequencyOffset }` — the cached atomics.
- *(Both `harmonicVolumePointers` and `harmonicPhasePointers` are gone as of 2026-08-28 — 1,024 cached atomic pointers collapsed into two handles when the arrays became domain state.)*
- `std::array<float, ParameterConfigs::tuningParameterCount> lastSeenTuningValues`, `int samplesSinceLastPeriodicRetune`, `ParameterRegistry& registry`, `std::vector<ActiveNote> activeNotes`, `std::uint64_t nextNoteOnSequence`, `double sampleRate = 44100.0`.

**File-local**
- `static int roundToInt(float)` — `std::lround` wrapper used for the integer tuning parameters and for harmonic count.
- `static constexpr juce::int64 phaseRandomSeed` — the randomization generator's fixed seed. File-local because nothing outside has any business choosing it; fixed because a recorded null baseline needs the same notes to render the same samples.
- `double offsetAsRatio(double, double)` — see above.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Inserts/HarmonicInsert.h`](src/Generate/Overtone/Inserts/HarmonicInsert.h)
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.h`](src/Generate/Overtone/Inserts/HarmonicInsertType.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)

## The clip stage (2026-09-30)

`clipped()` is the output stage's last word, after polarity: hard clips at full scale rather than a threshold (a threshold would be a limiter), soft is tanh because it is bounded with no knee to keep in step, and hard wins if modulators engage both.

## Why the bend comes after the snap

A bend has to slide between scale notes, which it cannot do if the snap pulls it back onto them.

## What legato means here

The developer defined legato as a new mono note continuing the running modulations instead of retriggering them, separate from whether it glides.

## Where a glide starts (2026-10-03)

`glideOrigin()` lets Always glide from the last note even after it has finished sounding, from that note's own pitch, because refusing a finished voice meant Always stopped gliding once a release ended.

## Poly legato (2026-10-03)

With more than one voice and Legato on, a new note takes over the newest held voice's amp envelope and modulators, so notes triggered at different moments move in sync, the developer's reason; mono legato still moves the one voice.

On 2026-10-06 `readSample()` became `renderSegment()`, which renders each voice over a whole segment between chunk boundaries and MIDI events, bit-identically, so the harmonic loop could be vectorised.

**Onsets at note start (2026-10-29).** A voice turns each harmonic's onset cycles into samples at its own frequency when the note starts and keeps that harmonic silent, its oscillator still running, until they pass, honoured per render segment; a cook reaching a sounding voice never restarts an onset.

**2026-10-31:** Note lifetime moved to `VoicePool`, and mute, polarity and clip moved from the sum to each voice, because the matrix is per voice.

**2026-10-31:** Each engine reads its own generator's ids, and the Amp Env toggle lets a modulator take a generator off the anchor; the scale stays shared.

## Per-voice stage (2026-11-01)

A per-voice insert computes its response for each voice every chunk, so Hz, keytrack and per-note envelopes work; the shared cook with a harmonic-index cutoff was rejected because it steps at block rate and offers only full keytrack.

## 2026-12-05 — the PM/FM band limit counts aliasing samples

- Each harmonic now fades by the share of a segment's samples on which the phase offset pushes it past Nyquist, gliding over 2 ms, instead of by the largest step held for 30 ms.
- The held largest step silenced whole notes under a bright square or saw modulator, whose edge steps the phase past Nyquist in one sample, which the developer heard as gaps and clicks.
- The segment's steps are sorted with running sums, so a harmonic costs two binary searches instead of a pass over the samples.

## Copy phases (2026-12-05)

- A unison copy rolls its phase from its own draw, hashed from its owner's, so Randomize 0 starts every copy in phase and the developer hears the retrigger they expect.
- The hash keeps copies off the generator's sequence, so adding unison never changes a later note's draw.
