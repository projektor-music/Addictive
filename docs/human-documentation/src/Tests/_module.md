# Tests — module doc

## Related docs
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §15 "Null Testing System" — the only one of the four systems the vision doc specifies directly.
- [`docs/conventions.md`](docs/conventions.md) — the design-derived / bug-derived test convention this doc establishes.
- [`docs/lessons.md`](docs/lessons.md) — the build-system entries that shaped the wrapper scripts.
- Sibling module docs: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md), [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md), [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- Per-file docs: [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md), [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md), [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md), [`docs/human-documentation/src/Tests/AllocationCounter.md`](docs/human-documentation/src/Tests/AllocationCounter.md).

> **Scope note — this folder is documented differently on purpose.** The `*Tests.cpp` files under
> `UnitTests/` deliberately have **no per-file docs**. A design-reasoning document for a 28-line test that
> asserts one round-trip would be longer than the test and say less, and where a test file *is* the best
> statement of a component's contract, that reasoning belongs next to the component, not in a parallel file
> that decays the moment a `beginTest` name changes. So: this module doc carries the suite-level reasoning
> **and** a per-test catalogue, and the harness files get real docs. Decided 2026-07-25; the rule survived
> the arrival of a fourth harness file (`AllocationCounter`, 2026-08-19) unchanged.

## Role
Four independent automated testing systems and the shared harness that makes three of them agent-invokable.

## Design reasoning

### The four systems, and what each is *for*

| System | Answers | Lives in |
|---|---|---|
| **Unit tests** (JUCE `UnitTest`) | "does this logic still do what it did?" — isolated, non-UI | `UnitTests/*.cpp`, run via [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md) |
| **Null tests** | "does the plugin still render the same *audio*?" — headless, RMS-diffed against baseline WAVs | [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md) |
| **Screenshot tests** | "does the UI still *look* the same?" — headless component render, pixel-diffed against baseline PNGs | [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md) |
| **pluginval** | "is this a well-behaved VST3?" — third-party host-edge-case stress testing | `scripts/run_pluginval.py` + an external binary |

**The triage rule that follows from that table:** test at the lowest level that can actually observe the
thing. Pure logic with a stateable contract → a unit test. Anything whose output is *audio* → a null test,
because no assertion describes a waveform as well as the waveform does. Anything whose output is *pixels* →
a screenshot test, for the same reason. Host-interaction correctness → pluginval, because reproducing a
host's edge cases by hand is exactly the work not worth doing.

**Three of the four share one binary.** The unit, null, and screenshot systems are subcommands of a single
`Addictive_Tests.exe` rather than three targets — they all need the same headless JUCE bootstrapping, so
separate binaries would buy no isolation. pluginval stays separate because it is a third-party prebuilt tool
that validates the *shipped artifact*, not a test this project authors. See [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md).

**Every system emits raw text and interprets nothing.** Pass/fail, a percentage, an RMS figure, a path. That
output is meant to be handed to Claude for judgement by a Python wrapper — the pattern
`scripts/check_warnings.py` established for clang-tidy — with one deliberate departure retrofitted into
[`check_warnings.py`](docs/human-documentation/scripts/check_warnings.md) itself: **don't invoke Claude at all on a clean pass**, since these run per test
iteration where an unconditional call is felt far more than on an occasional lint pass.

> **⚠ That describes the design, not the current state.** The shared agent-integration layer was **never
> built**. All three test wrappers are **raw tier only** and say so in their own docstrings — they build,
> run, print, and exit with the tool's code. `docs/test-results/`, the report destination it was designed to
> write into, **does not exist**. Only `scripts/check_warnings.py` actually calls Claude, so it is
> simultaneously the pattern's origin and its only implementation. See
> [`docs/human-documentation/scripts/_module.md`](docs/human-documentation/scripts/_module.md).
>
> What *is* true today, and is what makes the systems agent-usable at all: **one output path for humans,
> CI and agents alike**, with no separate machine-readable mode, plus a copy-pasteable reproduce command on
> every failure.

**Debug for the three JUCE-side systems, Release for pluginval.** The first three test logic and rendering
correctness, so Debug is fine and iterates faster. pluginval validates the artifact that actually ships, so
it builds Release.

**A failing run prints its own reproduce command.** Both runners append `reproduce: Addictive_Tests … --details`
to any non-pass line, so the narrowest re-run is copy-pasteable instead of reconstructed from the docs.

**Baselines are approved, never auto-updated.** A changed render is a **failure** until a human looks at it
and runs `--approve`. A first-ever capture reports `NEW` and also fails. This is the whole safety property of
both regression systems: the alternative — silently rebaselining — would make them incapable of detecting
the thing they exist for.

### Design-derived vs bug-derived tests — the convention

**A test can encode two very different things**, and the distinction governs how much it is worth:

- A **design-derived test** states what the code is *specified* to do. It is written from the design, ideally
  before the implementation, so what it defends is a decision.
- A **bug-derived test** states what the code *did* once a defect was fixed. It is written from the
  implementation, after the fact.

**The problem with a suite made only of the second kind** is that it faithfully defends *everything* the
code currently does, including behaviours nobody chose — implementation accidents get the same protection as
intended design, and nothing signals which is which. In the developer's words: this behaviour "is often
derived from the code in the current workflow, not the design."

**The convention, therefore: design-derived tests lead; bug-derived tests complement.** Not "bug-derived
tests are bad" — they retain real regression value, and sometimes fixing a bug is precisely what forces a
contract to be stated at last (`BaseComponentLayoutRowTests` is the standing example: bug-shaped, and also
the best existing specification of `layoutRow()`). What changes is the *ordering* — a design-derived set
established early, with regression tests accreting on top, rather than a suite that is only ever the second
kind.

**TDD is opt-in, gated on one question: can the design be specified in advance?** It is explicitly **not** a
global default. Where a contract is stateable up front — an envelope's stages, a serializer round-trip, a
layout rule — write the tests first. Where it is not, do not pretend.

> **The systems are not equally amenable to this, and that is a property of what they test.** Interface
> design is iterative and driven by early visual feedback; changes to it are hard to foresee, so specifying a
> screenshot suite in advance is genuinely harder. **Expect screenshot tests to stay predominantly
> regression-shaped by nature, not by sloppiness.** Unit and null tests are the better TDD candidates.

**Future tests document how the design forms them** — a test's rationale should trace to the design
statement it verifies, not to the bug that prompted it.

## History & evolution

**All four systems were designed in one session and built over the following week** (the plan is archived at
`docs_old/plans/2026-07-04_testing-system.md`). Before that the project had no automated testing of any kind.

**The unit-test system landed first** (`a825db4`, 2026-07-05) with six test files written together to
establish baseline coverage (one of the six, `CordicTests`, was deleted with its subject at `2276614`). Then the harness: [`NullTestRunner`](docs/human-documentation/src/Tests/NullTestRunner.md) and [`ScreenshotTestRunner`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md) (2026-07-05), and
the wrapper scripts.

**A scope reduction taken deliberately during implementation:** screenshot testing was sketched as
idle/hover/select and shipped as **idle only**. The reason is a real architectural constraint rather than
time — components have no test-only setters for `hovering`/`pressed`, because config and component
implementation stay separated by design. Driving those states requires the console/command system, which
does not exist. Rather than punch a test-only hole in that separation, hover/select rendering waits. See
[`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md).

**A second deferral, for a different reason:** the null runner's `--all` matrix mode (every preset × every
settings file) was never built because its defaults and baseline-naming scheme were never pinned down.
Explicit test-case files were the real deliverable.

### Where the current suite came from

Provenance of the first 9 unit-test files, from their introducing commits (later additions are noted in the catalogue below rather than folded in here — this table describes the suite's origin, not its current census):

| Origin | Files | |
|---|---|---|
| **Initial coverage** — written together when the unit-test system was built (`a825db4`) | `ColorManagerTests`, `ConfigFactoryTests`, `PresetSerializerTests`, `StateColorConfigTests`, `UserSettingsManagerTests` | 5 |
| **Feature-accompanying** — written *with* the feature they test | `BaseComponentLayoutRowTests` (`78eebe6`, "Add `BaseComponent::layoutRow()`"), `GlobalScaleManagerTests` (`2daaa59`, "Add a global downscale step") | 2 |
| **Bug-derived** — written to verify a fix | `PanelComponentTests` (`78516e1`, "**Fix** PanelComponent's one-way child-visibility hide"), `TuningPanelComponentTests` (`dbd5f0a`, the scale-step dead-zone fix) | 2 |

**The suite splits by era.** The five surviving oldest were coverage-driven, written in one batch of six
with the system itself. **Everything written after 2026-07-06 is tied to a specific feature or fix** — and
`BaseComponentLayoutRowTests`, though born with its feature, was substantially **rewritten** at `62b413a`
for the compounding-transform reversal, so its current content is largely bug-shaped even though its origin
was not. This is why the suite reads as bug-derived despite only two files being bug-derived outright: the
trend describes the recent half accurately, and the older half is what does not fit it.

**None of the nine was written before its implementation.** That is the gap the convention above exists to
close.

## Open questions / friction with Plugin-vision

- **Only the null system is in the vision doc.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §15
  specifies null testing; the unit, screenshot, and pluginval systems came from `TODO.txt` and from this
  folder's own design session. Three of four testing systems therefore have no representation in the
  architectural vision.
- **The first TDD target is unchosen.** The **global AHDSR** is the obvious candidate: the next substantial
  new behaviour, and one whose contract is specifiable in advance. [`docs/plugin-vision.md`](docs/plugin-vision.md)
  §7/§6.1 already states that contract in enough detail to test against — five stages including Hold, with
  "global" identity and "per-voice" scope as separate axes. *(Proposed, not confirmed.)*
- **Existing tests are classified but not reconciled.** The catalogue above marks provenance; nothing has
  been rewritten, deliberately — bug-derived tests keep their regression value. The open question is whether
  the design-derived set gets written retroactively for the components that matter most, or only for new work.
- **Hover/select screenshot coverage is blocked** on the console/command system ([`docs/plugin-vision.md`](docs/plugin-vision.md) §14).
- **`--all` null-test matrix mode is unbuilt** — see [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md).
- **The agent-integration layer is designed and unbuilt** — see the boxed note above. Either build it, or
  stop describing these systems as agent-integrated. Three of the four checkers currently only *look* like
  the pattern they were modelled on.
- **`run_unit_tests.py` does not exist**, so the unit tests are the one system with no wrapper — runnable
  only by invoking `Addictive_Tests.exe unittest` directly. [`build_debug_tests.py`](docs/human-documentation/scripts/build_debug_tests.md)'s docstring already
  anticipates it.
- **The wrapper scripts are documented separately**, in [`docs/human-documentation/scripts/_module.md`](docs/human-documentation/scripts/_module.md)
  and its per-file docs — including the baseline-approval workflow, which spans the scripts and the runners
  and is described there in full.
- **pluginval has no source here.** It is documented in this doc rather than as a mirrored file, since it is
  an external binary plus a thin wrapper — the four systems are one subject and stay in one place.

## Reference

**Harness** (per-file docs linked):
- [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md) — subcommand dispatch, result formatting, exit codes.
- [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md) — headless UI rendering and pixel diffing.
- [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md) — headless audio rendering and RMS diffing.
- [`docs/human-documentation/src/Tests/AllocationCounter.md`](docs/human-documentation/src/Tests/AllocationCounter.md) — scoped heap-allocation counting, via a global `operator new`/`delete` replacement scoped to this target. Serves the unit suite rather than being a fourth system: it adds an instrument, not a question.

**Unit tests** — one line per file, no per-file docs by design. Provenance as classified above.
- `OvertoneEngineAllocationTests.cpp` (105) — holds [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md)`::noteOn()` to **zero heap allocations**, using [`AllocationCounter`](docs/human-documentation/src/Tests/AllocationCounter.md). **Design-derived**, and the first test in the suite to assert a *real-time* property rather than an output: null tests are blind to how a sample was produced, so the 1024-allocations-per-note-on defect it guards against passed every one of them for its whole lifetime. Carries a second case asserting the counter still catches an allocation it should, because a silently-disabled counter would make the first case pass while measuring nothing.
- `BaseComponentLayoutRowTests.cpp` (300 lines, 12 cases) — `layoutRow()`'s per-axis fixed/flex distribution, global-step scaling, and multi-fixed-sibling behaviour. **The de-facto specification of `layoutRow()`**; read it from [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- `ConfigFactoryTests.cpp` (374) — the typed map-per-config-type get/set surface, as **whole-object round-trips** since 2026-08-20: each family rebuilds its config from every getter, flips one field, and compares the whole object rather than the flipped field. The rebuild-reproduces-the-original assertion is what catches a field added to a config but not named here.
- `TuningPanelComponentTests.cpp` (134) — the wrapper's fixed-size row behaviour, including a real [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) integration case asserting [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) absorbs exactly the freed width.
- `RepeatedCycleTests.cpp` (267) — **organised by property, not by system** (the one such file): running a show/hide or open/close cycle again must leave identical state and accumulate no children, no rows and no allocations. Covers [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md), `MenuDropdownComponent` and `MenuListComponent`. Bug-derived: the one-way-hide fix of 2026-07-10 was exactly this failure, and every test that ran its cycle once passed straight through it. Verified by reinstating the pre-fix guard and watching four cycles go red.
- `ScreenshotTestRunnerTests.cpp` (166) — the screenshot harness's own image comparison **and key resolution**, driven through its now-public statics. **The suite's first test of test infrastructure**, and bug-derived twice over: `buildDiffOverlay()` read out of bounds on a size mismatch, and `--key`/`--approve` matched a bare key name and took the first hit. Resolution runs against synthetic name lists so the cases cannot be invalidated by a new entry; one case asserts the *real* suite has no duplicate key names, which is the regression guard. See [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md).
- `PanelComponentTests.cpp` (76) — child-visibility transitions, from the one-way-hide fix.
- `UserSettingsManagerTests.cpp` (74) — preference round-trip and missing-file defaults.
- `MenuListScaleTests.cpp` (96) — what a few hundred menu rows actually cost. **Logs numbers rather than asserting timings**, since a threshold tuned on one machine in a Debug build is a false failure waiting to happen; a green run means "still measurable", not "still fast". It is what established that the menu's limit is height, not speed.
- `MenuListNestingTests.cpp` (170) — submenu placement, the edge-flip rule, the folder toggle, and the close cascade. **Design-derived, and the only coverage this behaviour can have:** screenshots are idle-state and an open submenu needs a real component hierarchy, so no baseline can reach one.
- `MenuNodeTests.cpp` (70) — `MenuNode`'s leaf-vs-folder rule and `makeFlatMenu`. **Design-derived, and doing a second job:** `MenuNode` is header-only, so until the menu components consume it this test is the only thing that compiles the header at all.
- `PresetSerializerTests.cpp` (62) — packed and plain-text state round-trips.
- `GlobalScaleManagerTests.cpp` (52) — ladder snapping from editor size.
- `StateColorConfigTests.cpp` (42) — the base/hover/select colour-role triple.
- `ColorManagerTests.cpp` (28) — palette set/get round-trip.

**A tenth file used to sit at the bottom of that list.** `CordicTests.cpp` (33 lines) was the only consumer of `Cordic` anywhere in `src/`, and it was **the project's one red suite** — failing 14 of 64 assertions on `Cordic::cos()`'s wrong sign in quadrants II and IV. Both were deleted together at `2276614` (2026-08-08); see [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md).

**The episode is the strongest argument this folder has for the missing `run_unit_tests.py`.** The bug was *caught* by the suite and still went unnoticed for weeks, because unit tests are the one testing system with no wrapper script — `Addictive_Tests.exe unittest` has to be invoked by hand, so nobody was positioned to see the red. The suite worked; the plumbing around it did not. **With that suite gone the unit run is fully green**, which is worth more than the count suggests: the next red is now meaningful rather than lost in known noise.

**Test data** lives outside `src/` in `tests/`: `audio/baselines/`, `screenshots/`, `presets/`, `settings/`, and `bin/` for the built executable.

## Source files

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Tests/NullTestRunner.h`](src/Tests/NullTestRunner.h)
- [`src/Tests/NullTestRunner.cpp`](src/Tests/NullTestRunner.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Tests/ScreenshotTestRunner.h`](src/Tests/ScreenshotTestRunner.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`scripts/build_debug_tests.py`](scripts/build_debug_tests.py)
- [`scripts/check_warnings.py`](scripts/check_warnings.py)

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
