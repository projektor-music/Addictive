# Measured views, plan B — the audio→UI tap

**Status: FINISHED 2026-08-29.** All five chapters done and committed. This is plan **B of four**,
written in one session on 2026-08-29 and meant to run in order: **A → B → C → D**. Plans A and B are
finished; **C is now the active plan** — remove its ⛔ banner before starting it. All four carry the
same date, so "the most recently touched plan is active" would otherwise pick the wrong file after a
context reset.

**What landed.** `src/Core/Analysis/AudioTap.h`/`.cpp` — an N-channel non-draining ring with a
lock-free single-producer `push()` and a validity-checked `readLatestMono()`. `OvertoneEngine` owns
one and publishes it through a `const` accessor. `Constants.h` holds the capacity ceiling and its
arithmetic. **P2 is resolved**, and its entry in the design record says what it unblocks and what it
deliberately did not do.

**Verification.** Seventeen unit-test cases across two files, all passing, plus the full suite. All
three null fixtures bit-identical at RMS 0.000000 — the tap only reads. The existing `processBlock()`
allocation guard still passes, so the push adds no heap traffic to the audio path.
`check_doc_links.py` and `check_comments.py` both at 0.

**Three deviations from this document, all recorded in the chapters below.**
1. **`prepare()` allocates once and never resizes** — a decision this plan did not contain, settled
   with the developer during Chapter 1. Its tearing protocol covers `push()` against a read and says
   nothing about `prepare()` against one, which is a real hole. The consequence is that capacity is a
   **ceiling** rather than a per-session count, which then rewrote two of Chapter 4's three steps.
2. **`AudioTap::isReadStillValid()` was added** so decision 4 could be tested at all. Chapter 2 asked
   for the interleaving to be "driven by hand"; that is not reachable, since the check happens inside
   one call.
3. **Chapter 4's capacity constant landed in Chapter 3's commit**, because allocate-once means
   `prepare()` cannot be called without the final number.

**Also updated beyond this plan's file list:** `docs/human-documentation/src/Core/Util/Constants.md`,
which the new constant family made stale, and `docs/human-documentation/src/Core/_module.md`'s
Reference list.
**Drift against the codebase:** none found. `OvertoneEngine::processBlock()` and `readSample()` are
where this plan says they are, `Constants.h` is unchanged, and `AllocationCounter` exists for
Chapter 2's allocation test.

