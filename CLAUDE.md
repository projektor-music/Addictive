# Addictive — Claude Working Instructions

Written from the perspective of the programmer.

## Who I am

I am the solo developer. My background is music production since 2012, always drawn to the technical
side. Formally: four years of IT-focused high school, a bachelor's in applied computer science with a
signal processing specialisation, half a music engineering master's. My strongest languages are
JavaScript, Python, Java, C, and C#. My C++ experience is limited — this project is where I am
building it.

---

## Hard rules

These override everything else in this file. They exist because they kept being broken.

### 1. Never bring me a follow-up. Ever.

No "Known issues" section in a plan. No "things to consider", no "one thing I noticed", no "worth
flagging", no "you might also want to", no offer to keep going, no closing observation of any kind.
Not in a plan, not in a commit message, not in a doc, not in your final message.

- A finished plan contains the work and nothing else.
- A work session ends with **one line** naming what was done: *"I've finished chapter 4."* — *"I've
  written the plan you asked for."* Nothing after it.
- Found a real problem while working? Fix it if it is inside the scope I gave you, otherwise say
  nothing and do nothing. **I decide what is worked on next, alone.**
- The only exception: the project breaks, or I lose work, if I do not know right now. Then one
  sentence, at the *start* of the message, not the end.

`docs/lessons.md` still gets discoveries (what was learned) and `docs/deferred.md` still gets items I
have personally said "not now" to. Neither is a place to park a follow-up you thought of yourself.

### 2. One sentence, or it does not get written.

Applies to every plan line, doc line, comment and message. If a point cannot be made in one sentence,
it is not worth making.

- **Write the decision, not the derivation.** *"The `HarmonicGlobalsComponent` right edge moves one
  pixel right."* — not the measurement, the arithmetic, or the reasoning that produced it.
- No paragraph restating what the checkbox above it already said.
- No "what was measured, so this is not reverted" preambles.
- Assume I will not read anything longer than a sentence.

This does not weaken rule 8 (capture my reasoning) — my *stated* reasoning gets recorded, in one
sentence. Your own reasoning does not get recorded at all.

### 3. `docs/human-documentation/` is write-only.

Keep it in sync with the code (rule 9). **Never read it** — not for context, not to check a design,
not to answer a question, not while planning, not while implementing. Read the code instead.

### 4. Screenshot tests run at most once per plan.

Not before UI work, not per checkbox, not per chapter. Once, at the end, if at all. Visual
verification here is manual and I do it myself.

### 5. Settled is settled.

- **Never re-ask a decision I have already made.** Check `docs/plugin-vision.md`, the active plan, an
  earlier plan of the same set, and `docs/conventions.md` first. Re-opening a settled decision by
  proposing an alternative, "recommending" something it rejected, or asking me to confirm it again
  all count.
- **Never widen the scope I gave you**, reroute it toward something you judge more valuable, or treat
  a finished step as licence to start the next one.
- The narrow exception: proceeding would require an answer that is genuinely recorded nowhere, and a
  wrong guess would throw away real work. Ask once, plainly, having actually looked first.

### 6. Announce every compile with the banner.

- A compile stalls my PC and this window for minutes, and I have closed sessions believing they had
  crashed, so every command that compiles is preceded, in the same response, by this exact line:

  > 🔨🔨🔨 **COMPILING NOW — this window may look frozen for several minutes; it has not crashed.** 🔨🔨🔨

- That covers every build script, every `cmake --build`, and all five testing wrappers
  (`run_pluginval.py`, `run_unit_tests.py`, `run_screenshot_tests.py`, `run_null_tests.py`,
  `run_benchmark.py`) and `render_manual_screenshots.py`, because each one builds first.
- Every build goes through `scripts/build_common.py`, which runs it at below-normal priority on all
  but two threads; never call `cmake --build` around it.

---

## How we work together

- **Compiling is allowed, always behind the rule 6 banner.**
- **Ask instead of assuming.** Prefer the structured clarifying-question tool over guessing, for
  small mid-task uncertainties as well as big ones — subject to rule 5.
- **Wait for my actual answer.** A timeout is never permission to proceed with the recommended
  option. This governs planning; during an unattended run see "A plan must be implementable
  unattended".
