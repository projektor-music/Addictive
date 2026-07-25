# src/Tests/ — How-To-Document Grill

_Live-streamed Q&A session, 2026-07-25. Chapter 2 of `docs/plans/2026-07-17_codebase-cleanup.md`
(the "Decide how `src/Tests/` should be handled before documenting it" checkbox)._

**Purpose.** This is **not** a history grill like the Graphics/Core/Generators sessions. Its output is a
*decision about scope*: does the per-file design-reasoning template apply to `src/Tests/` at all, and if so
to which files? The plan's own wording is a warning against the default: *"don't default to 'document
everything identically' without checking this first."*

**Rule for this session:** nothing here is inferred. Every answer is the developer's own words or a faithful
paraphrase confirmed with him. Where I open with a recommendation it is labelled as one, to be pushed against.

---

## What the folder actually contains (established before asking)

**15 files, ~2170 lines, in two clearly different populations.**

**The harness — 3 files, ~1146 lines (53%):**
| File | Lines | |
|---|---|---|
| `Main.cpp` | 243 | subcommand dispatch (`unittest` / `screenshot` / `nulltest`), `--filter`, exit codes |
| `ScreenshotTestRunner.h/.cpp` | 504 | headless idle-state UI rendering + baseline diffing |
| `NullTestRunner.h/.cpp` | 399 | headless audio rendering + RMS-diff regression |

**The unit tests — 10 files, ~1025 lines, and they are NOT uniform:**
| File | Lines | `beginTest` cases |
|---|---|---|
| `ColorManagerTests.cpp` | 28 | 1 |
| `CordicTests.cpp` | 33 | — |
| `StateColorConfigTests.cpp` | 42 | — |
| `GlobalScaleManagerTests.cpp` | 52 | — |
| `PresetSerializerTests.cpp` | 62 | — |
| `UserSettingsManagerTests.cpp` | 74 | — |
| `PanelComponentTests.cpp` | 76 | — |
| `TuningPanelComponentTests.cpp` | 134 | incl. a real `OvertoneComponent` integration case |
| `ConfigFactoryTests.cpp` | 224 | — |
| `BaseComponentLayoutRowTests.cpp` | 300 | **12** |

**Also relevant:** `tests/` (data, not source) holds `audio/`, `bin/`, `presets/`, `screenshots/`,
`settings/`. And **`docs_old/plans/2026-07-04_testing-system.md` exists** — the plan that designed this whole
system. Per `CLAUDE.md` it must not be read or acted on without the developer's say-so.

---

## Session checkpoints

_(added as the session progresses)_

---

## Q&A

### Q1 — Does the per-file template apply here at all, and to which files?

**ANSWERED — the doc-set proposal is accepted, but the answer went well past scoping and into a change of
testing philosophy. That is the real content of this session.**

#### The scoping decision (settled)

- **No per-file docs for the 10 `*Tests.cpp` files.** Confirmed.
- **The proposed set is accepted:** a `Tests/_module.md` plus per-file docs for `Main.cpp`,
  `ScreenshotTestRunner`, and `NullTestRunner`.
- **Two stated reasons per-test deep reasoning isn't wanted**, and the second is the important one:
  1. the reasoning "is likely captured in the actual related code";
  2. **the decisions being introduced in this cleanup phase mean "we might need to redo a few of the tests"** —
     so writing detailed docs about the current tests would be documenting something about to change.
- **⚠ A fourth testing system was missing from my framing: `pluginval.exe`, for stability testing.** It must
  be documented too. Note it has **no `src/Tests/` presence at all** — it lives in `scripts/run_pluginval.py`
  and an external binary — so where its doc belongs is an open question (see follow-ups).

#### What he wants captured instead — and it is *more*, not less

**Macro-level reasoning for the test suite as a whole, *and* reasoning per test** — specifically the
reasoning behind **which tests to implement in future**. So the per-test "why" is still wanted; what is
rejected is giving each test *file* a design-reasoning document. The natural home is the module doc (a
catalogue with rationale), not 10 template docs.

