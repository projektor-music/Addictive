# Tests — module doc

## Related docs
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §15 "Null Testing System" — the only one of the four systems the vision doc specifies directly.
- [`docs/conventions.md`](docs/conventions.md) — the design-derived / bug-derived test convention this doc establishes.
- [`docs/lessons.md`](docs/lessons.md) — the build-system entries that shaped the wrapper scripts.
- Sibling module docs: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md), [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md), [`docs/human-documentation/src/Generators/OvertoneGenerator/_module.md`](docs/human-documentation/src/Generators/OvertoneGenerator/_module.md).
- Per-file docs: [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md), [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md), [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md).

> **Scope note — this folder is documented differently on purpose.** The 10 `*Tests.cpp` files under
> `UnitTests/` deliberately have **no per-file docs**. A design-reasoning document for a 28-line test that
> asserts one round-trip would be longer than the test and say less, and where a test file *is* the best
> statement of a component's contract, that reasoning belongs next to the component, not in a parallel file
> that decays the moment a `beginTest` name changes. So: this module doc carries the suite-level reasoning
> **and** a per-test catalogue, and the three harness files get real docs. Decided 2026-07-25.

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
establish baseline coverage. Then the harness: [`NullTestRunner`](docs/human-documentation/src/Tests/NullTestRunner.md) and [`ScreenshotTestRunner`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md) (2026-07-05), and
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

### How the current suite actually came to be — and it refines the "all bug-derived" impression

Provenance of all 10 unit-test files, from their introducing commits:

| Origin | Files | |
|---|---|---|
| **Initial coverage** — written together when the unit-test system was built (`a825db4`) | `ColorManagerTests`, `ConfigFactoryTests`, `CordicTests`, `PresetSerializerTests`, `StateColorConfigTests`, `UserSettingsManagerTests` | 6 |
| **Feature-accompanying** — written *with* the feature they test | `BaseComponentLayoutRowTests` (`78eebe6`, "Add `BaseComponent::layoutRow()`"), `GlobalScaleManagerTests` (`2daaa59`, "Add a global downscale step") | 2 |
| **Bug-derived** — written to verify a fix | `PanelComponentTests` (`78516e1`, "**Fix** PanelComponent's one-way child-visibility hide"), `TuningPanelComponentTests` (`dbd5f0a`, the scale-step dead-zone fix) | 2 |

**So the honest picture is more nuanced than "most tests are bug-derived" — but the trend is real.** The
six oldest were coverage-driven. **Everything written after 2026-07-06 is tied to a specific feature or
fix**, and `BaseComponentLayoutRowTests`, though born with its feature, was substantially **rewritten** at
`62b413a` for the compounding-transform reversal — so its current content is largely bug-shaped even though
its origin was not. The developer's impression describes the recent direction accurately; it is the older
half of the suite that does not fit it.

**None of the ten was written before its implementation.** That is the gap the convention above exists to
close.

## Open questions / friction with Plugin-vision

- **Only the null system is in the vision doc.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §15
  specifies null testing; the unit, screenshot, and pluginval systems came from `TODO.txt` and from this
  folder's own design session. Three of four testing systems therefore have no representation in the
  architectural vision.
- **The first TDD target is unchosen.** The **global AHDSR** is the obvious candidate — the next substantial
  new behaviour, and one whose contract is highly specifiable in advance — and it is now **specifiable in
  fact**: the §7 **ADSR-vs-AHDSR / per-voice-vs-global** ambiguity this entry used to lean on was settled
  2026-07-25 (five stages including Hold; "global" identity vs "per-voice" scope are different axes), so
  [`docs/plugin-vision.md`](docs/plugin-vision.md) §7/§6.1 is now a written contract to test against rather
  than a question to force open. *(Proposed, not confirmed.)*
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

**Unit tests** — one line per file, no per-file docs by design. Provenance as classified above.
- `BaseComponentLayoutRowTests.cpp` (300 lines, 12 cases) — `layoutRow()`'s per-axis fixed/flex distribution, global-step scaling, and multi-fixed-sibling behaviour. **The de-facto specification of `layoutRow()`**; read it from [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- `ConfigFactoryTests.cpp` (224) — the typed map-per-config-type get/set surface.
- `TuningPanelComponentTests.cpp` (134) — the wrapper's fixed-size row behaviour, including a real [`OvertoneComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md) integration case asserting [`HarmonicEditor`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md) absorbs exactly the freed width.
- `PanelComponentTests.cpp` (76) — child-visibility transitions, from the one-way-hide fix.
- `UserSettingsManagerTests.cpp` (74) — preference round-trip and missing-file defaults.
- `PresetSerializerTests.cpp` (62) — packed and plain-text state round-trips.
- `GlobalScaleManagerTests.cpp` (52) — ladder snapping from editor size.
- `StateColorConfigTests.cpp` (42) — the base/hover/select colour-role triple.
- `CordicTests.cpp` (33) — the only consumer of `Cordic`, which is otherwise dead code slated for removal; see [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md). **⚠ This suite should be failing today.** It sweeps `[0, 2π)` in 32 steps at a `0.001` tolerance, so it *does* land in quadrants II and IV — where `Cordic::cos()` returns the wrong sign (e.g. at `2π·9/32 ≈ 1.767 rad` it returns `+0.195` against `std::cos`'s `−0.195`). **Corrected 2026-07-26**: an earlier version of this line said the suite "does not catch" that bug. It catches it; nothing *runs* it. There is no `run_unit_tests.py` wrapper (see below), so the only red suite in the project has stayed invisible — which is a sharper version of the same point, and an argument for the missing wrapper rather than for the test.
- `ColorManagerTests.cpp` (28) — palette set/get round-trip.

**Test data** lives outside `src/` in `tests/`: `audio/baselines/`, `screenshots/`, `presets/`, `settings/`, and `bin/` for the built executable.

## Source files

**Related — source for files this doc refers to:**
- [`src/Core/Util/Cordic.h`](src/Core/Util/Cordic.h)
- [`src/Core/Util/Cordic.cpp`](src/Core/Util/Cordic.cpp)
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.h`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.h)
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp)
- [`src/Tests/NullTestRunner.h`](src/Tests/NullTestRunner.h)
- [`src/Tests/NullTestRunner.cpp`](src/Tests/NullTestRunner.cpp)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.h`](src/Generators/OvertoneGenerator/OvertoneComponent.h)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.cpp`](src/Generators/OvertoneGenerator/OvertoneComponent.cpp)
- [`src/Tests/ScreenshotTestRunner.h`](src/Tests/ScreenshotTestRunner.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`scripts/build_debug_tests.py`](scripts/build_debug_tests.py)
- [`scripts/check_warnings.py`](scripts/check_warnings.py)