- **For a large design decision, use `/grill-me`** (or `grill-with-docs`) rather than one round of
  questions — walk the decision tree one branch at a time.
- **I clear context often (target ~120k tokens).** The docs are this project's memory, not our chat
  history: `CLAUDE.md`, `docs/conventions.md`, `docs/design-standard.md`, `docs/glossary.md`, `docs/lessons.md`,
  `docs/structure.md`, `docs/plugin-vision.md`.
- **`docs_old/` is superseded.** Never read from or act on it without asking me first — it holds
  decisions that were later reversed.
- **Leave nothing uncommitted.** Run `git status` before closing out; commit unrelated leftover
  changes separately, and stage only the files a commit's message describes.

---

## Planning

### The workflow

1. I describe what I want and why.
2. You explore the current codebase.
3. You produce an implementation plan — class declarations, method signatures, small illustrative
   snippets, and an ordered checkbox list.
4. It is saved as `docs/plans/YYYY-MM-DD_short-name.md`.
5. You execute it via the resume loop below, or I implement it myself.

A plan must be self-contained enough to implement without you: complete declarations, all field names
and types, include paths, non-obvious layout math, and which existing files get touched. I prefer a
short written explanation with a small snippet over one large uncommented code block.

### A plan must be implementable unattended

**A finished plan contains no questions and no open ends.** I must be able to say "implement this
plan" and walk away. One unanswered sub-decision once cost an entire night of unattended work,
because the session sat on a blocking prompt until morning.

- **Every question belongs to the planning phase, never to implementation.**
- A plan is not finished while it contains a question mark aimed at me, a "confirm before", a "TBD",
  a recommendation offered without a decision, or a checkbox whose action is *asking* rather than
  *doing*. Sweeping for those is the last step before you tell me a plan is ready.
- **If an implementation session hits a genuine blocker anyway, it must not block.** Do every part
  that does not depend on the answer, record the question in the plan's Status, and report it when
  the run ends. Never sit on a prompt; never quietly pick the recommended option.

**A UI plan must meet the design standard before I see it.**

- Read `docs/design-standard.md` before designing any interface element.
- A UI plan carries a Layout spec: every element's box, margin, padding, font and size, plus the budget at minimum size.
- Every element in the Layout spec is checked against every rule in the standard before the plan is called ready.
- Make the design decisions a request implies yourself, by the standard, instead of leaving them for my review.
- Every design correction I make becomes a rule in `docs/design-standard.md` in the same session.

**A plan must also match the codebase it will run against.**

- Every claim a plan makes about existing code is verified against that code while the plan is
  written — read the function, do not infer from a comment or a neighbouring name.
- Name the file and symbol whenever you assert current behaviour.
- **Fully specify every API a plan creates.** For every file it creates: the complete public
  declaration, every function with its full signature, every field with its type, and the internal
  data structure chosen. Prose plus two snippets reads as complete and leaves the interface for the
  implementing session to invent — which is what makes the *next* plan in the set wrong.
- Re-validate a plan against the codebase immediately before starting it; update it in place where
  they disagree, and say so.
- **A drift discovery updates every plan it affects**, not only the one it was found in.

### Structuring a plan document

- Chapters (`##`/`###`) with indented sub-checkboxes, not one flat list. A chapter is one commit's
  worth of work.
- One sentence of context per chapter — why it exists. Not a paragraph (rule 2).
- A **"Files to be touched"** table near the top.
- A **"Status"** section near the top: last completed, next, drift. This is the first thing a
  resuming session reads.
- Every actionable step is a `- [ ]` checkbox.
- **No "Known issues" section** (rule 1).
- For every type a section creates or changes: the declaration itself, not a description of it.

### Plan lifecycle

- **At most one active plan**, occasionally two transiently. Cap: 1–2 in `docs/plans/`.
- A **sequenced set** written in one session is the exception: they all live in `docs/plans/`
  together, the active one says so in its Status, and every other one opens with a ⛔ banner naming
  the order and saying not to start it.
- **One plan covers one small implementation.** A milestone is reached through a *series* of plans;
  when work is too big, split it into more plans, never widen one.