#### The philosophy shift — tests should check the design, not the code

This is the session's headline, and it is a **critique of the current suite by its own author**.

**Diagnosis of what exists today:** "Most of the tests nowadays are indeed **results from specific bugs**,
using the test to see if a specific fix actually worked." He is explicitly unsure about that as a criterion —
"IDK if I like this criteria for creating a test." _(The reconstruction agrees: `BaseComponentLayoutRowTests`
and `TuningPanelComponentTests` were both written or rewritten during the 2026-07-12 compounding-transform
fix, and `PresetSerializerTests` came with the serializer that closed the empty state stubs.)_

**The problem with bug-derived tests, in his words:** unit tests do help — "making sure code stays
consistent, that a refactor or an addition of features does not impact established behavior" — **but** "this
behavior is often **derived from the code** in the current workflow, **not the design**."

> That is the crux. A test written to confirm a fix encodes *what the code now does*. It will faithfully
> defend that behaviour forever, including the parts that were never actually specified — so it locks in
> implementation accidents with the same force as intended design, and gives no signal when the two differ.

**Proposed direction: test-driven development.** "We should consider a more test driven development style
where we write the tests first & only then implement behavior, so we are sure that what we are testing is
**the behavior we specify, not the behavior we implement**."

**It applies to all systems, not just unit tests** — "the same could apply to the screenshot & null tester."

**Two consequences he drew himself:**
1. **Some existing tests may need redoing** under the new criterion.
2. **Documentation for future tests will differ** from documentation of the current ones: future tests
   "will have to document **how design forms the tests**" — i.e. a test's doc should trace back to the
   design statement it verifies, not to the bug that prompted it.

#### What this means for the docs to be written

- `Tests/_module.md` must carry **both** states honestly: the current suite is largely bug-derived, the
  intended direction is design-derived/TDD. Writing only the aspiration would misrepresent the code; writing
  only the status quo would lose the decision.
- The triage rule (unit vs. screenshot vs. null vs. **pluginval**) belongs there too.
- It should state the **future-test documentation requirement** (trace a test to the design it verifies).

#### Still open / follow-ups

- ~~**May I read `docs_old/plans/2026-07-04_testing-system.md`?**~~ — **GRANTED 2026-07-25.** The developer's
  standing rule, stated here: *"yes you may read old design documents, I will give access when prompted."*
  So `docs_old/` is readable **on explicit per-case permission**, which he grants on request — the
  `CLAUDE.md` prohibition is a "must ask," not a "never."
- **Where does the pluginval doc live?** It has no `src/Tests/` file to mirror.

---

### Q2 — Is TDD a binding decision, and does the existing suite get rewritten?

**ANSWERED. TDD is deliberately *opt-in*, not a global default — and he supplied the discriminator for when
it applies.**

#### The decision

**Not a global default, and explicitly undecided as one:** *"On the global test driven development as
default decision, **I'm not sure yet**, but I want to **give it a try in places where it can be helpful,
where we can spec out a good design beforehand**."*

> **So the rule to write down is conditional, not universal: use TDD where the design can be specified in
> advance.** That is a usable test, not a vague preference — and it is the developer's own phrasing.

#### The two test types are both legitimate, and the ordering is what matters

He agreed with the design-derived / bug-derived separation and extended it to **screenshot and null tests
too**. Crucially, bug-derived tests are **not** deprecated:

- **They keep value.** My `BaseComponentLayoutRowTests` counter-example — bug-derived, yet the best existing
  spec of `layoutRow()` — was accepted as "a good one."
- **They will keep being created**, and he named where: the **resizes implementation** already did, and the
  **upcoming `SampleAccurate` design pass and implementation** is likely to produce more, in the screenshot
  and null systems as well as the unit tests.
