# AllocationCounter

## Related docs
- Module doc: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md).
- Its first and only subject: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- The target it lives in: [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md).
- [`docs/conventions.md`](docs/conventions.md) — the real-time-claim convention this file implements.

## Role
A scoped heap-allocation counter, plus the global `operator new`/`delete` replacement that feeds it. It exists so a unit test can assert that a real-time path allocates nothing.

## Design reasoning

**The measurement is a count, not a duration — and that is the decision this file exists to encode.** Ruled 2026-08-19. `Addictive_Tests` builds **Debug**, so any wall-clock figure it produced would describe unoptimised code and would not be comparable to anything a user experiences; quoting one in a doc would be quoting fiction. Three properties follow from counting instead:
- It is **build-independent** — Debug and Release allocate the same number of times.
- It is **exactly the claim being made**. "`noteOn()` is real-time safe" means "it does not allocate", not "it is fast enough on this machine today".
- It is a **permanent regression guard**. A timing threshold tuned on one machine is a false failure waiting to happen (`MenuListScaleTests` already ran into that and settled on logging numbers rather than asserting them). A zero-allocation assertion never needs retuning: the day someone reintroduces a `juce::String` build into the note-on path, it fails.

**Rejected: measuring time.** It was the obvious first instinct and lost on all three counts above. **Rejected: asserting on a proxy** the harness could already see, which was the fallback if the `operator new` replacement proved troublesome — it did not, so the direct measurement stands.

**Global `operator new` replacement is why this lives in `src/Tests/` rather than anywhere else.** Replacement is image-wide at link time; there is no way to scope it to one class. `CMakeLists.txt` excludes `src/Tests/` from the `Addictive` target's source glob, so these definitions reach `Addictive_Tests` and **cannot** be compiled into the shipping VST3 or Standalone binary. That exclusion is load-bearing, not incidental — it is the only thing separating a test harness from a production allocator.

**Image-wide is also the point.** Because the replacement covers the whole binary, allocations inside JUCE and inside the plugin's own shared code are counted too. That is what makes the measurement honest: the defect it was built to catch was inside `juce::String`, not in any line of code written in this project.

**All six unaligned forms are replaced together.** Replacing only the scalar `new`/`delete` pair would let MSVC pair a replaced `new` with a non-replaced `delete` — notably the **sized** `delete`, which the compiler emits in preference to the unsized one wherever it knows the type's size, and the **array** forms, which are separate operators rather than wrappers around the scalar ones.

**The over-aligned forms are replaced too, MSVC-only.** A type with an `alignas` — `juce::dsp::SIMDRegister`, for one — routes through `operator new(size_t, align_val_t)`, which the default implementation services with `_aligned_malloc` **without** calling the scalar `operator new`. Left unreplaced, such an allocation would slip past the guard and let a test claim zero allocations while one happened — a false pass, which is the one failure mode a regression guard must not have. `_aligned_malloc`/`_aligned_free` are MSVC's spelling of that pair, so the block is guarded; on any other toolchain those operators keep their defaults and over-aligned allocations go uncounted. A documented blind spot rather than a bug, and this project builds MSVC-only.

**The counter is process-wide, not thread-local.** A `thread_local` counter would be more precise, but reading one from inside `operator new` on MSVC risks touching TLS during early startup, and this cannot be compile-checked cheaply here. The accepted cost: another thread allocating during a measured scope is counted too. Nothing in the unit suite opens an audio device or starts a timer, so in practice the calling thread is the only allocator — and the asymmetry is favourable, because a stray count can only ever cause a **false failure**, never a false pass.

**`enabled` and `count` are constant-initialised `inline` atomics.** `std::atomic`'s converting constructor is `constexpr`, so both are initialised before any dynamic initialisation runs. That matters more than it looks: `operator new` is called during static init and by the CRT itself, so a counter that needed dynamic initialisation would be read before it existed.