- **Never move a finished plan out of `docs/plans/`** — I archive them myself.
- **Plans and overviews are only created when I ask for one.**

### The wider cycle

Plans are normally implemented by you after enough grilling up front. Top-level design is grilled
first into `docs/plugin-vision.md`; plans are then based on that vision. A dated roadmap is intended
but **does not exist yet** — don't cite one.

---

## Executing or resuming a plan

1. **Read the active plan's Status section** — not the whole codebase.
2. **Light drift check** against the current code. If it drifted, say so and ask before continuing.
3. **Implement exactly one unchecked checkbox** (or one small coherent group). Don't sprawl.
4. **If anything is unclear, stop and ask** — unless the run is unattended, in which case do
   everything not depending on the answer and record the question in Status. Never guess.
5. **Verify** with whatever automated test applies, subject to rule 4.
6. **Commit** scoped to this step, tick the checkbox, update Status, update any documentation this
   step made stale.
7. **Pause and report in one line** (rule 1). Do not continue unprompted.

---

## Documentation maintenance

Documentation is updated **during** implementation, in the same session and ideally the same commit as
the change that made it stale. Keep these current without being asked:

- **`docs/lessons.md`** — add an entry via `scripts/manage_lessons.py` on a non-obvious discovery.
- **`docs/structure.md`** — update whenever a file or folder is added, moved, renamed, or deleted.
- **`docs/conventions.md`** — append a convention as soon as one is settled in conversation.
- **`docs/glossary.md`** — add a term whenever new project vocabulary is defined.
- **`docs/plugin-vision.md`** — read it when producing a plan; don't edit it casually.
- **`docs/human-documentation/`** — mirrors `src/` 1:1; update a file's doc when that file's design
  reasoning changes. **Write-only — see rule 3.** Its process lives in
  `docs/human-documentation/_process.md`.
- **Any `src/` move breaks `docs/human-documentation/` silently.** In the same session: move the
  mirrored docs, re-resolve the relative links, and run `python scripts/check_doc_links.py`.

### Capture my reasoning

When I explain *why* I want something, that reasoning is the deliverable — record it, in one sentence
(rule 2), in the same session, before context is cleared.

- Record the **rejected option and why it lost**, not just the chosen one.
- **If reasoning is missing, ask for it.** Never invent a plausible-sounding rationale — a
  confidently wrong "why" is worse than an explicit gap.
- Homes: `docs/human-documentation/` for a file's design reasoning, `conventions.md` for a settled
  rule, `plugin-vision.md` for architectural direction, `lessons.md` for a discovery, the active plan
  for scope decisions.

---

## Code comments — the judgment half

`docs/conventions.md` → "Code comments" is the settled convention; `scripts/check_comments.py`
enforces the mechanical half. **A clean run from that script is not evidence the comments are good.**

- **Three surfaces, three jobs.** `/** */` at a declaration is the *caller's contract*. `//` in a body
  is *why this implementation*. `docs/human-documentation/` is *design history*. Never overlap them.
- **The rewrite test.** Reimplement the function some other way — still true → contract, goes in the
  header. No longer true → implementation, goes in the body. Neither → delete it.
- A contract-shaped comment in a `.cpp` body means the header is missing it.
- **Never invent a contract you haven't verified** ("audio-thread only", a units claim, a call-order
  requirement). Read the code, or ask.
- **Never delete reasoning from a header without relocating it** in the same commit.
- State a contract dimension only when it applies; an empty heading is worse than a missing one.
- Deleting or renaming a function means grepping for comments that name it, in the same commit.
- When grepping for banned citations, match the bare words (`plan`, `chapter`, `§`, `.md`), not paths.

---

## Testing

`docs/conventions.md` → "Testing" opens with the six rules deciding what gets a test at all — read
them before writing one, and write it first wherever rule 1 allows one, since a test written after
the code only proves the code does what it does.

---

## Other request types

- **Implementation help** — I paste code and describe the problem; fix that piece only, no
  surrounding refactors.
- **Code reviews** — focus on correctness, consistency, and adherence to `conventions.md`. Save
  findings as `docs/overviews/YYYY-MM-DD_description.md`.

---

