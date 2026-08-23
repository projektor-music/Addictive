# Plan B2 — Tooling, Test Integrity and Documentation

## Context

**Plan B2 of four**, from the known-issues burndown (`docs/plans/2026-08-09_known-issues-burndown.md`)
as split and grilled on 2026-08-19. Order: **A → B1 → B2 → C**, all before the next feature
implementation.

**This plan is self-contained.** The burndown is cited for provenance only and is being archived to
`docs_old/`, where the standing rule applies: never read from or act on it without asking first. Every
reason it recorded for these items is carried below.

Where B1 is one architectural change, this plan is a genuine burndown: independent items sharing only
that each is small, each is currently invisible until it bites, and none changes what the plugin sounds
or looks like. **No chapter here should move a screenshot baseline.** That is the plan's safety
property — if a baseline moves, something went wrong.

**Two items were grilled into something larger than their entries suggested**, both by finding a second
instance the burndown missed: `--key` has the same defect as `approve()`, and the fix for
`ConfigFactoryTests` is a language feature rather than a test edit.

### Dependency on Plan A

**Chapter 3's leak check reuses Plan A's allocation-counting harness**, so it cannot be implemented
before A has landed. Under the agreed order that is automatic, but if the order is ever changed, this
is the constraint that breaks.

---

## Status