- **The fix is ordering, not elimination:** *"the best workflow comes from having them **complement a set of
  design based test established early on in the implementation** rather than after the fact."*

So the target state is **layered**: a design-derived spec set written early, with bug-derived regression
tests accreting on top of it — rather than a suite made only of the second kind, which is what exists now.

#### The stated limit — and it lands squarely on the UI

He volunteered the boundary of his own proposal, which is the most useful part of the answer:

> *"I don't know to what extent this will be feasible for all problems we encounter. **Interface design is
> often an iterative process, that takes a lot of visual feedback early on**; changes in the interface design
> are hard to see in advance, so **designing a set of tests naturally becomes harder too**."*

**Consequence worth stating plainly in `Tests/_module.md`:** the four systems are **not equally amenable to
TDD**, and that is a property of what they test, not a gap in discipline.
- **Unit / null tests** — often specifiable in advance (an envelope's contract, a serializer round-trip, a
  layout rule), so a good TDD fit.
- **Screenshot tests** — largely *not*, because the design they would encode is discovered through visual
  iteration. Expect these to stay predominantly bug-derived/regression-shaped by nature.
- **pluginval** — neither; it is an external conformance harness, not a test the project authors.

#### On rewriting the existing suite

**No rewrite sweep** — implied rather than stated outright. Bug-derived tests "still have value," so removing
or rewriting them purely on provenance is not wanted; what changes is that new work should lead with a
design-derived set. The **separation** he agreed to does imply the existing tests get **classified** in the
module doc's catalogue (design-derived vs bug-derived), so the gap is visible without anyone rewriting
anything. _(Classification is my reading of "I agree with the separation of the 2 types" — confirmed as an
agreement to distinguish them, not explicitly as an instruction to annotate each existing test. Low risk,
but flagged as my inference rather than his words.)_

#### Source recovered — `docs_old/plans/2026-07-04_testing-system.md` (read with permission, 2026-07-25)

Much of the harness reasoning is already written and needs **transferring, not grilling**. Key content for
the runner docs and `Tests/_module.md`:

- **The unifying design principle:** every system produces **raw textual/numeric output** (pass/fail, a
  diff, a warning list) and **none of them interpret it** — they hand it to Claude non-interactively for
  judgment. `scripts/check_warnings.py`'s clang-tidy triage is the stated working precedent for
  "agent invokable," and every wrapper reuses that shape.
- **One deliberate departure from that precedent:** the wrappers **do not invoke Claude at all on a clean
  pass**. `check_warnings.py` was itself retrofitted to match — it only calls Claude when clang-tidy
  actually reports warnings.
- **One binary, not three.** The three JUCE-side systems share `Addictive_Tests.exe`, dispatched by
  subcommand; `pluginval` stays separate because it is a third-party prebuilt tool.