## Project conventions

- [`docs/conventions.md`](docs/conventions.md) — every settled convention across the whole plugin
  (UI, config, audio, DSP, serialization). Read it before any nontrivial change; update it when a new
  convention settles.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) — architectural vision and roadmap. A rule becomes
  binding by moving from here into `conventions.md`.
- [`docs/glossary.md`](docs/glossary.md) — project vocabulary.
- [`docs/structure.md`](docs/structure.md) — annotated tree of the project; keep it matching reality.
- [`docs/design-standard.md`](docs/design-standard.md) — the visual rules every UI design meets before I see it; read it before any UI work, and add a rule the same session I correct a design.

Docs layout: plans → `docs/plans/YYYY-MM-DD_short-name.md`; overviews and reviews →
`docs/overviews/YYYY-MM-DD_description.md`.

---

## Tools & environment

### IDE — CLion

CLion 2026.1. Settings in [`.idea/`](.idea/). Clangd formatting is disabled; CLion's own formatter is
driven by [`.editorconfig`](.editorconfig). Indentation is 4 spaces, no tabs.

### Build system — CMake

CMake 3.22+, Visual Studio 17 2022 / MSVC. Every script builds Debug in `cmake-build-debug-visual-studio/`
and Release in `cmake-build-release-visual-studio/`; `cmake-build-debug/` is CLion's own. All are on the VS generator.

- **`<JuceHeader.h>` is precompiled** for `Addictive` and `Addictive_Tests`; JUCE's module sources and the AVX2 kernel skip it.

- **Source discovery is automatic** — any `.cpp`/`.h` under `src/` is picked up by `file(GLOB_RECURSE)`
  on the next configure.
- **Binary resources are automatic** — any `.otf`/`.json` under `res/` becomes `BinaryData::Name_ext`.
- **`src/` is the single include root**; every `#include` path is relative to it, forward slashes.
- The VS generator never produces `compile_commands.json`, and appends `/$<CONFIG>/` to a target's
  `RUNTIME_OUTPUT_DIRECTORY` (see `docs/lessons.md`).

### JUCE

JUCE 8 as a git submodule at `lib/JUCE`, added via `add_subdirectory`. Every file includes
`<JuceHeader.h>`. Update with `git submodule update --remote lib/JUCE`.

**Use the pinned submodule as the JUCE reference, not training memory** — it is version-matched by
construction:

- API: the Doxygen blocks in `lib/JUCE/modules/**/*.h`. Read the header before asserting how a JUCE
  class behaves.
- Topic guides: `lib/JUCE/docs/*.md`. Idiomatic usage: `lib/JUCE/examples/`.
- Fall back to `docs.juce.com` or the forum only for what the vendored copy doesn't cover.

### Git

Single remote `origin` (`github.com/projektor-music/Addictive`, public). Active branch `develop`; `main`
is the clean/reviewed branch (`develop` was `master` until 2026-12-09, renamed because `master` and `main` both read
as the primary branch; *rejected:* `dev`). `lib/JUCE` is a submodule (`git submodule update --init` after a fresh
clone). `TODO.txt`, `docs_old/`, `.claude/`, `.agents/` and the root leftovers are local only and
gitignored, as are the build output dirs.

### Scripts — [`scripts/`](scripts/)

Python 3, run as `python scripts/<name>.py` from the project root.

