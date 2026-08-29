# Analysis — module doc

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The files here: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md), [`docs/human-documentation/src/Core/Analysis/WaveformTrigger.md`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md) and [`docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md`](docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md).
- Its only producer today: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- The other audio-thread-to-message-thread path in the plugin: [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md).
- [`docs/glossary.md`](docs/glossary.md) — **tap**, **analyzer**, **visualizer**.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.3 — the analyzer effects this folder is groundwork for.

## Role
**How audio reaches the interface.** Everything that carries samples off the audio thread so something can draw them.

## Design reasoning

**The folder exists because there was no such path at all.** Before 2026-08-29 the plugin had no meters, no scopes and no FIFO; [`TempoSource`](docs/human-documentation/src/Core/Timing/TempoSource.md)'s single cached atomic was the entire audio-thread-to-message-thread story. That gap — recorded as prerequisite **P2** in the overtone design record and left ungrilled for four days — is what gated two of the waveform display's three views, and nothing else in the plugin.

**It is in `Core/` and general on purpose, not by speculation.** The developer's reason: *"there will be more analyzers in this plugin so this option prepares for that."* It is also self-justifying rather than hopeful — the measured spectrum's own argument for existing is being comparable against a similar scope later in the effects chain, which only pays off once a second instance exists, and §16's eight oscillator lanes make it eight instances of the waveform tap alone.

*Rejected:* a bespoke class shaped exactly for the two views the display wants — the smallest possible thing, with no speculative API. *Also rejected, and explicitly:* building it bespoke but filing it in `Core/` under a general name, which produces a class whose name promises more than it delivers — the same drift the design record already complains about in `PresetSerializer`'s doc.

**A tap carries samples; the arithmetic that interprets them lives here too.** [`WaveformTrigger`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md) and [`SpectrumAnalyser`](docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md) are both here, and it is here rather than beside its one caller for the same reason the reconstruction is a free function beside the computed view: the design record says a measured view is not screenshot-testable, so its correctness has to come from unit tests, and a free function over a buffer is testable where the same logic inside a timer-driven component is not. **Tuning values do not follow the arithmetic here** — the trigger's hysteresis fraction lives on the calling view's config, because how much hysteresis a signal wants is a judgement about content and the algorithm is a fact.

**Raw samples cross the boundary; every transform happens on the reader's thread.** This is the rule the folder is organised around, and it is what keeps one primitive from becoming several. A tap carrying FFT bins serves only consumers wanting that exact size, window and averaging, so the second analyzer wanting anything different forces a second tap. It also keeps an O(n log n) burst off `processBlock()`, which at 512 partials across up to 32 voices is already the hot loop. It is the idiom the vendored JUCE uses in its own analyser examples.

*Rejected:* the audio thread running the FFT and publishing magnitude frames. It would allow a true continuous average, where every sample contributes exactly once — something a polled reader can never reach — and that was declined because this is a visual instrument rather than a certified measurement. *Also rejected:* a hybrid, with a separate bin-publishing tap for the spectrum, which pays the two-taps cost on day one for the sake of one block.

**A tap is owned by its producer and reached by a typed accessor — there is no tap registry.** [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) and [`DomainStateRegistry`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md) exist because their contents are genuinely dynamic in count — 512 harmonics addressed by index from config tables. Taps are not: they sit at a small number of fixed, architecturally significant points that a consumer already has a typed path to. A registry would buy an id you can typo and a `resolve()` that can fail at runtime, to solve a lookup problem that does not exist.

**The counter-argument is recorded because it may return.** If §4.3's post-V1 analyzer effects become *user-placeable*, the set of tap points becomes dynamic, and a registry is exactly what that wants. Nothing here forecloses it.

## Testing

`AudioTapTests` covers the primitive in isolation — ring arithmetic, channel averaging, the tearing rule, and zero allocation on both the write and read paths. `OvertoneEngineTapTests` covers the wire between a producer and its tap.

**The two are deliberately separate**, and the reason generalises to every future tap: a tap that is never pushed to behaves exactly like a correct tap over a silent instrument. Both draw a flat line, and nothing about the picture says which it was. Proving the ring correct and proving it is actually fed are different claims, and only the second one catches a producer wired to the wrong buffer.

## History & evolution

**Created 2026-08-29** by plan B of the measured-views set, which shipped nothing visible on purpose. Every other plan in this project moved something on screen; this one landed a tested primitive with no consumer, because it is the only place in the set where genuinely hard correctness lives — lock-free, cross-thread, and wrong in ways that produce *plausible pictures* rather than crashes. "The scope looks wrong" is a terrible place to discover a lock-free bug, since every layer between the bug and the symptom is also new.

*Rejected:* folding the tap into the oscilloscope plan so it would be proven by its first consumer instead of by tests — a legitimate three-plan set, but it gives the hardest piece the weakest verification.

## Open questions / friction with Plugin-vision

- **There is one tap and one producer.** Everything about the folder being *general* is currently a claim about the API rather than an observed fact, and the first thing that will test it is the second producer.
- **The trigger and the analyser have one caller each**, and the same caveat applies: both are written to be general over a buffer, but nothing has yet asked either for anything its one view does not want.
- **Nothing enforces the single-producer invariant.** A second caller of `push()` would corrupt the ring with no assertion and no test catching it. A debug guard is possible; it was not built because inventing a guard for a hypothesis is how an API grows past what it does.
- **Where a tap belongs once the mixer matrix exists is undecided.** Today the generator's output and the plugin's output are the same samples. They stop being the same the moment the matrix lands, and whether the existing tap stays where it is or moves is a question for whoever builds it.
- **Channel semantics are storage-only.** The ring stores N channels and readers average them to mono; what a trigger should fire on, or what a spectrum should analyse, is deliberately undecided because neither has a consumer yet.

## Reference

- [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md) — the primitive: an N-channel non-draining ring with a lock-free single-producer write and a validity-checked read.
- [`docs/human-documentation/src/Core/Analysis/WaveformTrigger.md`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md) — where a trace should start, so a steady signal is drawn at the same phase every frame.
- [`docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md`](docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md) — a windowed FFT into dB, with the asymmetric per-bin smoothing that gives the spectrum view its character.

## Source files

**Related — source for files this doc refers to:**
- [`src/Core/Analysis/AudioTap.h`](src/Core/Analysis/AudioTap.h)
- [`src/Core/Analysis/SpectrumAnalyser.h`](src/Core/Analysis/SpectrumAnalyser.h)
- [`src/Core/Analysis/SpectrumAnalyser.cpp`](src/Core/Analysis/SpectrumAnalyser.cpp)
- [`src/Core/Analysis/WaveformTrigger.h`](src/Core/Analysis/WaveformTrigger.h)
- [`src/Core/Analysis/WaveformTrigger.cpp`](src/Core/Analysis/WaveformTrigger.cpp)
- [`src/Core/Analysis/AudioTap.cpp`](src/Core/Analysis/AudioTap.cpp)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Tests/UnitTests/AudioTapTests.cpp`](src/Tests/UnitTests/AudioTapTests.cpp)
- [`src/Tests/UnitTests/OvertoneEngineTapTests.cpp`](src/Tests/UnitTests/OvertoneEngineTapTests.cpp)
