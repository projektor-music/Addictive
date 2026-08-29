# Measured views, plan B — the audio→UI tap

⛔ **Do not start this plan yet.** It is plan **B of four**, written in one session on 2026-08-29 and
meant to run in order: **A → B → C → D**. Plan A —
`docs/plans/2026-08-29_measured-a-view-host.md` — must finish first. All four carry the same date, so
"the most recently touched plan is active" would otherwise pick the wrong file after a context reset.

**Status: not started. Blocked on A.**

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md`'s prerequisite **P2** —
*"There is no audio→UI data path"*, open since 2026-08-25 and never grilled — plus the 2026-08-29
grilling session recorded below. P2 gates two of the waveform display's three views and nothing else
in the plugin. This plan closes it.

**Why this plan ships nothing visible, and why that was chosen deliberately.** Every plan in this
project so far has moved something on screen; this one lands a tested primitive with no consumer. The
argument that won: this is the only place in the set where genuinely hard correctness lives — lock-free,
cross-thread, and wrong in ways that produce *plausible* pictures rather than crashes. "The scope looks
wrong" is a terrible place to discover a lock-free bug, because every layer between the bug and the
symptom is also new. Isolating it means a failure here is unambiguous. *Rejected:* folding B into C so
the tap is proven by its first consumer instead of by tests — a three-plan set, and legitimate, but it
gives the hardest piece the weakest verification.

---

## The twelve decisions this set rests on

Settled by grilling on 2026-08-29. Recorded here because this is the plan most of them bite, and
because they exist nowhere else. Decisions 1–5 and 10 are this plan's; the rest are C's and D's and are
repeated in those files.

1. **This is a general, reusable tap, not a bespoke path for this block.** *Why, in the developer's
   words:* "there will be more analyzers in this plugin so this option prepares for that." It is also
   not speculative generalisation: **W3's own load-bearing justification names the second consumer** —
   the spectrum exists to be compared "to a similar scope later in the effects chain", an argument that
   only pays off if a second instance exists. §16's eight lanes make it eight instances of the waveform
   tap alone. *Rejected:* a bespoke class shaped exactly for these two views (smallest possible thing,
   no speculative API) and the middle path of building it bespoke but filing it in `Core/` under a
   general name (declined explicitly: it produces a class whose name promises more than it delivers,
   which is the same drift the design record complains about in `PresetSerializer`'s doc).

2. **Raw samples cross the boundary; every transform happens on the reader's thread.** A primitive
   carrying samples serves any consumer; one carrying FFT bins serves only consumers wanting that exact
   size, window and averaging — so the moment a second analyzer wants a different transform, it becomes
   two primitives. It is also the idiom the vendored JUCE uses in its own analyser examples.
   *Rejected:* the audio thread running the FFT and publishing magnitude frames (it would allow a true
   continuous average where every sample contributes exactly once, which a polled reader cannot reach —
   declined because this is a visual instrument, not a certified measurement), and a hybrid with a
   separate bin-publishing tap for the spectrum (pays the two-taps cost on day one, for one block).
   **Ruled out regardless:** an FFT on the audio thread is an O(n log n) burst added to `readSample()`,
   already the hot loop at 512 partials × up to 32 voices.

3. **A non-draining circular history buffer, not a queue.** `juce::AbstractFifo` is documented as
   "single-reader, single-writer" with consume semantics, and decision 2 makes the scope and the
   spectrum **two independent readers of the same tap** — whichever polled first would destroy the
   other's data, forcing one FIFO per view and smuggling in the two-taps cost decision 2 rejected. A
   scope is by nature a window onto recent history, not a work queue; nothing here needs every sample
   delivered exactly once, which is the only property a queue exists to provide.

4. **Tearing is handled by the write position doubling as a sequence counter.** The reader notes the
   write position, copies backwards, re-reads it, and retries if the writer advanced far enough to have
   overwritten what it just took. This costs nothing extra on the write side — the atomic store has to
   exist anyway — and is correct by construction rather than by arithmetic that a higher sample rate or
   a stalled message thread could invalidate. *Rejected:* sizing the buffer so lapping cannot happen
   (correct today by a calculation nothing enforces) and simply accepting torn frames.

5. **The engine owns its tap, reached by a typed accessor.** `OvertoneEngine` holds it;
   `PluginEditor` reaches it through the processor and hands the reference down. *Rejected:* a named
   tap registry mirroring `ParameterRegistry` and `DomainStateRegistry` — those exist because their
   contents are genuinely dynamic in count (512 harmonics, addressed by index from config tables),
   whereas taps sit at a small number of fixed, architecturally significant points that a consumer
   already has a typed path to. A registry would buy an id you can typo and a `resolve()` that can
   fail at runtime, to solve a lookup problem that does not exist. **The counter-argument, recorded
   because it may return:** if §4.3's post-V1 "analyzer effects" become *user-placeable*, the set of
   tap points becomes dynamic and a registry is what that wants.

6. **The oscilloscope's trigger is signal-derived, with hysteresis** — see plan C.
7. **The trace's time base is user-selected from the menu** — see plan C. **This decision sizes the
   ring buffer**, so it lands here too: capacity is the largest offered window plus trigger-search
   headroom.
8. **View switching lives in the menu, and the block draws its current view's name** — see plan C.
9. **The spectrum smooths asymmetrically: fast attack, slow decay** — see plan D.

10. **The ring stores N channels; analyzers average them to mono.** Storage is cheap to generalise;
    semantics are not, so this plan generalises only the storage. *The developer's framing:* "the
    analyzers accept N channels as input, but show the result as a mono summed signal… maybe that will
    need to change in the future. let's see when we get there given this implementation will deal with
    purely mono signals." An **average**, not a raw sum, so the level does not jump with channel count.
    **Caveat that must be stated in the header rather than discovered:** a mono average cancels
    out-of-phase stereo content, so a future stereo tap can show a null that is not audible as one.
    *Rejected:* a mono-only ring (honest for its only producer, and §5's stereo/mono architecture is
    still OPEN — but W3's named second consumer sits past the mixer, where everything is stereo).
    *Also rejected:* deciding now what channel a trigger fires on or what a spectrum analyses, which
    have no consumer and would be guesses.

11. **Each component does one thing; a host switches between them** — see plan A.
12. **Four plans, in the order A → B → C → D.**

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Core/Analysis/AudioTap.h` / `.cpp` | The primitive: an N-channel non-draining ring with a lock-free single-writer push and a validity-checked read. No JUCE component, no config, no UI. |
| `src/Tests/UnitTests/AudioTapTests.cpp` | Wraparound, validity rejection, channel averaging, capacity sizing. |
| `docs/human-documentation/src/Core/Analysis/AudioTap.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Core/Analysis/_module.md` | The new folder's module doc. |