- **pluginval's rationale:** Tracktion's own validator (i.e. the JUCE maintainers'), which headlessly loads
  the built VST3 and stress-tests host edge cases — automation at odd times, rapid sample-rate/block-size
  changes, thread-safety probes, background-thread parameter access. **Strictness level 5** was chosen
  deliberately — Tracktion describe it as thorough but unlikely to produce false positives, and it is what
  most projects run in CI, versus maxing at 10 immediately. **VST3 only**, matching what is built and tested
  elsewhere. Described as the cheapest of the four to add: no fixtures, no CMake target, just a wrapper.

#### Immediate application

The **global AHDSR** is the live candidate: it is the next substantial new behavior, its contract is highly
specifiable in advance, and writing those tests first would force the §7 **ADSR-vs-AHDSR / per-voice-vs-global**
ambiguity into the open *before* implementation rather than after. _(Proposed by me and consistent with his
criterion; **not** explicitly confirmed as the first TDD target.)_

---

### Q3 — Does `scripts/` get documented, and where does pluginval's doc live?

**ANSWERED — both, with a split in time.**

- **pluginval is covered in `Tests/_module.md`**, alongside the other three systems. The four testing systems
  are one subject and stay in one doc, regardless of which folder each one's code sits in. Splitting
  pluginval out to mirror a thin wrapper script would fragment exactly the thing worth capturing.
- **`scripts/` *does* get a mirrored doc folder — deferred to its own pass.** So the answer is not "option 3
  with a noted gap" but "option 3 now, option 2 later, as scheduled work." This is consistent with
  `_process.md`'s own rule that the doc root mirrors the **repo root**, not just `src/` — `scripts/` was
  always in scope; nobody had written it.
- **Named sources for that later pass** (his own list): **`docs/lessons.md`**, **commit messages**, and
  **"some plans that can help as well"** — i.e. the archived plans, which he has granted standing permission
  to read on request.

_Concrete source material already identified, so the later pass doesn't start cold:_
- `docs_old/plans/2026-07-04_testing-system.md` **§9 "The agent-integration layer (shared)"** — the design of
  the wrapper pattern itself, and §1's rule that wrappers **don't invoke Claude on a clean pass**.
- `check_warnings.py` is the **origin** of the agent-invokable pattern every test wrapper copies, and was
  retrofitted to match the clean-pass rule.
- `build_debug_tests.py`'s **always-reconfigure** decision, from the `lessons.md` entry about a targeted
  Visual Studio-generator build silently missing new files added under `file(GLOB_RECURSE … CONFIGURE_DEPENDS)`.
- The **baseline-approval workflow** in `run_screenshot_tests.py` / `run_null_tests.py` — a real design
  decision about how a human arbitrates a diff, currently undocumented outside the scripts themselves.

---

## Session checkpoint — GRILL COMPLETE (after Q3)

All three questions answered; the driving decision is settled and two follow-on decisions came with it.

**Settled:**
1. **No per-file docs for the 10 `*Tests.cpp`.** Write `Tests/_module.md` + per-file docs for `Main.cpp`,
   `ScreenshotTestRunner`, `NullTestRunner`.
2. **`Tests/_module.md` must carry the per-test "why" as a catalogue** (which tests exist and why), plus the
   suite-level reasoning — this is *more* than my original proposal, not less.
3. **The four systems** (unit, null, screenshot, **pluginval**) are all covered there.
4. **Testing philosophy: design-derived tests should lead, bug-derived tests complement.** TDD is **opt-in
   where the design can be specified in advance**, explicitly *not* a global default. Screenshot tests are
   named as the case where advance specification is hardest, because interface design is iterative and
   feedback-driven.
5. **No rewrite sweep** of the existing suite; classify rather than redo.
6. **`scripts/` gets its own mirrored doc pass later**, sourced from `lessons.md`, commit messages, and the
   archived plans.

**Standing permission established:** `docs_old/` may be read **on request** — "yes you may read old design
documents, I will give access when prompted." Not a blanket exemption; ask each time.

## Graduation candidates (to write when the docs are written)

- **`docs/conventions.md` — the two test types and their ordering.** Design-derived tests establish the spec
  early; bug-derived regression tests accrete on top. Both legitimate; the ordering is the point.
- **`docs/conventions.md` — TDD is opt-in, gated on "can the design be specified in advance?"** With the
  stated limit: interface work usually can't, so screenshot tests stay predominantly regression-shaped.
- **`docs/conventions.md` (or `Tests/_module.md`) — future tests document how the design forms them**, not
  which bug prompted them.
- **`docs/glossary.md` — design-derived test** / **bug-derived test** as project vocabulary.
- **Plan item — a deferred `scripts/` documentation pass.**

## ➡ NEXT STEP

Write the four docs (`Tests/_module.md`, `Main.md`, `ScreenshotTestRunner.md`, `NullTestRunner.md`), pulling
harness reasoning from `docs_old/plans/2026-07-04_testing-system.md` (permission granted) rather than
re-deriving it, and stating **both** the current bug-derived reality and the design-derived direction —
writing only the aspiration would misrepresent the code.
