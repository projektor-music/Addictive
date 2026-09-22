# TempoSource

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- Its only consumer today: [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md) — note-value parsing is the reason this file exists.
- Its owner, and the reason its declaration order is load-bearing: [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md).
- [`docs/lessons.md`](docs/lessons.md) — the `getPlayHead()`-is-`processBlock`-only finding recorded 2026-08-24.

## Role
Caches the host's tempo on the audio thread so any other thread can read it safely, with a stated fallback for when the host reports none.

## Design reasoning

**It carries the transport as well as the tempo, as of 2026-09-13.** A host-synced modulator needs a
bar position to lock its phase to, and that position has to cross the same audio-thread-to-message-thread
boundary the tempo already did. The position follows the tempo's rule — a host that stops reporting
leaves the cached value alone — while the play state does not, because JUCE reports it as a plain `bool`
rather than an `Optional`, so "the host did not say" is not a state that reaches this class.

**`setFixedTransport()` exists because a transport-locked modulator cannot be null-tested otherwise.**
An offline runner has no playhead to read a position from, so without an injector a synced modulator's
render would not be reproducible — and a baseline that is not reproducible is not a baseline. It
**latches**: once called, `setFromPlayHead()` is inert for the rest of that object's life, so a stray
playhead cannot overwrite a harness's transport part-way through a render. There is deliberately no way
back: the only thing that sets it owns the whole render, so handing control back to a playhead mid-run
is not a situation that exists.

**Zero is a real bar position, unlike a zero tempo.** The tempo uses zero as "never reported" and the
getter substitutes a fallback; a timeline genuinely starts at zero, so there is no sentinel here and no
fallback. A caller that needs to tell "at the start" from "never reported" asks `isTransportPlaying()`.

**It exists because of a JUCE constraint, not a convenience.** `juce::AudioPlayHead::getPosition()`'s own doc comment is categorical: *"You can ONLY call this from your processBlock() method! Calling it at other times will produce undefined behaviour, as the host may not have any context in which a time would make sense, and some hosts will almost certainly have multithreading issues if it's not called on the audio thread."* Note-value input (`1/8`, `1/4T`) is parsed on the **message thread** and needs a BPM, so reading the playhead where the tempo is wanted is not a trade-off to weigh — it is undefined behaviour. The tempo has to be carried across the thread boundary, and one atomic written per block is the cheapest correct way to do it.

**A named type rather than a bare `std::atomic<double>` on the processor, and that was a deliberate fork.** The smaller change would have been a plain member on [`PluginProcessor`](docs/human-documentation/src/PluginProcessor.md). It lost on three counts, all stated when the choice was made: the fallback rule ("what BPM when the host reports none") ends up inline in a lambda rather than having a home; the next consumer — a tempo-synced LFO, an arpeggiator — has to reach into the processor for it; and a named seam is directly unit-testable with no processor at all, which is what [`src/Tests/UnitTests/TempoSourceTests.cpp`](src/Tests/UnitTests/TempoSourceTests.cpp) does.

**Zero means "never set", which is why the getter carries the fallback rather than the field.** The obvious alternative is defaulting the member to 120. It was rejected because a real 120 BPM and a never-set 120 would then be indistinguishable — including to a test, which could no longer tell the fallback path from the cached one. Keeping the sentinel out of band costs one comparison per read.

**Four ways of getting no tempo, and all four leave the cached value alone.** A null playhead, a host reporting no position at all, a position whose tempo field is unset, and a non-positive BPM are each ignored rather than treated as "reset to the fallback". The reason is behavioural: a host that stops reporting mid-session — transport stopped, position lost — must not silently drag a correctly-cached tempo back to 120, because a note value typed at that moment would then mean something else than the same keystrokes a second earlier.

**`getBpmOrFallback()` never returns a value unsafe to divide by**, which is why the non-positive rejection happens on the way *in* rather than being filtered on the way out. Callers are told they may divide without a guard, and that promise is only cheap to keep if a bad value never gets stored.

**It deliberately knows nothing about time signature or transport state.** Note values are absolute durations rather than bar-relative ones — a whole note is four beats in 3/4 exactly as in 4/4 — so the meter is not needed to turn `1/8` into milliseconds. Adding it would be speculative surface.

**`setFixedTransport()` is callable between blocks, not only before the render starts.** The latch makes
repeated calls safe — it silences the playhead path once and for all, so the two can never fight — and a
harness rendering a transport-locked modulator has to move the position as the render proceeds. Set once
and left there, such a modulator renders frozen at a single phase, which is a render no real host would
ever produce. The rejected alternative — letting the harness write the three cached values directly —
would have given the offline runner a second write path into state whose single writer is the point.

## History & evolution

**2026-09-13 — gained the transport and the injector.** Transport position and play state were on this
class's own "deliberately not handled" list until a host-synced modulator needed a bar position.

**Created 2026-08-24**, as the first step of the typed-parameter-input work, and it is the plugin's **first audio-thread-to-message-thread data path**. Everything crossing that boundary before it went the other way (the UI writing parameters, the engine reading them through cached atomics); nothing had yet needed to publish a value *from* the audio thread for the UI to read.

**Its folder is new too.** `src/Core/Timing/` did not exist; it was created for this file rather than dropping it into `Core/Util/`, on the expectation that tempo-derived state (a transport-aware LFO, an arpeggiator clock) belongs together rather than beside `Constants.h`. That is a bet on future shape, and consistent with [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md)'s own note that the folder set is "a snapshot, not a taxonomy".

## Open questions / friction with Plugin-vision

- **Nothing reads it on the audio side yet.** It is written every block and read only by the message thread. A tempo-synced modulator would be the first audio-side reader, and would want more than BPM — at minimum the transport position, which this class deliberately does not cache.
- **The fallback is a constant, not a preference.** 120 BPM is right for a standalone build with no host, but there is no way for a user to say otherwise, and no indication in the UI that a typed note value resolved against a guess rather than against the session tempo.

## Reference

- `static constexpr double fallbackBpm = 120.0` — the tempo assumed when the host reports none.
- `void setFromPlayHead(juce::AudioPlayHead* playHead) noexcept` — caches the host's tempo. **Audio thread only**; allocation-free and lock-free. Accepts a null pointer. Stores only a positive BPM from an engaged position, leaving any previously cached value untouched otherwise.
- `[[nodiscard]] double getBpmOrFallback() const noexcept` — the last cached tempo, or `fallbackBpm`. Callable from any thread; never returns zero or a negative value.
- `std::atomic<double> bpm { 0.0 }` *(private)* — the cached tempo. Zero is the "never set" sentinel, not a default of 120; see Design reasoning. Read and written with `std::memory_order_relaxed`, since nothing else is published alongside it.

## Source files

**Documents this file:**
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)
- [`src/Core/Timing/TempoSource.cpp`](src/Core/Timing/TempoSource.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ParameterFormats.h`](src/Core/Parameters/ParameterFormats.h)
- [`src/Core/Parameters/ParameterFormats.cpp`](src/Core/Parameters/ParameterFormats.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
- [`src/Tests/UnitTests/TempoSourceTests.cpp`](src/Tests/UnitTests/TempoSourceTests.cpp)