**Modified:**

| File | What |
|---|---|
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Owns an `AudioTap`; sizes it in `prepareToPlay()`; pushes one block at the end of `processBlock()`; exposes a const accessor. |
| `src/Core/Util/Constants.h` | The tap's capacity policy — the longest window the views may ask for, plus trigger headroom. |
| `docs/structure.md` | The new `Core/Analysis/` folder. |
| `docs/lessons.md` | Via `scripts/manage_lessons.py`, for whatever the lock-free work turns up. |
| `docs/glossary.md` | "Tap" as project vocabulary. |
| `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` | The engine gains an output tap. |

---

## Chapter 1 — The primitive

The class is deliberately small and knows nothing about waveforms, spectra, triggers or JUCE
components. It is a ring of `float`, a channel count, a capacity, and one atomic write position.

### The interface

```cpp
class AudioTap
{
public:
    /** Sizes the ring. Message thread / prepareToPlay only -- it allocates. */
    void prepare(int numChannels, int capacityPerChannel, double sampleRate);

    /** Audio thread only. Allocation-free, lock-free, wait-free. */
    void push(const float* const* channelData, int numChannels, int numSamples) noexcept;

    /** Any thread. Copies the most recent `numSamples`, averaged across channels, into `destination`.
        Returns false if the writer lapped the reader mid-copy -- the caller keeps its previous frame
        rather than drawing a torn one. */
    [[nodiscard]] bool readLatestMono(float* destination, int numSamples) const noexcept;

    [[nodiscard]] double getSampleRate() const noexcept;
    [[nodiscard]] int getCapacityPerChannel() const noexcept;
};
```