> # ✅ FINISHED 2026-08-23 — every chapter is complete.
>
> **A, B1 and B2 are all finished**, so **C is the next plan up** under the grill's **A → B1 → B2 → C**
> order. C's banner has been updated to say its precondition is met; it is still **not started** —
> that is the developer's call, and its Chapter 1 is a measurement that must produce a number before
> anything is built.
>
> **This file stays in `docs/plans/`** per the standing rule that finished plans are reviewed and moved
> by the developer, never automatically. Its **Known issues** section below is the first input to
> whatever comes next, and it grew during implementation.
>
> ---
>
> **Fully grilled 2026-08-19 — no open questions.**
>
> **Last completed:** Chapter 6, in seven commits. `PluginEntry`'s motive, all 60 glossary terms
> promoted to anchor-able headings, the `Components/_module.md` sanity-read (which found the doc had
> never learned about Plan B1's `LayoutParticipant`), the preset-serialization record corrected from
> "unresolved defect" to accepted trade-off, five grilled principles graduated into `conventions.md`
> and `glossary.md`, and the evolved working cycle folded into `CLAUDE.md`.
>
> **Next action:** none in this plan. Review it, then decide whether to start C.
>
> **Drift noticed so far:** (1) `--filter` matches a suite's exact `juce::UnitTest` **name**, not its
> category — `Main.cpp`'s doc comment claimed "category" and was corrected. (2) The link-check
> noise the grill predicted was wrong in both count and location, which changed 1.2's design from
> markers to structural skipping — see the step's own notes. (3) **Chapter 6's first checkbox was
> already satisfied** by `60388e8` and is ticked with that noted. See Known issues for three
> further finds. (4) 2.1 gained a **size-reporting** step beyond the plan's letter, agreed with the
> developer — see the step's own notes for the two rejected alternatives.
>
> **Chapter order matters here:** the two scripts come first because the rest of the plan uses them —
> `check_doc_links.py` in particular is what verifies Chapter 6's documentation work.
>
> **Safety property:** no chapter in this plan should move a screenshot baseline. Chapter 4 changes
> where two numbers come from, not what they are.

---

## Files to be touched

**Scripts**
- `scripts/run_unit_tests.py` — **new**
- `scripts/check_doc_links.py` — **new**
- `scripts/new_file.py` — author stamp
- `scripts/check_warnings.py` — two hardcoded `docs/clang tidy check` references

**Source**
- `src/Tests/ScreenshotTestRunner.cpp` / `.h` — diff-overlay guard, key disambiguation, uniqueness check
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — whole-object round-trips
- `src/Tests/UnitTests/` — **new file** for the idempotence + leak cases
- `src/Graphics/Configs/**` — `operator==` on all fifteen configs
- `src/Graphics/Components/General/PanelComponent.h` / `.cpp` — outline-width accessor
- `src/Generate/Overtone/Units/HarmonicEditor.cpp` — derive the inset
- `src/Graphics/Configs/Components/HeaderConfig.h` — button-strip clearance field
- `src/Graphics/Components/General/HeaderComponent.cpp` — consume it
- `src/Graphics/Configs/ConfigFactory.cpp` — panel header display text, clearance wiring

**Docs**
- `docs/human-documentation/src/Graphics/Components/General/PanelComponent.md` — broken link
- `docs/human-documentation/src/Graphics/Components/_module.md` — History sanity-read
- `docs/human-documentation/src/Core/.../PluginEntry.md` — record the motive
- `docs/glossary.md` — promote ~30 terms to `###`
- `docs/conventions.md`, `docs/lessons.md` — the secondary pass
- `CLAUDE.md` — the evolved working cycle
- **Folder rename:** `docs/clang tidy check/` → `docs/clang-tidy-check/`

---

## Chapter 1 — The two missing scripts

Both were ruled in on 2026-08-19. They come first because the rest of the plan uses them.

### 1.1 — `scripts/run_unit_tests.py`

The unit suite is the only testing system without a wrapper, and that is not cosmetic: **a red
`CordicTests` went unnoticed for weeks** precisely because `unittest` is invoked by hand and therefore
effectively never.

- [x] Build it on `build_debug_tests.py` exactly as `run_screenshot_tests.py` and `run_null_tests.py`
  do — build, run `Addictive_Tests unittest`, print output, exit with its code.
- [x] Accept `--filter <name>`, which the runner already supports.
- [x] **Raw-tier only.** No `claude --print` layer — see `docs/conventions.md` → Testing.
- [x] Add it to `CLAUDE.md`'s scripts table.
- [x] **Verify**: it runs, and its exit code is non-zero when a test fails (check by temporarily
  breaking one, then restoring it).
- [x] Commit.

### 1.2 — `scripts/check_doc_links.py`

`CLAUDE.md` requires a link check after **any** `src/` move, and `_process.md` already specifies what a
valid check asserts (case-exact resolution, no raw spaces, no `.`/`/` prefixes) — but nothing implements
it, so it gets rewritten ad hoc each time. The 2026-07-06 `Components/` reorganisation left **22 broken
links unnoticed for three weeks**.

- [x] Resolve every `](target)` under `docs/` against the filesystem; exit 1 on any miss.
- [x] **It needs a skip mechanism or it cries wolf.** The grill predicted five hits, four false;
  the bare sweep actually reported **seven, all seven false** — and they were distributed
  differently, which changed the design. The ❌ examples are inside a **fenced code block**, not
  live links, so they need no marker; the real noise source is the literal token `](target)` quoted
  as prose, which appears in four separate docs. So the skip is **structural**: fenced blocks and
  inline code spans are skipped, because backticked text is code rather than a link. The
  `check-doc-links-ignore` marker is implemented and verified as the escape hatch, but nothing in
  the tree needs it — the one remaining hit was a token written *without* backticks in
  `lessons.md`, fixed by backticking it rather than by suppressing the check.
- [x] **Skip by match position, never by line.** A code span may wrap onto the next line (the tree
  contains one), leaving an unpaired backtick; skipping the whole line would swallow a real link
  after it. Masking a genuine break is the one failure this checker cannot afford.
- [x] Skip external links (`http://`, `https://`, `mailto:`) — this checks the repo, not the internet.
- [x] Add it to `CLAUDE.md`'s scripts table.
- [x] **Verify**: zero false positives across all 91 docs — but the intended true positive was
  **already fixed** before this step ran (`60388e8`, "docs: fix a broken link to a mirrored doc that
  never existed", repointed `PanelComponent.md:27` at the `.cpp` — one of the two remedies Chapter 6
  prescribes). Detection was therefore verified against a temporary self-test file instead: one
  case per check plus every should-not-fire form (fence, inline code, external, bare `#anchor`,
  anchor on a real file, suppression marker, image link). All four checks fired, nothing else did,
  and the tree returned to 0 once it was deleted.
- [x] Commit.

---

## Chapter 2 — Screenshot-runner integrity

Two defects in the tool the rest of the project trusts to tell it whether the UI changed.

### 2.1 — `buildDiffOverlay()` reads out of bounds on a size mismatch

It sizes the overlay from the **baseline** and indexes both bitmaps with
`juce::Image::BitmapData::getPixelColour()`, which JUCE documents as doing no bounds checking. A smaller
`rendered` is an out-of-bounds **read**, not a garbled image.

**The reachable path is ordinary**, which is what makes this worth fixing rather than noting:
`percentPixelsDiffering()` tolerates a size mismatch by returning `-1.0` → `diffEntry()` converts to
100% → the entry Fails → `writeDetails && Fail` is exactly the condition that calls this. So changing an
entry's `width`/`height` in `registerEntries()` and running with `--details` walks straight into it —
and that is precisely when a developer *would* pass `--details`.

- [x] Guard: returns a **null image** when the sizes differ, and `diffEntry()` then writes no
  `.diff.png` at all. Returning the baseline unchanged was rejected — an overlay with no red in it
  contradicts the 100% the same run just reported.
- [x] **Report the two sizes** (decided with the developer 2026-08-20, beyond the plan's letter).
  Returning null *silently* leaves "100% differing", no overlay, and no reason — indistinguishable
  from a broken harness. `Result` now carries `baselineSize`/`renderedSize` and the run prints
  `size mismatch: baseline 140x100, rendered 140x88`. A percentage says something changed; only the
  sizes say the entry changed *shape* rather than colour.
- [x] ~~Keep the existing contract comment~~ — it could not be kept as written: it opened with
  "REQUIRES both images to be the same size, and does not check", which the guard makes false. A
  contract comment that is now wrong is worse than none, so it was rewritten to state the new
  contract (returns null, check `isValid()`) while keeping the part that still holds — that a size
  mismatch is an ordinary path here, since `percentPixelsDiffering()` reports one as 100%.
- [x] Add a unit case driving mismatched sizes through the guard — `ScreenshotTestRunnerTests`,
  the suite's first test of test infrastructure. It runs **all four directions** (smaller in both
  axes, smaller in each axis alone, larger in both), because the original defect only read out of
  bounds when the render was the smaller of the two.
- [x] **Made `percentPixelsDiffering()` and `buildDiffOverlay()` public** so the test can reach
  them. Both are pure functions of their two images and can neither observe nor disturb runner
  state. The alternative, a `friend` declaration, would have introduced a pattern that appears
  nowhere else in `src/`.
- [x] **Verify**: unit suite green (and verified red by disabling the guard, rather than trusted
  green); full screenshot suite passes with no baseline moved. The guard was additionally driven
  end to end by temporarily shrinking `TuningComponent_Starved` to 140x88 and running `--details`:
  it reported the mismatch, wrote no overlay, and did not crash.
- [x] Commit.

### 2.2 — `--key` and `--approve` match on `keyName` alone

`approve()` compares `entry.keyName != keyName` (`:552`) — and **`--key` filtering does the identical
bare-name match at `:541`**. The burndown named only `approve()`; the grill found both. Two entries
sharing a name are indistinguishable to either: approving one silently approves whichever it finds
first and leaves the other NEW. Baseline *files* are safe — they live in per-component-type folders —
so the collision is invisible until an approval does nothing.

**The naming instinct causes it and will keep causing it:** a `keyName` usually mirrors the
`ConfigKeys` enumerator it is built from, and two component types sharing one config key is normal
under co-location.

The ruling has three parts (see `docs/conventions.md` → Testing for the settled rule):

- [x] **Prevent it at source.** Validate at entry registration that no two entries share a `keyName`,
  failing the run and **naming both offending entries**. This is a real validation pass, **not a
  `jassert`** — a `jassert` compiles out of Release and reads as a developer trap rather than an error
  a run reports.
- [x] **Accept qualified names.** `ComponentType::keyName` always resolves unambiguously — and it is
  the exact form the runner already prints (`PASS PanelComponent::TabPanel`), so it is copy-pasteable
  from output.
- [x] **Reject ambiguous bare names.** A bare name that matches more than one entry is an error listing
  the candidates, never a silent first-match. Bare names keep working when unique.
- [x] Apply all of the above to **both** `--key` and `--approve`.
- [x] **`runAll()` and `approve()` changed shape**, which the plan did not anticipate but the ruling
  requires: a `std::vector<Result>` whose emptiness meant "no match" and a bare `bool` had nowhere to
  put *which* refusal happened, so `Main.cpp` printed one flat `No such key` for an unknown name, an
  ambiguous name and an invalid suite alike. They now return a `Report` carrying an error string, and
  an error string. `--approve` additionally reports a baseline it could not write, which the old
  `bool` also flattened.
- [x] Fix the `reproduce:` hint to emit the qualified form.
- [x] Add unit cases: unique bare name resolves; qualified name resolves; ambiguous bare name errors;
  an unknown name (bare and qualified) errors; duplicate registration fails validation naming both, and
  a clean list validates clean. **Plus one on the real suite** — that it has no duplicate key names
  today, which is the actual regression guard; the others run against three synthetic names so no
  future entry can invalidate them.
- [x] **`resolveKey()`/`duplicateKeyNameError()` are pure statics over a `StringArray` of qualified
  names**, not methods walking `entries`. That is what makes every branch testable without
  constructing a runner (which builds a whole processor) and without depending on the live suite.
- [x] **Verify**: unit suite green; full screenshot run passes unchanged (32 entries, no baseline
  moved). CLI paths driven by hand: unique bare name runs, qualified name runs, unknown name (bare and
  qualified) and unknown `--approve` each print a reason and exit 1. The validation path was driven end
  to end by temporarily registering a second `TabPanel` entry: the run refused before rendering
  anything and named both entries.
- [x] Commit.

---

## Chapter 3 — Test integrity

Two tests that pass while proving less than they claim, plus one class of bug with no coverage at all.

### 3.1 — `ConfigFactoryTests`' round-trips drop trailing optional fields

Each family's test rebuilds a config from `original.getX()` getters, flips `fixedWidth`, stores and
restores — and **every one stops at `getFixedHeight()`**. Anything added after it is reconstructed as
`std::nullopt`. The test *claims* to prove the factory round-trips a config and no longer does: a real
serialization bug in a margin key would pass.

**Ruled: defaulted `operator==`, not a longer getter list.** The project is C++20
(`CMAKE_CXX_STANDARD 20`), so this is one line per config rather than a hand-written comparison — which
removes the "bigger change" objection entirely. It is immune to the next field added, which is the
actual failure mode: the test broke because `marginKey` was added after the last getter it knew about.

- [x] Add `bool operator==(const X&) const = default;` to all **seventeen** config classes — the plan
  said fifteen, which missed `OvertoneConfig` and `HarmonicEditorConfig`, the two that live under
  `src/Generate/` rather than `src/Graphics/Configs/`.
- [x] **`StateColorConfig` is the one exception, and its `==` is hand-written.** A state absent from
  its map and one set explicitly to `base` are the same role by that class's own contract, so a
  structural comparison would call two identical roles different. There is also a mechanical reason:
  the map is private with no getter, so a rebuild from `getBase()`/`getHover()`/`getSelect()` — which
  is all this test can do — could never compare structurally equal to a config built with an empty
  map. Its `==` compares resolved colours instead.
- [x] Rewrite each round-trip to assert on the whole object — three assertions per family, via one
  `roundTrip()` helper: the rebuild reproduces the original (catches a field the test does not name),
  the factory returns exactly what it was given (catches a field the factory drops), and the original
  is genuinely restored afterwards (this singleton outlives the test).
- [x] **The incompleteness was worse than "every one stops at `getFixedHeight()`".** Eight of the
  sixteen families were incomplete — `BoxSliderHorizontal`, `BoxSliderVertical`, `ButtonIcon`,
  `Panel`, `TextLabelDraggable`, `TextLabelStatic`, `ViewportHorizontal`, `Tuning` — while
  `MenuDropdown`, `MenuItem` and `PresetBrowser` did already pass their margin/padding keys. So the
  defect was inconsistent rather than uniform, which is exactly what makes it invisible by reading.
- [x] A member type without `==` is a **compile error**, not a silent gap — if one appears, give that
  type an `operator==` rather than excluding the member.
- [x] **Verify**: unit suite green — nothing failed, so `ConfigFactory` does round-trip every field
  correctly; the old assertions simply could not see it. Screenshots unaffected (all 32 pass).
  The new assertion was verified to actually bite by deleting one `original.getMarginKey()` argument
  and watching `ButtonIconConfig` fail with "rebuilding from the getters did not reproduce the
  config", then restoring it.
- [x] Commit.

### 3.2 — Repeated open/close of the same thing is untested

From the 2026-07-23 Graphics history grill. **A concrete precedent exists:** `PanelComponent`'s
`updateChildVisibility` one-way-hide bug (fixed 2026-07-10) was exactly a repeated-state-transition
defect.

**Scope, ruled 2026-08-19:** an idempotence test **plus a leak check**. Bounded by a fact — the "nth
instance in a row" granularity from the original worry (*"the 3rd `OvertoneGenerator` with no others in
between"*) is **not testable today**: there is one generator lane and the "+" slot is still demo scope.
That half is recorded as future work rather than sized in here.

- [x] For each component carrying show/hide or open/close state: capture its state after one cycle, run
  N more (N = 5), and assert the state is identical. Three components qualify today —
  `PanelComponent` (child hide/show), `MenuDropdownComponent` (open/close) and `MenuListComponent`
  (submenu toggle).
- [x] **Organised by property, not by system** — one `RepeatedCycleTests` covering all three rather
  than three additions to three files. The failure is not specific to any of them, so a per-system
  split would restate the same reasoning three times and silently miss the fourth stateful component
  someone adds later. Recorded in `docs/conventions.md` as a scoped exception to
  one-test-class-per-system.
- [x] Additionally assert that repeated cycles do not grow **child counts** or **allocations**.
- [x] **Allocations: the bar became zero rather than "stable".** The plan assumed opening a menu
  builds rows, so the assertion was going to be that cycle N costs no more than cycle 2. It does not:
  `MenuDropdownComponent` builds its list and every row **once, in its constructor**, and
  `open()`/`close()` only reparent and toggle visibility. A steady-state cycle allocates exactly
  zero, which is both stronger and simpler. A zero is also what a *broken* counter reports, so the
  case carries its own self-check first, per the settled rule.
- [x] **Listener counts are not assertable, and that is recorded rather than approximated.**
  `MenuListComponent` registers itself through `juce::Desktop::addGlobalMouseListener` and removes
  itself on hide — a leak there is exactly this step's subject — but `Desktop::mouseListeners` is
  **private with no public count accessor**, so there is nothing a test can read. Approximating it
  with something that would not actually see the leak would be worse than the gap.
- [x] **This reuses Plan A's allocation-counting harness** and therefore must be implemented after Plan
  A has landed.
- [x] **Verify**: unit suite green — and verified to actually bite by reinstating the pre-2026-07-10
  one-way-hide guard in `PanelComponent::updateChildVisibility()`, which turned four of the panel
  cycles red, then reverting it.
- [x] Commit.

---

## Chapter 4 — Derived values and unstated intent

Three numbers that exist in two places, or exist without their reason. None is a bug today; each is a
silent trap when the value changes. **No pixel moves in this chapter** — every step changes where a
number comes from, not what it is.

### 4.1 — `PanelComponent` exposes its outline width

- [x] Add an accessor for the outline width `PanelComponent` already reads from
  `config.getOutlineWidth()` — `int getOutlineWidth()`, returning whole pixels. **`paint()` now reads
  it too**, so the config's float is truncated in exactly one place rather than once per caller.

### 4.2 — `HarmonicEditor`'s `.reduced(1)` derives from it

`HarmonicEditor.cpp:339` insets the viewport by a literal `1` duplicating `PanelComponent`'s outline
width. **The box model does not fix this and was wrongly framed as if it would** — under the criterion
settled 2026-08-07 this is a **stroke-derived** inset, not authored spacing, so the number must *track*
the outline rather than be authored beside it. **That distinction is the reusable part**, and it is why
this is not simply moved into a config.

- [x] Derive the inset from 4.1's accessor.
- [x] **Verify**: full screenshot run passes, every entry at 0.00% except `PanelComponent::
  OscillatorPanel` at 0.06% — which read 0.06% before this change too (see Known issues), so nothing
  moved here.

### 4.3 — `HeaderComponent`'s `+2` clearance becomes an authored value

`resized()` positions the close/minimize buttons flush (`x -= sz`) while `rightReservedWidth()` sums
`sz + 2` each. The extra is clearance so the title text and header bars stop short of the button strip
— intentional, but stated nowhere, and the two functions must be read together to see they disagree on
purpose.

**Ruled 2026-08-19: move it into `HeaderConfig` rather than only commenting it**, because
`docs/conventions.md` → "Component and config architecture" puts layout data in the config, not inline
in code. **The value stays 2**, so nothing moves; it becomes retunable without a code change.

- [x] Add a `buttonStripClearance` field to `HeaderConfig`, defaulting to `2`.
- [x] Consume it in `rightReservedWidth()`.
- [x] Comment the *why* at the site — that `resized()` placing the buttons flush is deliberate and not
  a contradiction. Per the rewrite test this is "why this implementation", so it is a `//` in the body,
  **not** header contract.
- [x] **Verify**: screenshots unchanged (every entry at 0.00% except the pre-existing 0.06% on
  `PanelComponent::OscillatorPanel`), unit suite green. `ConfigFactoryTests` had to name the new
  field — which is the completeness assertion from 3.1 doing its job on the very next field added.
- [x] Commit — 4.1+4.2 first, then 4.3.

---

## Chapter 5 — Tooling and naming

### 5.1 — `new_file.py` stamps the wrong author

It derives the name from `git config user.name` → `projektor-music`, where every pre-existing file says
`Projektor`.

- [x] Fix the script to emit `Projektor` — a fixed `AUTHOR` constant, not `git config user.name`.
- [x] **The plan's premise was wrong and the developer re-ruled it (2026-08-20).** It said "every
  pre-existing file says `Projektor`" with `MenuNode.h` the lone exception. In fact **47 files said
  `projektor-music`** (everything the script had ever generated) against **28 saying `Projektor`** —
  the generated form was already the majority. Ruled: `Projektor` is the name in the source tree, the
  handle belongs to git, and all 47 were swept to match. `src/` is now uniform at 75.
- [x] ~~`MenuNode.h` carries the script's version deliberately~~ — moot once the generator changed:
  editing it now *aligns* with the generator rather than diverging from it, and it was one of the 47
  in the sweep. The underlying point still stands and is recorded in the script's doc: nothing
  enforces this, since `check_comments.py` does not look at file-header banners, so only the script
  keeps it true.

### 5.2 — Rename `docs/clang tidy check/`

The folder-naming rule was reversed to hyphens because **a raw space breaks a project-root-relative
markdown link**. This folder survived the doc-root rename for one concrete reason: its path is
**hardcoded in `scripts/check_warnings.py`** (`DOCS_DIR` at line 56, and the status print near line
452), so renaming it is a code change that did not belong in a documentation pass. It is harmless today
**only because the folder is empty and nothing links into it** — the first generated report that needs
linking breaks exactly as the doc tree's links did.

- [x] Rename to `docs/clang-tidy-check/` and update **both** `check_warnings.py` references in the same
  commit.
- [x] **Verify**: `check_doc_links.py` reports zero. Every other reference was updated in the same
  commit too — `conventions.md` (which advertised it as "the one folder still spaced"),
  `structure.md`, `CLAUDE.md`'s scripts table, and both mirrored script docs.
- [x] **Found while renaming: `check_warnings.py` could not run at all.** This machine's Python is
  3.9.5, and `_get_msvc_env()`'s `dict | None` annotation is a PEP 604 runtime `TypeError` at *import*
  time there — the module raised before `main()` was ever reached, whatever arguments it got. Fixed
  with `from __future__ import annotations`, which `new_file.py` already carried. Verified by running
  `--help` and by reading `DOCS_DIR` back, which is how the rename above was checked at all.

### 5.3 — The oscillator panel header text

`ConfigFactory.cpp:322` displays `"OvertoneGenerator"`. Left untouched by the folder move **on purpose**
— it is user-facing display text, not a path, so changing it is a UI decision rather than a mechanical
consequence.

**Ruled 2026-08-19: `"Overtone Generator"` — two words.** The general rule behind it, which is the part
worth keeping: **user-facing display text is independent of code identifiers.** `OvertoneGenerator` is
the class; "Overtone Generator" is the label. Neither constrains the other.

- [x] Change the display text.
- [x] **Verify**: two entries moved and the diffs were measured pixel-by-pixel before approving
  anything. `HeaderComponent::OscillatorHeader` failed at 0.20%, with **all 16 differing pixels on
  one row (y=1, x=147..206)** — the decorative bars, whose start is derived from the measured title
  width, so a wider name shifts them. `PanelComponent::OscillatorPanel` moved 0.06% → 0.07%, its 84
  differing pixels confined to the header band (y=1..15). Nothing outside the header changed in
  either. Only the failing entry was approved — **through its qualified name**, which is step 2.2's
  work in use.
- [x] **The rename is barely visible in that baseline, which is worth knowing.** The entry renders the
  header 400px wide, where the preset browser and buttons overdraw the title region, so the changed
  glyphs are hidden and only the bar shift shows. The real editor is 1300px wide and the strip is
  anchored right, so the full two-word name shows there. The baseline asserts the layout consequence
  of the rename, not the text itself.
- [x] Commit.

---

## Chapter 6 — Documentation

Ruled in on 2026-08-19 from the burndown's Chapter 8. **Run `check_doc_links.py` at the end of this
chapter** — it exists by Chapter 1 specifically so this work is verifiable.

- [x] **Fix the broken link.** ~~`PanelComponent.md:27` points at
  `docs/human-documentation/src/Tests/UnitTests/PanelComponentTests.md`, which **does not exist and
  never will**~~ — **already done at `60388e8`** (2026-08-20, before this plan became active): it
  now points at `src/Tests/UnitTests/PanelComponentTests.cpp`, the second of the two remedies this
  step offered. Confirmed by `check_doc_links.py` in step 1.2, which reports the whole tree clean.
- [x] **Record `PluginEntry`'s motive.** Answered 2026-08-19: **the split fixed a real linker break**,
  so it is a **requirement, not a preference**. The doc must say that merging it back reintroduces the
  failure — currently it documents only the mechanism (translation-unit granularity in static-library
  linking), which reads as a stylistic choice. **Done:** `PluginEntry.md`'s Design reasoning now states
  the necessity ahead of the mechanism, and the "still unverified: necessary or merely tidy" open
  question is struck through and answered. The specific linker error was not recorded in 2026-07 and is
  deliberately **not** reconstructed — the doc says so explicitly rather than inventing one. **Beyond
  the plan's letter:** the same claim was added to `PluginEntry.cpp`'s own `/** */` block (one
  sentence), because that block already carries "DO NOT move this back" and was the surface asserting
  only mechanism-and-consequence; leaving the code weaker than its mirrored doc is the exact drift the
  documentation rules exist to prevent.
- [x] **Promote `docs/glossary.md`'s ~30 terms to `### Term` headings**, so `docs/glossary.md#co-located`
  resolves. They are `**Term** — definition` today, giving no anchor to target, so a doc can only link
  the file as a whole. **Done — 60 terms, not ~30.** The one design fork was what the heading text is,
  and this step's own example settled it: a heading must be the **bare term**, because a qualifier
  lands in the slug and makes the anchor unguessable (`### Co-located (owners)` yields
  `#co-located-owners`, not the `#co-located` this step asks for). So every qualifier moved down onto
  the definition line — scope tags like *(Effects Patcher, not yet built)*, clarifying asides like
  *(owners)*, and implementing identifiers like `` (`ActiveNote::phaseAccumulator`) ``. Verified: all
  60 anchors unique, `#co-located` among them, and every definition string carried over verbatim
  (checked mechanically against `HEAD`, 0 lost). The rule is recorded in the glossary's own Format
  line so future additions follow it. **Also updated `_process.md`**, whose linking chapter stated as
  a standing fact that glossary terms *cannot* be anchor-linked — this step falsified it, and it is
  the doc that governs how the mirrored docs link.
- [x] **Sanity-read `Graphics/Components/_module.md`'s History chapter.** It was assembled **entirely
  from facts already recorded elsewhere**, with no new "why" invented — but it is the one section built
  by relocation rather than sourced from the developer. This is a read-and-confirm step, not a rewrite.
  **Confirmed:** all four relocated claims check out against git — the `PanelComponent`-subclassing era,
  the 2026-07-05 consolidation (`5d5141a`, widgets migrated across `3aabe4f`/`218aea9`/`d1103aa` the next
  day), the 2026-07-04 colour-resolution change, and the 2026-07-06 folder split (`efa8156`, with
  `Viewport/` arriving in the same day's `3aabe4f`). No invented "why" found. **Three corrections, all
  factual:** (1) it cited the state-color plan at `docs/plans/`, which has since moved to `docs_old/`;
  (2) "the four base classes left at the root" read as a present-tense count and is now five;
  (3) **the doc predated Plan B1 entirely** — `LayoutParticipant` appeared nowhere in it, not in History,
  not in the Reference base-class list, not in Source files. B1's own doc was written, but the module doc
  it links to was never updated to match, so the mirror claimed a four-class root three days after it
  stopped being one. Added a History entry sourced from `LayoutParticipant.md` (diamond constraint,
  no box-model rule changed, only *which classes can participate*) rather than restating its rejected
  alternatives, which stay in its own doc.
- [x] **Correct the preset-serialization record.** The backlog frames the drift from the 2025
  human-readable-domain-value design to raw normalized APVTS storage as an unresolved defect. **Ruled
  2026-08-19: it is an accepted trade-off** — presets may break across plugin builds, and that is
  acceptable during early development. Rewrite the record to say so, and note the recorded future
  direction: **a version number / version tracker in the preset format**, so range changes could be
  rectified retroactively if that is ever wanted. Put the accepted trade-off in `docs/conventions.md`;
  flag the version-tracker idea for the `plugin-vision` expansion rather than editing that doc here.
  **Done in four places, because the "unresolved defect" framing had spread:** `conventions.md` gains a
  "Preset storage today" subsection (marked in-force, unlike that chapter's planned items),
  `PresetSerializer.md`'s History says settled rather than pending-the-demo and its matching open
  question is struck through, `NullTestRunner.md` no longer calls it "a still-open architectural
  question" (it was the doc blaming the null-testing work for causing one), and the glossary's
  **Preset version-gating** term now says explicitly that gating *blocks* a newer preset while the
  recorded tracker idea would *repair* an older one — two mechanisms one word away from being
  conflated. `plugin-vision.md` was not edited; the version-tracker idea is flagged for its expansion
  under Deliberately parked below.
- [x] **Fold the evolved working cycle into `CLAUDE.md`** — plans implemented by the agent after
  discussion and grilling, grilling top-level design downward, a roadmap with dates and estimates, and
  the eight-step cycle from "find a plan based on the roadmap" through "update documentation". The
  content already exists in the closed cleanup plan's Known issues. **Note:** the one-plan-one-small-
  implementation rule already landed in `CLAUDE.md` on 2026-08-19, so this is the remainder.
  **The capture lives in `docs_old/`, so the developer was asked before it was read** (answered: yes) —
  the standing rule has no plan-pointer exemption. Landed as a new "The wider cycle a plan sits inside"
  subsection under Planning sessions, plus one correction to the numbered workflow above it, whose
  step 5 still read "I implement it myself" with agent execution as the alternative — the shift toward
  automated design is exactly the reversal of those two. **The roadmap is written as not existing**,
  because it does not: `plugin-vision.md` §2 stages milestones without dates, and an eight-step cycle
  whose step 1 is "find a plan based on the roadmap" would otherwise instruct a future session to
  consult a file that is not there. The capture's closing note — that the cycle keeps evolving with
  user testing, GitHub issues and open-sourcing — is kept, since a process description that reads as
  fixed is the failure mode here.
- [x] **Secondary pass over `conventions.md`, `glossary.md` and `lessons.md`** for what the earlier
  grills established: the generalized state-preservation padlock (§5), "format follows the consumer"
  (§12), the three-tier modular preset hierarchy (§11), "adopt the industry-standard common language"
  and "user testing is the ultimate arbiter" (§1). **All five graduated, each sourced from
  `plugin-vision.md` itself rather than from memory.** `conventions.md`: the two §1 principles and the
  padlock joined "Usability & design practices", the other two joined the serialization chapter.
  `glossary.md`: **Format follows the consumer** and **Preset hierarchy** are new terms, and
  **Randomization lock** was *renamed* to **State-preservation lock** — §5 explicitly asks for that
  widening, and the old name was the narrower trigger presenting itself as the concept. **`lessons.md`
  deliberately untouched:** all five are settled conventions, not discoveries made the hard way, and
  nothing already in it contradicts them (checked). Two of the entries carry a caveat that is easy to
  lose: "user testing is the ultimate arbiter" means a **LOCKED** marker reads as settled-to-build-
  against rather than permanent, so `conventions.md` now says outright that recording a convention is
  not a claim it survived testing.
- [x] **Verify**: `check_doc_links.py` reports zero; `check_comments.py` reports zero. **Both clean**
  (91 docs / 114 source files). Went further at plan close, since this plan's safety property is about
  runtime behaviour rather than docs: **26/26 screenshot baselines pass and the full unit suite passes**.
  `PanelComponent::OscillatorPanel` still reads its known standing **0.07%** — unchanged, still
  deliberately not re-approved, and still the first entry in Known issues below.
- [x] Commit.

### Deliberately parked (not this plan's work)

- **`plugin-vision.md`'s reasoning-grill remainder.** The ✅/◑/⬜ markers that tracked it are gone from
  the reformatted Index, so the remainder can no longer be read off the doc. **Ruled 2026-08-19: leave
  it** — it will be handled in a separate, dedicated expansion of that document.
  - **Carry into that expansion: the preset "version tracker".** A version number in the preset format
    that would let a parameter-range change be rectified retroactively, rather than breaking existing
    presets. Recorded 2026-08-19 alongside the accepted trade-off above, and deliberately kept out of
    `plugin-vision.md` by this plan. Distinct from §11/§12's version-*gating*, which blocks a
    newer-than-current preset instead of repairing an older one — the expansion should state both and
    say how they relate, since one word separates them.
- **Voicing possibly moving to `Core/`** as a separated system rather than each oscillator owning its
  voices. **Ruled 2026-08-19: park it** — revisit when a second oscillator is implemented, which is when
  the question becomes real.

---

## Known issues / follow-ups (for whatever plan comes next)

- **`PanelComponent::OscillatorPanel` never reaches 0.00% (noticed 2026-08-20).** It reported a stable
  **0.06% differing** on every run before this plan's changes — identical across runs, so a standing
  difference from its approved baseline rather than noise. It passes because 0.06% is under the fail
  threshold, which is exactly what makes it easy to stop seeing. **Chapter 5.3 added evidence:** a
  pixel-level diff put every differing pixel inside the header band (y=1..15), which is also where
  that entry's title text sits — so the standing difference is most likely title-glyph rendering
  rather than anything structural. It now reads **0.07%**, because that baseline additionally still
  shows the pre-rename `"OvertoneGenerator"`. Deliberately **not** re-approved: approving would bake
  in the older, unexplained difference along with the intended one. Explain the 0.06% first, then
  re-approve once.
- **`unittest --filter <x>` exits 0 when `<x>` matches no suite (found 2026-08-20).** Verified:
  `--filter Core` — the plausible guess, since `Core`/`Graphics`/`Generate` are the categories the
  test classes actually carry — runs zero suites, prints "All tests passed." and exits 0. That is a
  false green in the one tool this chapter exists to make trustworthy. Not fixed in 1.1 to keep the
  step scoped; the fix is in `Main.cpp`'s `runUnitTests()`: when `--filter` is given and
  `getTestsWithName()` is empty, report the unmatched name and return 1. Same family as Chapter 2.2's
  ruling that a name matching nothing (or matching ambiguously) is an error, never a silent pass.
- **`run_screenshot_tests.py` and `run_null_tests.py` cite a plan path that has moved.** Both
  docstrings point at `docs/plans/2026-07-04_testing-system.md` (§6 / §5); that file now lives in
  `docs_old/plans/`. Harmless today, but it is a stale citation of exactly the kind the
  "comments are standalone" convention exists to prevent — and `check_doc_links.py` (step 1.2) will
  not catch it, since it only sweeps `docs/`. `run_unit_tests.py` deliberately cites no path.
- **`build_debug_tests.py`'s docstring said `run_unit_tests.py` was still "(later)".** Now stale in
  the opposite direction; not touched in the 1.1 commit to keep it scoped, worth a one-line fix.
