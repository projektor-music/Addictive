# AudioTap.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/Analysis/_module.md`](docs/human-documentation/src/Core/Analysis/_module.md).
- Its only producer today: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- Where its capacity comes from: [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md).
- The plugin's other cross-thread cache, and the whole of what existed before this: [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md).
- [`docs/glossary.md`](docs/glossary.md) — **tap**.

## Role
An N-channel non-draining ring of raw samples: written by the audio thread, readable at any time by any number of analyzers. The plugin's audio→UI data path.

## Design reasoning

**It is a history buffer, not a queue, and every other decision follows from that.** Reading does not consume. The oscilloscope and the spectrum are two independent readers of the same tap, and neither destroys the other's data.

*Rejected:* `juce::AbstractFifo`, which is the obvious JUCE answer and the wrong one. Its own documentation says single-reader/single-writer with consume semantics, so whichever view polled first would take the samples the other needed — forcing one FIFO per view, and smuggling in exactly the two-taps cost that publishing raw samples was chosen to avoid. **Nothing here needs every sample delivered exactly once, which is the one property a queue exists to provide.** A scope is by nature a window onto recent history, not a work queue.

**Tearing is caught by the write position doubling as a sequence counter.** The reader notes the position, copies backwards from it, re-reads it, and reports failure if the writer advanced far enough to have overwritten part of what was taken. This costs the writer nothing extra — the atomic store has to exist anyway — and it is correct *by construction* rather than by an arithmetic argument that a higher sample rate or a stalled message thread could invalidate.

*Rejected:* sizing the ring so lapping cannot happen, which is correct today by a calculation nothing enforces and silently wrong the first time a host stalls the message thread. *Also rejected:* simply accepting torn frames, which is a visible glitch in exchange for nothing.

**A false return is normal, not an error**, and saying so in the header matters: a caller that treated it as a failure would log or assert on ordinary operation. It means "try again next tick", and the right response is to keep the frame already held.

**The slack is exactly `capacity - numSamples`.** The writer may advance during a copy without invalidating it — only far enough to reach back into what was taken does. That is zero when the whole ring is requested, so any write at all tears a full-capacity read. This rule is exposed as a static `isReadStillValid()` rather than being buried in the read path, purely so it can be tested — see Testing.

**The allocation happens once and never moves.** This is the one decision that is *not* in the plan the class was built from, and it was settled with the developer on 2026-08-29 after the gap surfaced during implementation. The plan's protocol covers `push()` against a read and says nothing about `prepare()` against one — but `prepare()` allocates, the host calls `prepareToPlay` off the message thread, and a view's timer can already be inside a read when it does. A resizing `std::vector` frees the memory being read.

So a later `prepare()` republishes the sample rate and returns: it does not resize, reallocate or clear. **The cost is one window of samples captured at the old rate**, overwritten within one window's worth of audio — a picture, not a measurement.

*Rejected:* reallocating and documenting that a reader must not overlap `prepare()`. The invariant is unenforceable, because a view's timer cannot honour it. *Also rejected:* a grow-only ring publishing a new buffer through an atomic pointer while keeping retired ones alive — safe, and it would let capacity scale with the rate, but it is real machinery that deliberately never frees.

**The consequence a caller must know**: capacity is a *ceiling*, so it has to be sized for the highest rate worth supporting rather than for the incoming one. That is why the milliseconds policy lives in [`Constants`](docs/human-documentation/src/Core/Util/Constants.md) and not here.

**Capacity doubles as the "is the ring built" flag.** It is stored with release ordering *after* the allocation and the channel count, and the reader tests it before touching the vector at all. That ordering is load-bearing rather than tidy: publishing it first would let a reader into a ring still being built, and `ring.data()` on a concurrently resizing vector is undefined even if the result is discarded. `channels` can stay a plain `int` for the same reason — a reader that has seen a non-zero capacity has necessarily seen everything written before that store.