Notes that belong in the header as contract, not here:

- **`push()` is the only writer and there may be exactly one.** Single-producer is an invariant, not a
  guess: the ring has one write position and no reservation protocol.
- **`readLatestMono()` returning false is normal, not an error.** It means "try again next tick".
- **The sample rate is published too**, as its own atomic, because both views need it — the scope to
  turn a millisecond window into a sample count, the spectrum to place bins on an Hz axis. It is set in
  `prepare()` and read on the message thread; it is not part of the torn-read protocol because it
  changes only when audio is stopped.
- **Reading before any audio has run yields silence, not garbage.** The ring is zero-filled by
  `prepare()`, so a view that draws before the first `processBlock()` draws a flat line — which is
  correct and needs no "has data yet" flag.

### The validity check, stated precisely

The reader:

1. Reads the write position `w0` (acquire).
2. Copies `numSamples` backwards from `w0`, averaging channels as it goes.
3. Reads the write position `w1` (acquire).
4. Succeeds if `w1 - w0 <= capacity - numSamples`; otherwise the writer has advanced far enough that
   part of what was copied has been overwritten, and the copy is discarded.

The writer stores the new position with release ordering *after* writing the samples, so a reader that
observes a position has necessarily observed the samples before it.

### Steps

- [ ] Create `src/Core/Analysis/` with `AudioTap.h` / `.cpp`.
- [ ] Implement `prepare()`, `push()`, `readLatestMono()` and the two getters.
- [ ] Write the contract into the header per the comment convention — threading on every method,
      the single-producer invariant, the false-is-normal return, the mono-average phase caveat from
      decision 10, and the deliberately-not-handled list (no resampling, no channel selection, no
      timestamps, no "how much is new since last read").
- [ ] Commit, scoped to the primitive.

---

## Chapter 2 — The tests

This chapter is why the plan exists separately. Everything here runs headless with no audio device, no
editor and no timer, driving `push()` from the test thread as a stand-in for the audio thread.

- [ ] **Round trip.** Push a known ramp, read it back, assert the last N samples match.
- [ ] **Wraparound.** Push more than capacity in several calls; assert the read still returns the most
      recent N in the right order, including a read that straddles the wrap point.
- [ ] **Short reads and full-capacity reads** both behave; a read longer than capacity is rejected.
- [ ] **Channel averaging.** Prepare 2 channels, push different content to each, assert the read is
      their mean — and assert that pushing the *same* content to both returns it unchanged, which is
      the property that makes today's mono producer indistinguishable from a summing one.
- [ ] **Validity rejection.** Drive the interleaving by hand — read a position, push enough to lap it,
      then complete the read — and assert `readLatestMono()` returns false. This is the one test that
      pins decision 4, and without it the retry path is never exercised.
- [ ] **Allocation.** Use the existing `AllocationCounter` to assert `push()` allocates nothing, the
      way `OvertoneEngineAllocationTests` already does for the engine.
- [ ] `python scripts/run_unit_tests.py --filter AudioTap` passes.
- [ ] Commit.

---

## Chapter 3 — Wiring it into the engine

The tap belongs to `OvertoneEngine` because the engine is the producer, and the accessor is typed all
the way down (decision 5). Two details matter more than they look:

**The push is block-granular, not per-sample.** One copy after the sample loop instead of ~48,000
atomic stores per second. `processBlock()`'s existing loop already writes each `output` into every
channel of `buffer`, so the block's content is finished by the time the loop ends.