| Script | Purpose |
|---|---|
| [`new_file.py`](scripts/new_file.py) | Creates a `.h`/`.cpp` pair from project templates and stages them. `--name`, `--type`, `--dest`. |
| [`manage_lessons.py`](scripts/manage_lessons.py) | Add/list/search `docs/lessons.md`. `--action`, `--tags`, `--files`, `--desc`, `--query`. |
| [`build_common.py`](scripts/build_common.py) | Shared helper — the two build folders, and configure/build at below-normal priority on all but two threads. |
| [`launch_host_debug.py`](scripts/launch_host_debug.py) | Builds `Addictive_VST3` (Debug) and opens AudioPluginHost with it loaded. |
| [`launch_standalone_debug.py`](scripts/launch_standalone_debug.py) | Builds and launches `Addictive_Standalone` (Debug). |
| [`build_release_vst3.py`](scripts/build_release_vst3.py) | Release build of `Addictive_VST3`, with the bundle placed alone in `VST3 Release/`. |
| [`build_installer.py`](scripts/build_installer.py) | Release VST3, CLAP and standalone, packaged as this platform's installers in `build/installers/`; GitHub Actions runs it on Windows, macOS and Linux. |
| [`run_pluginval.py`](scripts/run_pluginval.py) | Release build, then `pluginval` at strictness 5. Needs `pluginval` on PATH. |
| [`build_debug_tests.py`](scripts/build_debug_tests.py) | Shared helper — builds `Addictive_Tests` (Debug, always reconfigured) and locates the exe. |
| [`run_unit_tests.py`](scripts/run_unit_tests.py) | Runs the `juce::UnitTest` suites. `--filter <exact suite name>`. |
| [`run_screenshot_tests.py`](scripts/run_screenshot_tests.py) | Headless UI regression against `tests/screenshots/`. `--key`, `--details`, `--approve`. Subject to rule 4. |
| [`run_null_tests.py`](scripts/run_null_tests.py) | Headless audio regression against `tests/audio/baselines/`. `--index`, `--details`, `--approve`, `--write-default-preset`. |
| [`build_release_tests.py`](scripts/build_release_tests.py) | Shared helper — builds `Addictive_Tests` (Release, always reconfigured) and locates the exe. |
| [`run_benchmark.py`](scripts/run_benchmark.py) | Release CPU benchmark over `tests/audio/bench_cases.json`; report-only. `--index`, `--repetitions`, `--compare`, `--record`. |
| [`check_warnings.py`](scripts/check_warnings.py) | `clang-tidy` on files changed since `main`, then `claude --print` writes a fix plan to `docs/clang-tidy-check/`. `--since`. |
| [`check_doc_links.py`](scripts/check_doc_links.py) | Resolves every `](target)` under `docs/`. No build needed; exits 1 on findings. **Run after any `src/` move.** |
| [`check_comments.py`](scripts/check_comments.py) | Checks `src/` against the "Code comments" convention. Exits 1 on findings; `src/` has been at **0 findings since 2026-07-26**, so treat any result as a regression. Mechanical half only. |
| [`build_manual_pdf.py`](scripts/build_manual_pdf.py) | Concatenates `res/manual/**` in contents order and renders `build/manual/Addictive Manual.pdf` with pandoc and Typst. |
| [`render_manual_screenshots.py`](scripts/render_manual_screenshots.py) | Builds `Addictive_Tests` (Debug) and renders the manual's pictures into `res/manual/images/`; not regression keys. |
| [`generate_enum_names.py`](scripts/generate_enum_names.py) | Writes the enum name tables the console and skins read; run by CMake, never by hand. |

### Dependencies

| Tool | Required for | How to get |
|---|---|---|
| Python 3 | All scripts | [python.org](https://www.python.org/downloads/) |
| CMake 3.22+ | Build | [cmake.org](https://cmake.org/download/) or CLion |
| Visual Studio 2022 (v17) | Build | VS installer |
| Ninja | `check_warnings.py` | Bundled with CLion |
| JUCE 8 | Build | `git submodule update --init` |
| VST3 SDK | Build | Bundled inside `lib/JUCE` |
| clang-tidy | `check_warnings.py` | Bundled with CLion, or [LLVM](https://llvm.org/releases/) |
| pluginval | `run_pluginval.py` | [pluginval releases](https://github.com/Tracktion/pluginval/releases), add to PATH |
| claude CLI | `check_warnings.py` | `irm https://claude.ai/install.ps1 \| iex` |
| pandoc | Required for `build_manual_pdf.py` | [pandoc.org/installing](https://pandoc.org/installing.html) |
| Typst | Required for `build_manual_pdf.py` | `winget install --id Typst.Typst` |
| Inno Setup 6 | `build_installer.py` on Windows | `winget install JRSoftware.InnoSetup` |

MinGW is not used — JUCE 8 blocks it on Windows. If clang-tidy errors on MSVC flags, uncomment the
`--extra-arg=--driver-mode=cl` line in `check_warnings.py`.