**The sample rate is published as its own atomic, outside the torn-read protocol.** Both measured views need it — the scope to turn a millisecond window into a sample count, the spectrum to place bins on an Hz axis — and it changes only when the transport is reconfigured. A reader that catches the old value for one frame draws a window at a very slightly wrong duration, which is not worth a retry.

**Channels are stored, not interpreted.** The ring holds every channel it was prepared for and the reader averages them. **An average, not a sum**, so the level does not jump the day the producer becomes stereo — and pushing identical content to both channels therefore returns it unchanged, which is the property that makes today's mono producer indistinguishable from a summing one.

**The caveat is in the header rather than left to be discovered: a mono average cancels out-of-phase stereo content**, so a future stereo producer can show a null here that is not audible as one. A silent trace over audible sound would otherwise read as a bug in the tap.

*Rejected:* a mono-only ring — honest for its only producer, and the plugin's stereo/mono architecture is still open — but the spectrum's named second consumer sits past the mixer, where everything is stereo. *Also rejected:* deciding now what channel a trigger fires on or what a spectrum analyses, which have no consumer and would be guesses. **Storage is cheap to generalise; semantics are not**, so only the storage was generalised.

**A producer supplying fewer channels than the tap was prepared for has its last channel duplicated into the remaining rows.** Without that, the unwritten rows keep whatever they held and the average is pulled toward it — at worst halving the level, which looks like a quiet patch rather than a bug.

**A block longer than the ring keeps only its most recent `capacity` samples**, while the write position still advances by the full length. The earlier samples would be overwritten within the same call anyway; advancing by the true length is what keeps the sequence counter honest about how much has gone past.

**A window longer than the history returns silence at its *oldest* end** — the start of the destination, since that is where the requested window's oldest end sits. This is handled explicitly rather than by letting the 64-bit counter underflow. **That is not a hypothetical**: the underflowing version was written first, and it lands on ring slots holding unrelated samples, which reads as real audio rather than as silence.

**Reading before `prepare()` is refused rather than zero-filled**, and a refused read leaves the destination untouched. A caller keeping its previous frame on a false return would otherwise have that frame silently wiped by a call that failed.

**The write position is a monotonic total, never an index and never reset.** The ring slot is that total modulo capacity. Sixty-four bits so it cannot realistically wrap — at 192 kHz that is over a million years — which is what lets it double as the sequence number the read protocol compares against.

**Deliberately not handled**, none of it an oversight: no resampling (the rate is published so a reader converts for itself), no channel selection, no timestamps, no "how much is new since I last read" (nothing tracks per-reader state, which is what keeps it multi-reader), and no overflow or dropout reporting (a tap that is not read often enough simply shows a later window — that is what a scope does).

## Testing

`AudioTapTests` — twelve cases. Content is a **monotonic ramp almost everywhere**, because it is the one pattern where every interesting failure is visible in the values themselves: a wrap read in the wrong order, a window taken from the wrong end of the ring, and an off-by-one in the start position all produce numbers that are not consecutive. A constant signal would hide all three.

**The tearing rule is pinned through `isReadStillValid()` rather than through `readLatestMono()`, and that is a real limitation rather than a shortcut.** The check happens inside a single call, so no single-threaded test can interleave a push into the middle of a read, and a threaded one could only hit the exact boundary by luck. The plan that specified this chapter asked for the interleaving to be "driven by hand", which is not reachable. Exposing the rule is what makes the boundary — and one sample past it, at both partial and full capacity — assertable at all.

**A threaded case then covers the path that rule sits in.** It cannot assert that any particular read is rejected, since that depends on timing the test does not control; it asserts the property that actually matters and that a broken protocol violates — **every window reported as coherent IS coherent**, checked by requiring accepted frames to be consecutive. In practice it does exercise the reject branch (10 rejections in 2000 attempts when first run), but nothing asserts a ratio.

`push()` and `readLatestMono()` are held to zero heap allocations, with a **local** self-check of the counting harness: `--filter AudioTap` runs the suite alone, and a global `operator new` replacement that had stopped taking effect would otherwise turn both counts into a silent pass.