**`ScopedCounter` zeroes on construction rather than on destruction**, so each scope measures only itself and counters do not accumulate across tests. They do not nest meaningfully — an inner one resets the outer one's total — which is documented at the declaration rather than defended against, since one at a time is the only sensible use.

**The scope must exclude the assertion.** `juce::UnitTest`'s `expect`/`expectEquals` build `juce::String`s for their failure messages, so asserting inside a live counter's scope counts the assertion. The usage pattern is therefore: read `getCount()` into a local **inside** the scope, assert on that local **outside** it.

## History & evolution

**Created 2026-08-19**, as the verification half of Plan A's first chapter — the fix that stopped `OvertoneEngine::noteOn()` building 1024 `juce::String` parameter IDs per note-on on the audio thread. It is the fourth harness file in this folder, joining `Main`, `ScreenshotTestRunner` and `NullTestRunner`.

**It answers a question none of the other three systems can.** Null tests prove the audio is unchanged; they are completely blind to *how* it was produced, so the string-building defect passed every null test for its entire lifetime. Screenshot tests and pluginval are equally blind to it. Real-time safety is a property of the *execution*, not of the output, and this is the first instrument in the project that can observe it at all.

**The self-check case was added at the same time and is not decoration.** If the `operator new` replacement ever fails to take effect — a linker resolving to the CRT's definition, or the file being dropped from the target — every count silently becomes zero and every allocation assertion passes while measuring nothing. `OvertoneEngineAllocationTests` therefore also asserts that the counter still *sees* an allocation it is supposed to catch, building the same `juce::String` the old `noteOn()` did. A broken guard fails loudly instead of turning into false confidence.

## Open questions / friction with Plugin-vision

- **Only `noteOn()` is asserted so far.** `OvertoneEngine`'s class comment makes real-time claims for `processBlock()` and `readSample()` too, and neither has an allocation test. They were not violating the claim, which is why they were not covered first — but the harness now exists and covering them is cheap.
- **No test currently proves the harness stays out of the shipping binary.** The `src/Tests/` exclusion in `CMakeLists.txt` is the whole guarantee, and nothing would fail if it were removed — the plugin would just quietly ship a `malloc`-backed allocator. A grep-level check would be enough.
- **Whether the AHDSR gets allocation coverage from the start** is the obvious next question, since it is the next substantial audio-thread code and the folder's proposed first TDD target.

## Reference

**`namespace AllocationCounting`**
- `inline std::atomic<bool> enabled` — whether the replaced `operator new` is currently counting. Constant-initialised. Set through `ScopedCounter`, never by hand.
- `inline std::atomic<int> count` — allocations seen since the active `ScopedCounter` was constructed.
- `class ScopedCounter` — RAII guard. Constructor zeroes `count` and sets `enabled`; destructor clears `enabled`. Non-copyable, because a copy's destructor would switch counting off while the original is still live.
  - `int getCount() const` — allocations counted so far. Does not itself allocate.

**File-local** *(`AllocationCounter.cpp`)*
- `static void* countedAllocate(std::size_t)` — counts, then `std::malloc`. Requests one byte for a zero-sized request, since `malloc` may return `nullptr` there and `operator new` must not. Throws `std::bad_alloc` on failure.
- `static void* countedAlignedAllocate(std::size_t, std::align_val_t)` — the same for `_aligned_malloc`. Separate because an over-aligned block must be released through `_aligned_free`, so the two families cannot share an allocator. MSVC-only.

**Replaced globals** — `operator new`, `operator new[]`, `operator delete`, `operator delete[]`, sized `operator delete`, sized `operator delete[]`; and MSVC-only, the six `std::align_val_t` counterparts.

## Source files

**Documents this file:**
- [`src/Tests/AllocationCounter.h`](src/Tests/AllocationCounter.h)
- [`src/Tests/AllocationCounter.cpp`](src/Tests/AllocationCounter.cpp)

**Related — source for files this doc refers to:**
- [`src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp`](src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`CMakeLists.txt`](CMakeLists.txt)