**It pushes the samples the engine itself wrote, not "whatever is in the buffer".** Today those are the
same thing, because the generator *is* the plugin's output. They stop being the same thing the moment
the mixer matrix exists, and a tap that reads the processor's buffer would silently start measuring
something else. Pushing from inside `OvertoneEngine::processBlock()`, from the region the engine just
filled, keeps "this is the generator's output" true by construction rather than by coincidence.

**The tap point is after the output module.** `readSample()` applies mute, output volume and polarity
to the summed voices before returning (`OvertoneEngine.cpp:487-497`), so the tap sees exactly what W3
specifies — the generator's summed output — with no extra summing needed.

### Steps

- [ ] Add an `AudioTap` member to `OvertoneEngine`, and a `const AudioTap& getOutputTap() const`.
- [ ] Call `tap.prepare()` from `OvertoneEngine::prepareToPlay()`, sized from the constant added in
      Chapter 4 and the incoming sample rate.
- [ ] Push once at the end of `processBlock()`.
- [ ] Assert in a unit test that a rendered block reaches the tap — the first end-to-end proof, still
      with no UI involved.
- [ ] `python scripts/run_null_tests.py` — **the three fixtures must be bit-identical.** The tap only
      reads; if a baseline moves, something in the push path is writing to the buffer.
- [ ] Commit.

---

## Chapter 4 — Capacity, and the constant that sizes it

Capacity is decided by decision 7: the largest time window the views may offer, plus headroom for the
trigger search to look further back than it draws. It is expressed in **milliseconds** in
`Constants.h`, not in samples, because the sample count depends on the host's rate and the constant
must not silently mean a different duration at 96 kHz.

The number needs choosing once, with the arithmetic written down: the longest window plan C offers,
plus enough extra for the trigger to find a crossing before the window starts, at the highest sample
rate worth supporting. Round up generously — the ring is `channels × capacity × 4` bytes, which is
kilobytes, not megabytes, and being tight here buys nothing.

### Steps

- [ ] Add the capacity constant to `Constants.h` with its arithmetic in the comment.
- [ ] Make `prepare()` convert milliseconds to samples at the actual rate.
- [ ] Add a test asserting capacity scales with sample rate rather than being fixed in samples.
- [ ] Commit.

---

## Chapter 5 — Documentation

- [ ] `docs/structure.md` — `Core/Analysis/`.
- [ ] `docs/glossary.md` — **tap**: a fixed point in the signal path that publishes recent audio for
      display, non-draining and readable by several analyzers at once. Distinguish it from a FIFO.
- [ ] `docs/lessons.md` via `scripts/manage_lessons.py` — the `AbstractFifo` trap is a strong
      candidate: the obvious JUCE answer is single-reader with consume semantics, which is wrong for
      any tap with more than one view reading it, and nothing about the name says so.
- [ ] `AudioTap.md` and `Core/Analysis/_module.md`, carrying decisions 1–5 and 10 with their rejected
      alternatives.
- [ ] `OvertoneEngine.md` — the engine now publishes its output.
- [ ] `docs/plans/2026-08-25_overtone-generator-design.md` — **P2 is resolved.** Update its entry the
      way P1's was: what landed, what it unblocks, and what it deliberately did not do.
- [ ] `python scripts/check_doc_links.py` and `python scripts/check_comments.py --details`.
- [ ] Commit.

---

## Known issues

*Appended to as work proceeds. First input to plan C.*

- **The tap point survives only as long as the generator is the output.** Today `readSample()`'s
  return is both "the generator's output" and "the plugin's output". Once the mixer matrix exists they
  diverge, and whether this tap stays where it is or moves is a question for whoever builds the matrix.
- **Nothing enforces the single-producer invariant.** A second caller of `push()` would corrupt the
  ring with no assertion and no test catching it. An `AllocationCounter`-style debug guard is possible;
  it was not built because there is exactly one producer and inventing a guard for a hypothesis is how
  the API grows past what it does.