**One design question this plan did not settle, answered by the developer on 2026-08-29.**
`prepare()` allocates, and a view's timer can be inside `readLatestMono()` while the host calls
`prepareToPlay` off the message thread — a resizing `std::vector` would free the memory being read.
The plan's torn-read protocol covers `push()` versus read and says nothing about this. **Chosen:
allocate once and never reallocate.** A later `prepare()` republishes the sample rate and returns;
capacity and channel count are honoured on the first call only, and asserted unchanged afterwards.
*Rejected:* reallocating and documenting that a reader must not overlap `prepare()` (unenforceable —
the view's timer cannot honour it), and a grow-only ring that publishes a new buffer through an
atomic pointer while keeping retired ones alive (safe and rate-scaling, but real machinery that
deliberately never frees).

**Consequence for Chapter 4, which must be reconciled there:** capacity is now fixed in samples once
set, so the caller must size it for the **highest sample rate worth supporting** rather than for the
incoming one. Chapter 4's checkbox "add a test asserting capacity scales with sample rate rather
than being fixed in samples" no longer describes what the class does. The *intent* behind it still
holds — the window must be at least the authored duration at every rate — and that is what the test
should assert instead.

**Deviation from Chapter 1's stated interface:** `prepare()` keeps `capacityPerChannel` as an
explicit parameter in samples rather than converting milliseconds itself. The milliseconds policy is
Chapter 4's constant, and keeping it out of the primitive is what lets the tap be reused by an
analyzer that wants a different window. `getNumChannels()` was added alongside the two getters the
plan names.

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

- [x] Create `src/Core/Analysis/` with `AudioTap.h` / `.cpp`.
- [x] Implement `prepare()`, `push()`, `readLatestMono()` and the two getters — plus
      `getNumChannels()`, and with the allocate-once behaviour recorded in Status.
- [x] Write the contract into the header per the comment convention — threading on every method,
      the single-producer invariant, the false-is-normal return, the mono-average phase caveat from
      decision 10, and the deliberately-not-handled list (no resampling, no channel selection, no
      timestamps, no "how much is new since last read").
- [x] Commit, scoped to the primitive.

**Two implementation notes worth carrying into Chapter 2, because they are what its tests must pin:**
- A block longer than the ring keeps only its most recent `capacity` samples, while the write
  position still advances by the full length. Otherwise the wrap arithmetic would write past the
  ring's end.
- A window longer than what has been pushed so far returns silence at the **start** of the
  destination, since that is where the requested window's oldest end sits. This is handled
  explicitly rather than by letting the 64-bit counter underflow, which lands on ring slots holding
  unrelated samples — a real bug that was written and caught before it shipped.

---

## Chapter 2 — The tests

This chapter is why the plan exists separately. Everything here runs headless with no audio device, no
editor and no timer, driving `push()` from the test thread as a stand-in for the audio thread.

- [x] **Round trip.** Push a known ramp, read it back, assert the last N samples match.
- [x] **Wraparound.** Push more than capacity in several calls; assert the read still returns the most
      recent N in the right order, including a read that straddles the wrap point.
- [x] **Short reads and full-capacity reads** both behave; a read longer than capacity is rejected.
      Also: a zero-length read, a null destination, and a read before `prepare()` are all refused —
      and a refused read must leave the destination untouched, since a caller keeping its previous
      frame would otherwise have that frame silently wiped.
- [x] **Channel averaging.** Prepare 2 channels, push different content to each, assert the read is
      their mean — and assert that pushing the *same* content to both returns it unchanged, which is
      the property that makes today's mono producer indistinguishable from a summing one.
      Plus: a one-channel push into a two-channel ring is duplicated rather than diluted.
- [x] **Validity rejection.** **Done differently from what this step describes, and it could not be
      done as written.** The interleaving cannot be driven by hand: the check happens inside a single
      `readLatestMono()` call, so no single-threaded test can put a push in the middle of a read, and
      a threaded one could only hit the exact boundary by luck. Decision 4 is pinned instead through
      a new **`AudioTap::isReadStillValid(before, after, capacity, numSamples)`**, a static the read
      path now ends on — the boundary and one past it, at both partial and full capacity. A threaded
      case then covers the path that rule sits in, asserting the property a broken protocol violates:
      **every frame reported as coherent IS coherent**, checked by pushing a ramp and requiring
      accepted windows to be consecutive. It does exercise the reject branch in practice — 10
      rejections in 2000 attempts on this machine — but nothing asserts a ratio, because that is
      timing this test does not control.
- [x] **Allocation.** Use the existing `AllocationCounter` to assert `push()` allocates nothing, the
      way `OvertoneEngineAllocationTests` already does for the engine. `readLatestMono()` is held to
      zero too, and the counting harness gets a **local** self-check: `--filter AudioTap` runs this
      suite alone, and a global `operator new` replacement that had stopped taking effect would
      otherwise turn both counts into a silent pass.
- [x] `python scripts/run_unit_tests.py --filter AudioTap` passes. The full suite passes too.
- [x] Commit.

**What these tests deliberately do not cover**, so Chapter 3 does not assume they do: nothing here
pushes from a real audio thread, nothing exercises `prepare()` racing a reader (the allocate-once
decision removes that race by construction rather than by a test), and nothing checks the capacity
policy — that is the engine's, and it lands in Chapter 4.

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

- [x] Add an `AudioTap` member to `OvertoneEngine`, and a `const AudioTap& getOutputTap() const`.
- [x] Call `tap.prepare()` from `OvertoneEngine::prepareToPlay()`, sized from the constant added in
      Chapter 4 and the incoming sample rate. **The capacity is NOT derived from the incoming rate** —
      allocate-once makes it a ceiling at the highest supported rate, so a session that later switches
      rate is already covered. **One channel**, not the buffer's count: the engine is mono by
      construction and duplicates one value across every channel.
- [x] Push once at the end of `processBlock()`, from the buffer this engine just filled.
- [x] Assert in a unit test that a rendered block reaches the tap — the first end-to-end proof, still
      with no UI involved. Landed as its own file, `src/Tests/UnitTests/OvertoneEngineTapTests.cpp`,
      rather than inside `AudioTapTests` (which is a `Core` suite that should not need
      `PluginProcessor`) or `OvertoneEngineVoiceTests` (narrowly about voice lifetime). Five cases:
      the tap's published shape and rate, silence before any block, a block arriving unchanged,
      **one push per block** (a double push draws the same audio at twice the speed — a failure a
      picture cannot report), and the allocate-once rule under a second `prepareToPlay()`.
- [x] `python scripts/run_null_tests.py` — **the three fixtures must be bit-identical.** The tap only
      reads; if a baseline moves, something in the push path is writing to the buffer.
      **All three at RMS 0.000000.** The existing `processBlock()` allocation guard also still
      passes, so the push adds no heap traffic to the audio path.
- [x] Commit.

**Why the test file compares against the rendered buffer rather than an expected waveform:** what the
engine should sound like is the null tests' question. Comparing sample-for-sample against what the
buffer actually received keeps this file about the wire, and immune to any legitimate change in the
sound. It renders **non-silent** on purpose — every assertion in it would otherwise pass over a tap
that is never pushed to at all.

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

> **This chapter was partly overtaken by the allocate-once decision recorded in Status, and two of
> its three steps no longer describe the design.** Capacity is a fixed ceiling rather than a
> per-session count, so `prepare()` converts nothing and capacity does not scale with the rate. The
> *intent* behind the original wording survives and is what the remaining test asserts: the ring must
> hold at least the authored duration **at every rate a host may use**, which a sample count authored
> by hand would silently stop doing.

### Steps

- [x] Add the capacity constant to `Constants.h` with its arithmetic in the comment. **Done in
      Chapter 3**, which could not call `prepare()` without it. Three authored numbers and one
      derived: a 50 ms longest window (one cycle of a 20 Hz fundamental, past which a trace stops
      reading as a waveform), 50 ms of trigger headroom (the search walks backwards for a crossing,
      worst case one whole period), at a 192 kHz ceiling. A host running faster still works — the
      ring simply holds proportionally less time, degrading the longest window rather than breaking.
- [ ] ~~Make `prepare()` convert milliseconds to samples at the actual rate.~~ **Superseded.** The
      milliseconds policy stays out of the primitive, which is what lets a later analyzer ask for a
      different window against the same tap.
- [x] ~~Add a test asserting capacity scales with sample rate rather than being fixed in samples.~~
      **Replaced by three guards**, one compile-time and two runtime:
      - A **`static_assert` in `Constants.h`** — the primary one, because the value is compile-time.
        It fails the build if the capacity ever stops covering its own window plus trigger headroom,
        whether the int cast truncated a fractional sample away or someone replaced the derived
        expression with a literal. A stale ceiling should not reach a running plugin at all: its only
        symptom there is a longest window that quietly draws short, which reads as a design choice.
        Note it is strict — a fractional total duration will fail the build rather than round down,
        which is the "round up generously" instruction made mechanical.
      - **The held duration at 44.1k / 48k / 88.2k / 96k / 192k**, driven by re-preparing ONE engine
        across all five rather than one engine per rate. That is the shape the guarantee actually has
        to survive: a session that starts at 44.1 kHz and later switches to 192 kHz relies on the
        first allocation having been sized for the ceiling rather than for 44.1.
      - **The ceiling is accurate, not merely sufficient** — within one sample of the authored
        duration, so the three numbers still describe the ring a future reader will trust.
- [x] Commit.

**A coupling plan C must honour, stated here because this is where the number lives:**
`analysisMaxWindowMilliseconds` is a **shared ceiling, not a menu**. The millisecond options plan C
offers belong on that view's own config and must stay at or under it. Raising an option past it
silently shortens the trigger's search rather than failing.

---

## Chapter 5 — Documentation

- [x] `docs/structure.md` — `Core/Analysis/`, plus the two new test files.
- [x] `docs/glossary.md` — **tap**: a fixed point in the signal path that publishes recent audio for
      display, non-draining and readable by several analyzers at once. Distinguish it from a FIFO.
- [x] `docs/lessons.md` via `scripts/manage_lessons.py` — **two entries**. The `AbstractFifo` trap as
      planned, and the one this plan actually discovered: **a lock-free ring's `prepare()` is a second
      race the obvious protocol misses**, because every reference implementation shows the write-position
      sequence counter and none of them mentions that the allocation itself races a reader.
- [x] `AudioTap.md` and `Core/Analysis/_module.md`, carrying decisions 1–5 and 10 with their rejected
      alternatives.
- [x] `OvertoneEngine.md` — the engine now publishes its output.
- [x] **Not in this list, but required by the mirroring rule:** `Core/Util/Constants.md`, which the new
      constant family made stale, and `Core/_module.md`'s Reference list, which had no `Analysis/` entry.
- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — **P2 is resolved.** Update its entry the
      way P1's was: what landed, what it unblocks, and what it deliberately did not do.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py --details`. Both 0.
- [x] Commit.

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
- **`analysisMaxWindowMilliseconds` is a coupling plan C must honour.** It is a shared ceiling, not a
  menu: C's millisecond options belong on that view's own config and must stay at or under 50 ms.
  Raising one past it silently shortens the trigger's backwards search rather than failing. Plan C's
  own Chapter 3 already says the two numbers must agree; this is which number it has to agree with.
- **The tap is mono, and plan C should not assume otherwise.** The engine prepares one channel because
  it is mono by construction. `readLatestMono()`'s averaging is exercised by tests but has no real
  multi-channel producer, so the first stereo tap is where that path is genuinely proven.
- **`readLatestMono()` is the only read.** A view wanting a single channel, or wanting to know how much
  is new since last time, needs a new method — both deliberately deferred to a real consumer.
- **Nothing has read the tap on a timer yet.** Plan C is the first thing to poll it from the message
  thread while audio runs, so it is also the first real test of the retry path in a running plugin
  rather than in a unit test.