`OvertoneEngineTapTests` covers the wire, separately and on purpose — a tap that is never pushed to behaves exactly like a correct tap over a silent instrument, and nothing about a flat trace says which it was.

**Not covered:** pushing from a real audio thread, and `prepare()` racing a reader — the allocate-once decision removes that race by construction rather than by a test.

## History & evolution

**Created 2026-08-29**, closing prerequisite **P2** — *"there is no audio→UI data path"* — which had been open since 2026-08-25 and was never blocked on anything except never having been grilled.

**It shipped with no consumer, deliberately.** Every other plan in this project moved something on screen. This one is the only place in its four-plan set where genuinely hard correctness lives, and the failures are all *plausible pictures* rather than crashes, so isolating it means a failure here is unambiguous.

**Two bugs were written and caught before the first commit had tests on it**, both in the read path: counting the window back from the ring's oldest sample instead of from the requested length, and the counter underflow described above. Both would have drawn a confident, wrong waveform.

**`isReadStillValid()` was extracted during the test chapter**, not designed up front — it exists because the rule was otherwise untestable.

## Open questions / friction with Plugin-vision

- **Nothing enforces the single-producer invariant.** A second caller of `push()` corrupts the ring with no assertion and no test catching it. A debug guard is possible; it was not built because inventing a guard for a hypothesis is how an API grows past what it does.
- **Capacity is fixed for the process, so a very unusual host rate degrades the longest window** rather than failing. Above 192 kHz the ring simply holds proportionally less time.
- **The mono average's phase cancellation has no consumer yet**, so nobody has seen it happen. It is documented ahead of the first stereo producer precisely because it will not look like a bug in the tap when it does.
- **`readLatestMono()` is the only read.** A consumer wanting a single channel, or wanting to know how much is new, has to be given a new method — and both are things the "deliberately not handled" list says to decide against a real consumer rather than now.

## Reference

**Setup**
- `void prepare(int numChannels, int capacityPerChannel, double sampleRate)` — message thread / `prepareToPlay` only. Allocates and zero-fills on the **first call only**; later calls republish the rate and return, asserting the shape is unchanged. Size capacity for the highest rate worth supporting.

**Audio thread**
- `void push(const float* const* channelData, int numChannels, int numSamples) noexcept` — the single producer. Two `memcpy`s per channel plus one release store. Does nothing before `prepare()`. Duplicates the last supplied channel if under-supplied; keeps only the last `capacity` samples of an oversized block.

**Any thread**
- `bool readLatestMono(float* destination, int numSamples) const noexcept` — copies the most recent `numSamples`, averaged across channels. **False means "keep your previous frame"**, and leaves `destination` untouched. Refuses a non-positive length, a length past capacity, a null destination, and any read before `prepare()`.
- `static bool isReadStillValid(std::uint64_t before, std::uint64_t after, int capacityPerChannel, int numSamples) noexcept` — the tearing rule, exposed so it can be tested.
- `double getSampleRate() const noexcept` / `int getCapacityPerChannel() const noexcept` / `int getNumChannels() const noexcept` — all zero before the first `prepare()`.

**Private**
- `std::vector<float> ring` — channel-major, allocated once, never resized.
- `std::atomic<int> capacity` — also the "ring is built" flag; released after the allocation.
- `std::atomic<std::uint64_t> writePosition` — a monotonic total of samples written per channel, never reset. The sequence counter.

## Source files

**Documents this file:**
- [`src/Core/Analysis/AudioTap.h`](src/Core/Analysis/AudioTap.h)
- [`src/Core/Analysis/AudioTap.cpp`](src/Core/Analysis/AudioTap.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)
- [`src/Tests/UnitTests/AudioTapTests.cpp`](src/Tests/UnitTests/AudioTapTests.cpp)
- [`src/Tests/UnitTests/OvertoneEngineTapTests.cpp`](src/Tests/UnitTests/OvertoneEngineTapTests.cpp)
- [`src/Tests/AllocationCounter.h`](src/Tests/AllocationCounter.h)
