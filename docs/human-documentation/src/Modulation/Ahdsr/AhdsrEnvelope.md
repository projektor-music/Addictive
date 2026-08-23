# AhdsrEnvelope

## Related docs
- The curve function it is required to render from, and nothing else: [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md).
- The graph that draws the same envelope from the same curve: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- The parameters a caller resolves `Settings` from: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- [`docs/glossary.md`](docs/glossary.md) — **anchor AHDSR**, **tension / shape**.

## Role
One voice's five-stage amplitude envelope, as a plain state machine: the caller hands it settings and asks for the next sample.

## Design reasoning

**It is deliberately ignorant, and that ignorance is the deliverable.** It knows nothing about parameters, the `ParameterRegistry`, the processor, or JUCE beyond basic types. That is what makes it unit-testable without a processor — the whole suite constructs one on the stack and drives it — and it is what will let the same class serve the generic AHDSR modulators later without first being unpicked from the amplitude path it was written for.

**`Settings` is passed per call rather than stored, and the reason is arithmetic.** The parameters are *global* — one amplitude envelope for the whole plugin — while the envelope instances are *per-voice*. Storing them would mean up to `Constants::maxVoices` copies of the same eight numbers to keep in sync, and a setter to keep them synced with. The engine instead builds **one `Settings` per block** and hands the same const reference to every voice: eight atomic loads per block, not eight per voice per sample. A parameter change is then picked up without any notification mechanism, and this class holds no parameter state that can go stale.

**Reading the settings fresh every sample is what makes a mid-stage parameter change smooth.** Stage position is a phase in `[0, 1]`; the time parameter only sets the *increment*. Move a stage's duration while it is running and the phase keeps its position while the increment changes, so the stage retimes with no discontinuity. Capturing durations at note-on — the obvious alternative — would make a knob move audible only on the next note.

**A stage transition emits that stage's own end level, exactly.** 1.0 ending attack, `sustainGain` ending decay, 0 ending release, assigned rather than left to the curve's arithmetic at phase 1. `EnvelopeCurve::apply()` is already exact at its endpoints by construction, so this is belt-and-braces on that — but it also means the endpoint stays exact if a future edit changes how the phase is accumulated.

**The consequence, accepted knowingly: a zero-length stage costs exactly one sample.** `holdMs` is legitimately 0 (it is the registered default), so this is an ordinary case rather than a guard against bad input. That sample is emitted at 1.0 — the level Hold both begins and ends on — so it is continuous with the samples either side, and it puts every later stage one sample late. That sits inside the one-sample tolerance the stage timings are specified to. The rejected alternative was looping stage transitions within a single `nextSample()` call so a zero-length stage costs nothing; it makes the timing exact but skips the boundary level entirely, and "attack never outputs exactly 1.0" is a worse property than "hold costs one sample".

**`phaseIncrement()` returns a value greater than 1 for a stage shorter than one sample.** That is how a zero-length stage completes on its first call, instead of being special-cased with a branch at every use site or dividing by zero. It is static and pure so the zero and sub-sample cases can be exercised directly.

**Release captures the current level, always.** `noteOff()` stores `releaseStartLevel = level` and the release stage scales the curve down from there. Assuming release starts from `sustainGain` is the natural-looking bug, and it is audible: a note released during attack or decay would jump *up* to full and then fall. The test for this asserts the first release sample is not above the level at note-off, which is exactly the jump that mistake produces.

**`noteOn()` always restarts from level 0, including on a retrigger.** Starting from the current level would be a legato behaviour, and legato is a voice-allocation decision rather than an envelope one — this class is deliberately not where that gets chosen.

**`isActive()` is false only in `Idle`.** The engine will use it to decide a voice is finished, so returning false during release would cut the tail off every note. Stated as a contract at the declaration for that reason, not as a description of the implementation.

**Determinism is a hard requirement, not a nicety.** `plugin-vision.md` §21 requires the anchor AHDSR to be deterministic so modulated renders reproduce under null-testing. Nothing here reads a clock, a random source, or any global state. The test asserts **bit-identical** output between two identically-driven instances rather than agreement within a tolerance, because an epsilon would be testing a weaker claim than the null-testing suite actually relies on.

## History & evolution

**Created 2026-08-23**, as the first chapter of the plan's Phase 2 and the first code in this project that will make the envelope audible — though it is **not yet wired to anything**. Chapter 6 deliberately builds and tests the state machine in isolation; the engine hookup and the voice-lifetime change that goes with it are Chapter 7, which is the plan's riskiest step. Both null-test suites still render bit-identical after this chapter, which is the evidence that nothing was wired up early rather than an assertion of it.

**Allocation-freedom is asserted rather than claimed.** Nothing about the source makes it visible — every member is a scalar and no call path obviously allocates — which is exactly why it needs a test: a future edit reaching for a `juce::String` in a log line would compile and pass every other case in the suite. It uses the same `AllocationCounter` the overtone engine's guard does.

## Open questions / friction with Plugin-vision

- **Nothing here is audible yet.** Until Chapter 7 wires it into `OvertoneEngine`, this class is tested code with no caller, and no null-test baseline covers it.
- **Sustain has no time and therefore no shape**, which is correct for an AHDSR but means the class cannot express a decaying sustain (a "fade" some synths offer). That follows from the five-stage model settled 2026-07-25 and is not a limitation to work around here.
- **`Settings` has no smoothing.** A large jump in `sustainGain` between two blocks steps the output rather than gliding, since the level is read straight from the setting during Sustain. Whether that needs a smoother is a Chapter 7 question, once there is real audio to hear it on.
- **The one-sample cost of a zero-length stage is documented, not tested against the engine.** The unit suite pins it at the class level; whether it is audible in a real render is not something any current test could show.

## Reference

- `enum class Stage { Idle, Attack, Hold, Decay, Sustain, Release }` — `Idle` is the only inactive one.
- `struct Settings` — `attackMs`, `holdMs`, `decayMs`, `sustainGain`, `releaseMs`, `attackShape`, `decayShape`, `releaseShape`. Times in **milliseconds**, `sustainGain` a **linear** 0..1 gain, shapes are `EnvelopeCurve` values. Defaults are deliberately audible rather than neutral.
- `void prepare(double newSampleRate)` — stores the rate and resets. Must run before anything else. A non-positive rate is ignored rather than stored.
- `void reset()` — straight to `Idle` at level 0, no release. For a voice being stolen.
- `void noteOn()` — restarts at `Attack` from level 0, whatever stage was running.
- `void noteOff()` — enters `Release` from the **current** level. A no-op when already `Idle`.
- `float nextSample(const Settings&)` — **mutating**: advances one sample and returns the new level, a linear gain in [0, 1].
- `bool isActive() const` — false only in `Idle`; true throughout release.
- `Stage getStage() const` / `float getLevel() const` — peeks; neither advances.
- `static float phaseIncrement(float stageMs, double sampleRate)` *(private)* — pure; greater than 1 for a stage shorter than a sample, which is what completes a zero-length stage immediately.
- `void enterStage(Stage)` *(private)* — the one place a stage transition happens; resets the phase.
- Fields *(private)*: `sampleRate`, `stage`, `phase` (held separately from `level`, because only the phase advances uniformly), `level`, `releaseStartLevel`.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrEnvelope.h`](src/Modulation/Ahdsr/AhdsrEnvelope.h)
- [`src/Modulation/Ahdsr/AhdsrEnvelope.cpp`](src/Modulation/Ahdsr/AhdsrEnvelope.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/EnvelopeCurve.h`](src/Modulation/EnvelopeCurve.h)
- [`src/Tests/UnitTests/AhdsrEnvelopeTests.cpp`](src/Tests/UnitTests/AhdsrEnvelopeTests.cpp)
- [`src/Tests/AllocationCounter.h`](src/Tests/AllocationCounter.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
