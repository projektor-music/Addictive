# Human-readable documentation process

Living reference for the per-file design-reasoning docs under this folder.
This is a **recurring process** — every time a new part of `src/` gets this
treatment, it follows what's written here. Update this file directly when the
process itself changes; it is not a dated snapshot. (The grilling session
that originated this process is archived at
`docs/plans/2026-07-04_human-documentation-system.md`.)

`CLAUDE.md`'s "Documentation maintenance" section points here for details —
keep that pointer in mind if this file is ever renamed or restructured.

---

## Root & mirroring

- Doc root: `docs/human-documentation/` — **renamed from `human documentation/` (with a space) on
  2026-07-25**, when every link in the tree became project-root-relative (see "Linking" below). A
  root-relative target names its own containing folders, and a raw space inside a markdown link
  destination breaks it in most parsers; the rename removes that failure mode permanently instead of
  papering over it with `%20`. `docs/conventions.md`'s folder-naming rule was reversed to match.
  Mirroring the **repo root** 1:1,
  including the `src/` segment itself — e.g.
  `src/Graphics/Components/HeaderComponent.{h,cpp}` →
  `docs/human-documentation/src/Graphics/Components/HeaderComponent.md`.
  Nesting under `src/` here (rather than dropping straight to `Graphics/`)
  means documenting a different top-level source folder later (e.g.
  `src/Generators/`) needs no restructuring — it just becomes a sibling of
  `src/Graphics/` under the same mirrored root.
- `src/Graphics/` **coverage** (every `.h`/`.cpp` pair under `Components/`, `Configs/`, and `Units/`
  has a doc, plus all applicable `_module.md`s) has been complete since 2026-07-04 — but that flat
  "complete" claim went stale within two days and sat wrong for ~3 weeks (see the drift note below), so
  the status is now tracked more precisely:
  - **Mirror restored (2026-07-23):** `Components/` mirrors its source subfolders 1:1 —
    `General/`, `Interactive/`, `InteractiveSlider/`, `Viewport/` — with the four **base-class docs**
    (`BaseComponent`, `BaseInteractiveComponent`, `BaseInteractiveSliderComponent`,
    `BaseViewportComponent`) at the `Components/` root, matching `src/`. These four classes are the
    folder's architectural spine (every component/unit inherits from one) and were undocumented until
    Chapter 2 of `docs/plans/2026-07-17_codebase-cleanup.md`.
  - **History & evolution sections** (the template's required chapter, added 2026-07-23): **done** for
    the four base-class docs and all 11 component docs. **Still owed to finish the whole `src/Graphics/`
    history:** the `Configs/`/`Units/` per-file docs and `Graphics/_module.md` itself (percentage→FlexBox
    layout + the `BaseUIComponent` ancestry) — none of those carry a History section yet.
  - **Drift lesson:** the original one-line "complete as of 2026-07-04" claim silently went stale — a
    2026-07-06 `Components/` split into subfolders (`efa8156`) left the docs flat, breaking the mirror
    and 22 `**Source**:` links, and eight component docs predated their source's last change — none of
    which any test or compiler surfaces. A doc's own claim to be current is not evidence; re-run the
    link-existence check (below) after any source-folder move.
- **`src/Core/` — WRITTEN 2026-07-25.** Full mirror: `_module.md`, `Managers/_module.md`, and per-file
  docs for `ColorManager`, `FontManager`, `GlobalScaleManager`, `UserSettingsManager`, `JsonFileLoader`,
  `ParameterRegistry`, `ParameterConfigs`, `PresetSerializer`, `Constants`, `Cordic`. All carry a
  **History & evolution** section. `FileHandling/`, `Parameters/`, `Serialization/` and `Util/` got **no**
  module doc — each holds one or two files with no shared pattern to factor out, per the "created as work
  reaches them" rule below.
  - **Both `[ENRICH FROM CHATGPT EXPORT]` gaps are now CLOSED (2026-07-25)** — the export landed and was
    triaged rather than transferred. *Why the root Managers are singletons*: the developer described
    `getInstance()` from the requirement and asked what the pattern was **called** (2025-10-26); the name
    came from the assistant, the architecture did not — so the posture has no design argument behind it.
    *How binding the modular-engine architecture became*: **principles yes, interface no** — two of six
    proposed functions survived, both with changed signatures. Findings are **inlined** into
    `Core/_module.md`, `Core/Managers/_module.md`, `PluginProcessor.md` and `OvertoneEngine.md`; the
    triage itself is `docs/extra/2026-07-25_chatgpt-export-triage.md`, which is **volatile scratch and may
    be deleted** — nothing depends on it.
  - **Method worth reusing:** the export was 427 conversations, only **47** carrying any JUCE/DSP marker
    and roughly **6** holding real design history. Filter by domain markers (`JUCE`, `APVTS`,
    `processBlock`, …), not by "C++"; then read the developer's *own* messages first — his questions
    reveal what was already decided before the answer arrived, which is exactly what distinguishes a
    consulted source from a followed one.
- **`src/Generators/OvertoneGenerator/` — WRITTEN 2026-07-25.** `_module.md` plus `OvertoneComponent`,
  `OvertoneEngine`, `TuningPanelComponent`, and `Units/HarmonicEditor`. Sourced from the mechanical
  reconstruction and the grill transcript (`docs/extra/2026-07-25_generators-history-grill.md`), inlined so
  the docs stand alone.
- **`src/Tests/` — WRITTEN 2026-07-25, and it is the first folder documented *non*-uniformly.**
  `_module.md` plus per-file docs for `Main.cpp`, `ScreenshotTestRunner`, `NullTestRunner` — and
  **deliberately no per-file docs for the 10 `*Tests.cpp`** under `UnitTests/`. The reasoning is in that
  module doc's scope note; the short version is that a doc for a 28-line one-assertion test would be longer
  than the test, and where a test file *is* the best statement of a component's contract, that belongs next
  to the component rather than in a parallel file that decays when a `beginTest` name changes. Per-test
  reasoning lives as a **catalogue inside `_module.md`** instead.
- **`scripts/` — WRITTEN 2026-07-25, and the first folder outside `src/`.** This is the mirroring rule's
  "repo root, not just `src/`" clause finally being used: `docs/human-documentation/scripts/` sits as a
  sibling of `src/`, not under it. `_module.md` plus per-file docs for `new_file.py`, `check_warnings.py`
  and `build_debug_tests.py`; the other seven scripts are catalogued in the module doc. Applied the same
  reasoning-density rule as `src/Tests/` — two scripts are 76% of the folder.
- **Root plugin files — WRITTEN 2026-07-25.** `PluginProcessor.md`, `PluginEditor.md`, `PluginEntry.md`,
  placed **directly at `docs/human-documentation/src/`** (no subfolder, mirroring their source location).
  **No `src/_module.md` was created** — with four well-documented subfolders and three root files, it would
  be a table of contents; the root-level architecture (the conductor/engine split, Editor-talks-only-to-APVTS)
  lives in `PluginProcessor.md`, which is the class it describes.
- **✅ Every folder is now covered: `src/Graphics/`, `src/Core/`, `src/Generators/`, `src/Tests/`,
  `scripts/`, and the root plugin files.** What remains for the documentation system is not new folders but
  the plan's own late passes — a correction pass, the ChatGPT-export triage grill, and the two-part link
  pass (see `docs/plans/2026-07-17_codebase-cleanup.md` §2.2).
- **`## Source files` chapter — COMPLETE 2026-07-25.** All **56** docs that carried a `**Source**:` line
  inside `## Related docs` had it moved to the trailing chapter, and the **Related** half was then
  populated across **63 docs** — including the 9 `_module.md`s, which gained a Related-only chapter
  (they document a folder, so they have no "Documents" half). `## Related docs` is documentation-only
  throughout.
- **Missing-link sweep — DONE 2026-07-25.** **310 inline links added** across the tree, linking the first
  backticked mention of every class/file that has a doc. Tree total went from 693 to **1592 link targets,
  0 problems.**
- **Link-check note:** every link in the tree was converted to project-root-relative on 2026-07-25
  (see "Linking" below) — **691 targets rewritten across 65 files**. A clean run is now **0 broken and
  0 exceptions**: the illustrative placeholders that used to be permanently "broken" are gone, because
  this file's examples are now fenced code blocks rather than live links. Anything the check reports
  is real.

## Granularity

- **One doc per source file** (or per `.h`/`.cpp` pair when they're always
  edited together, which is the norm in this codebase) — not one doc per
  component-plus-config. A `Component` and its paired `Config` get **two
  separate doc files** in their two separate mirrored locations, even though
  they describe one conceptual widget. Cross-link between them where the
  reasoning overlaps (e.g. a config doc linking to its component's doc for
  behavioral context).
- **Exception for infrastructure files**: `ConfigFactory.h/.cpp` and
  `ConfigKeys.h` still get their own per-file docs (`ConfigFactory.md`,
  `ConfigKeys.md`) even though they're also the subject of `Configs/_module.md`
  — the module doc covers *the pattern as applied to every config*, the
  per-file docs cover *why the factory/keys system itself is built this way*
  (singleton, map-per-type, alphabetical-order convention, etc).

## Module docs (avoiding repetition)

Architecture shared across many files (e.g. "every component resolves its
config from a key via `ConfigFactory`") does **not** get restated in every
per-file doc — that would duplicate the same paragraph across dozens of files
that then all go stale together. Instead:

- Each meaningful subsystem gets a **module doc**: `_module.md`, placed at
  that subsystem's folder root.
- Module docs for `src/Graphics/` (created as work reaches them; not all
  speculatively upfront):
  - `.../src/Graphics/_module.md` — the "graphics library built on top of
    JUCE" framing; what problem the whole folder solves.
  - `.../src/Graphics/Configs/_module.md` — the key + `ConfigFactory` pattern
    as it applies to every config.
  - `.../src/Graphics/Configs/Components/_module.md` and/or `.../Units/_module.md`
    — only if a real sub-pattern emerges that's distinct from the general
    `Configs/_module.md` story.
  - `.../src/Graphics/Units/_module.md` — reasoning specific to composite
    Units (built from multiple Components + Configs).
- A per-file doc's **Design reasoning** section covers only what's specific or
  unusual about *that file*. Shared architecture is a one-line link up to the
  relevant `_module.md` (or to `docs/conventions.md`, when the shared
  reasoning is already captured there).

## Linking (settled 2026-07-25 — supersedes the previous scheme)

The single rule: **every link target is a path from the project root**, and nothing else.

```markdown
[`docs/conventions.md`](docs/conventions.md)                          ✅
[`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h) ✅
[`../../conventions.md`](../../conventions.md)                         ❌ file-relative
[`/docs/conventions.md`](/docs/conventions.md)                         ❌ leading slash
```

- **Why root-relative — read this tree in Obsidian.** The project root doubles as the Obsidian vault
  root (`.obsidian/` at the repo root, gitignored), and Obsidian resolves vault-root-relative paths,
  so these links navigate correctly there. Confirmed by the developer 2026-07-25.
- **⚠ CLion's markdown preview does not resolve them — known and accepted.** An earlier draft of this
  section asserted the opposite (that root-relative was the form CLion wanted); **that was wrong**,
  and testing after the conversion disproved it. Neither link form works in CLion's preview. **The
  honest cost:** the `## Source files` chapter is least useful in the reader that does work —
  Obsidian follows doc-to-doc links but won't usefully open a `.h`/`.cpp`, while CLion could open the
  source file and won't follow the link. **Do not revert toward CLion on an untested hunch** — the
  last one cost a whole-tree rewrite.
- **What it replaced, and why that lost — a reason independent of any renderer:** the previous
  convention paired a root-relative *label* with a file-relative *target*, and its depth was
  hand-counted per doc — five `../` from `src/Core/Managers/`, six from
  `src/Graphics/Components/General/` — so copying a link between docs of different depths broke it
  invisibly. That is the mechanism behind the 22-broken-link incident of 2026-07-06, and behind the
  fact that this file's own worked example was wrong (five where it needed six) for three weeks.
  Root-relative paths are **identical from every doc**, so copying one is now the *safe* operation
  rather than the dangerous one. This benefit holds whichever reader you use.
- **A path-shaped label matches its target exactly** — backticked, full path, same on both sides.
  Labels woven into a sentence stay prose (`this is why [`JsonFileLoader`](docs/human-documentation/src/Core/FileHandling/JsonFileLoader.md)
  deliberately does not log`); only labels that *are* a path get normalized. A stale `../../` label
  misleads exactly as much as a stale target.
- **Body prose links to documentation; source files live in one trailing chapter.** See the template
  below. Backticked terms in the body — class names, file names — should link to the doc that
  explains them wherever one exists; an unlinked backticked term that *has* a doc is a miss, not a
  style choice.
- **Link the first occurrence per doc, not every occurrence.** A class named twelve times becomes
  twelve identical links otherwise, which reads as noise and buries the links that matter. The first
  mention in the body carries the link; later mentions stay plain backticks. Two exclusions: don't
  link a doc to **itself**, and don't add an inline link when **the same target is already linked on
  that line** (a "see `X.md`" reference at the end of a sentence already covers the term at its
  start).
- **`## Related docs` at the top does not suppress a prose link below it.** The two serve different
  purposes — one is a navigation header, the other is a term the reader hits mid-sentence.
- **`_module` is not linkable as a term.** Nine docs share that filename, so a bare `` `_module` ``
  cannot identify one; link module docs by their full path instead.
- **Glossary terms cannot be anchor-linked.** `docs/glossary.md` defines terms as **bold text**, not
  headings, so there is no `#anchor` to target — a link can only reach the file as a whole. Linking
  every glossary term to the whole glossary was judged noise and deliberately skipped; link it only
  where the term is genuinely the subject of the sentence.
- **Verifying a linking pass** — existence alone is not enough, and this is established rather than
  theoretical. A 2026-07-25 check reported the whole tree "0 broken" while the developer was looking
  at links that did not work. Check all three:
  1. every `](target)` resolves against the filesystem, **case-exactly** (Windows is
     case-insensitive and hides mismatches that break on GitHub);
  2. no target contains a **raw space**;
  3. no target starts with `.` or `/`.

## Per-file doc template

Sections, in this order (Related docs first for quick navigation, Source files last):

```markdown
# <FileName>

## Related docs
Links to **documentation only** — the relevant `_module.md`(s), `docs/conventions.md` section(s),
`docs/glossary.md` term(s), and the sibling Component/Config doc. Real markdown links with
root-relative targets, never plain backtick-styled path text, so the whole tree is click-through
navigable. Source files do **not** appear here; they have their own chapter at the bottom.

## Role
One line: what this file is for in the system.

## Design reasoning
Why this file is built this way — alternatives considered/rejected,
constraints that shaped it. File-specific only; shared architecture is a link
up to a module doc, not restated here.

## History & evolution
**The most important section in this document.** The chronological record of
how this file got to its current shape: each significant design change or
refactor, in order, with *why the previous implementation was abandoned and
why its replacement was preferred*. A decision is only fully captured when
the discarded option and its failure mode are captured alongside it — "we do
A" is far weaker than "we did B until C broke, so we moved to A," because
only the second stops a future session from re-proposing B.

Scope explicitly predates this git repository (first commit 2026-06-26) and
the adoption of Claude Code — the project's earlier life, including the
pre-CMake/Projucer era and the old GitHub repo, is in scope where it shaped
what exists now.

Sourcing, in order of reliability: the developer's own recollection (via a
grilling session — the primary source, and the only source for anything
predating this repo), then `git log -p`/`git log --follow` for the current
repo's era, then the old repository's history. **Never infer a historical
"why" from the shape of the code** — a plausible-sounding invented rationale
is worse than an acknowledged gap, because it will be trusted. Mark unknowns
explicitly as unknown and ask.

## Open questions / friction with Plugin-vision
Anything about this file's current design that might need revisiting given a
planned future system in `docs/plugin-vision.md`. Empty/omitted if nothing
applies.

## Reference
Exhaustive: every public/private method and member on the file's class, one line each — not
just the notable ones. For a class with a nested private helper class (e.g.
`MenuDropdownComponent`'s `ListHolder`/`OutsideClickWatcher`), list the helper's own members too,
folded into the same section. Still skip restating what `conventions.md` already documents
generally (the bool-getter convention isn't re-explained per file, just followed). For a file
whose members are one mechanically-repeated pattern applied many times (e.g. `ConfigFactory`'s
14 get/set pairs, `ConfigKeys.h`'s enums with 60+ values in one), collapse to one line per
*pattern instance* (one line per config type; one line per enum type, not per enum value) rather
than enumerating every mechanical repetition — call this out explicitly in the section's intro
line so a reader knows the list is complete at that granularity, not truncated.

## Source files
**Always the last chapter.** Every source file this doc documents, mentions, or is closely related
to — one link each, root-relative. This is the doc's index into `src/`; the body above it links
only to other documentation. Two labelled halves, `.h` before `.cpp`:

**Documents this file:**
- the `.h`/`.cpp` pair this doc mirrors. Omitted in an `_module.md`, which mirrors a folder rather
  than one file — such a doc carries only the Related half.

**Related — source for files this doc refers to:**
- every other source file whose class/file name the body mentions.
```

Module docs (`_module.md`) use the same rough shape (Related docs, Role,
Design reasoning, Open questions, Reference-if-applicable) scaled up to
subsystem level instead of file level.

## Useful files to have open during a grilling session

Pull from these when drafting a file's doc and when forming questions to ask:

- **`docs/conventions.md`** — the established architecture/style rules; link
  to it instead of restating it.
- **`docs/structure.md`** — the folder structure of the project.
- **`docs/glossary.md`** — project vocabulary; link a term instead of
  redefining it inline.
- **`docs/lessons.md`** — non-obvious discoveries/decisions that may explain
  *why* a file looks the way it does.
- **`docs/plugin-vision.md`** — the forward-looking architecture doc. Read
  deliberately, not just as a citation source: this process doubles as a
  design-review pass, so a file's current shape that looks like it'll
  conflict with a planned future system is worth surfacing under that file's
  "Open questions" section.
- **`git log -p <file>`** — for original intent when the reasoning isn't
  obvious from the current shape of the code alone.

## How reasoning gets sourced

Per file, interactively:
1. Draft what can be inferred from the code itself, git history, and the
   useful files listed above.
2. Ask targeted questions to fill the actual reasoning gaps — Claude wasn't
   present for the original design decisions, so inference alone isn't
   trustworthy for the "why."
3. Cross-check against `docs/plugin-vision.md` deliberately (see above) and
   surface any friction found as an "Open questions" entry rather than
   silently documenting the status quo.

## Staying in sync

- Update a file's mirrored doc in the same session whenever that file's
  *design reasoning* changes (not mechanical edits) — see `CLAUDE.md`'s
  "Documentation maintenance" section.
- If a system is refactored for a particular reason, you should consider 
  prompting to update these docs.
- No automated staleness check — periodically spot-check whether a doc still
  matches its file when already working in that area, and flag drift.
- **Re-run the link check after any `src/` folder move or rename.** Because this
  doc tree mirrors `src/` 1:1 *and* links into it, a source-folder
  reorganization silently breaks both the mirror and every affected
  `](target)` link — no compiler error, no test failure. The 2026-07-06
  `Components/` split went unnoticed for ~3 weeks and left 22 broken links.
  Run all three assertions from "Linking" above, not just existence.
  - **What changed for the better on 2026-07-25:** under the old file-relative
    scheme, moving a doc changed its *own* depth and so invalidated every link
    it contained, even ones pointing at files that never moved. Root-relative
    targets are immune to that — only links naming the moved path need fixing,
    and they are greppable by the old path string.

## Scaffolding new files

Not implemented. `scripts/new_file.py` is **not** extended to stub out a doc
file. 

## Ordering of work (src/Graphics/)

1. `.../src/Graphics/_module.md` first.
2. Then subsystems in dependency order: **Components → Configs → Units**
   (Components are the most foundational/reused; Configs is the styling layer
   paired with them; Units are composites built from both).
3. Within `Components/`, the docs mirror the source subfolders 1:1 (restored
   2026-07-23 after the source split of `efa8156`): the four **base-class docs**
   sit at the `Components/` root, and the concrete widgets live under
   `General/` · `Interactive/` · `InteractiveSlider/` · `Viewport/`:

   ```
   Components/
     BaseComponent, BaseInteractiveComponent,
     BaseInteractiveSliderComponent, BaseViewportComponent   (root — the spine)
     General/            PanelComponent, HeaderComponent, TextLabelStaticComponent
     Interactive/        ButtonTextComponent, ButtonIconComponent,
                         TextLabelDraggableComponent, MenuDropdownComponent, MenuItemComponent
     InteractiveSlider/  BoxSliderHorizontalComponent, BoxSliderVerticalComponent
     Viewport/           ViewportHorizontalComponent
   ```

   File order still follows dependency order — a base class before its
   subclasses, base/container components before the things that nest inside
   them:

   ```
   BaseComponent → PanelComponent → HeaderComponent → ButtonTextComponent →
   ButtonIconComponent → TextLabelStaticComponent → BaseInteractiveComponent →
   TextLabelDraggableComponent → BaseInteractiveSliderComponent →
   BoxSliderHorizontalComponent → BoxSliderVerticalComponent →
   MenuDropdownComponent → MenuItemComponent → BaseViewportComponent →
   ViewportHorizontalComponent
   ```
4. Same approach (module doc first, then dependency-ordered files) applies
   when moving into `Configs/` and `Units/`, and into any sub-subsystem that
   turns out to need its own module doc.
5. When a different top-level `src/` folder starts getting this treatment
   later, add its ordering as a new section here rather than a new file.

## Ordering of work (src/Core/)

`Core/` is **not** a dependency chain the way `Graphics/` is — it is a bag of
largely independent systems (see `src/Core/_module.md`), so "foundational
first" barely applies. What ordering there is comes from *shared history*:
files whose stories are entangled were written together so the reversal
narratives stayed consistent across them.

1. `Core/_module.md` first — it establishes what Core *is* (and is not), which
   every per-file doc leans on instead of restating.
2. `Managers/` next, as one unit: `Managers/_module.md`, then `ColorManager` →
   `FontManager` → `GlobalScaleManager` → `UserSettingsManager`, immediately
   followed by `FileHandling/JsonFileLoader`. **These six are one story** — the
   2026-07-06 split and its 2026-07-12 reversal touch all of them, and
   `JsonFileLoader` only exists because of that reversal. Splitting them across
   sessions risks the two halves disagreeing.
3. Then the independent subsystems, in no forced order:
   `Parameters/ParameterRegistry` → `Parameters/ParameterConfigs` →
   `Serialization/PresetSerializer` → `Util/Constants` → `Util/Cordic`.
   (`ParameterRegistry` before `ParameterConfigs` only because the registry
   explains *why* the ID/range definitions are shaped as they are.)
4. **Only `Managers/` earned a module doc.** The other four subfolders hold one
   or two files each with no shared pattern to factor out — a module doc there
   would restate the per-file docs rather than lift anything out of them.

## Ordering of work (src/Generators/)

1. `OvertoneGenerator/_module.md` first, and write it deliberately as **"the
   additive generator — one oscillator type among several,"** not as "the
   oscillator panel." The folder currently fuses lane-level and type-level
   concerns; that fusion is transitional and every per-file doc refers back to
   this framing rather than re-arguing it.
2. Then, roughly outermost-inward, because each file's reasoning depends on the
   one above it: `OvertoneComponent` (the container, and the origin of the
   block/child layout contract) → `TuningPanelComponent` (one block, and the
   folder's clearest reversal) → `Units/HarmonicEditor` (the other block, and
   the folder's densest file) → `OvertoneEngine` (independent of all three; it
   shares only the parameter layer).
   - `OvertoneEngine` can equally be written first — it has **no** dependency on
     the UI files, only on `Core/Parameters/`. It is placed last here because
     the extraction story that shapes the three UI files is best told in order.
3. **A generator-local `Units/` folder is correct and deliberate**: `Graphics/`
   holds Units reusable across the plugin, a feature folder holds its own
   `Units/` for composites only that feature can use. Do not "fix" this by
   moving `HarmonicEditor` to `Graphics/Units/`.
4. **No `src/Generators/_module.md` was created.** With one generator type it
   would only duplicate `OvertoneGenerator/_module.md`; revisit when a second
   type or the lanes area exists.

## Ordering of work (src/Tests/)

**This folder breaks the one-doc-per-file rule, and that is the decision to
carry forward — not an exception made once.** Decided 2026-07-25 (see
`docs/extra/2026-07-25_tests-handling-grill.md`).

1. `Tests/_module.md` first, and it carries **more** than a normal module doc:
   the four testing systems and the triage rule between them, the
   design-derived vs bug-derived convention, **and a per-test catalogue** (one
   line per `*Tests.cpp`, with provenance). The catalogue is where per-test
   reasoning lives instead of in per-file docs.
2. Then the three harness files: `Main.md` → `ScreenshotTestRunner.md` →
   `NullTestRunner.md`. `Main` first because the other two are things it
   dispatches to; the two runners are independent of each other.
3. **No per-file docs for `UnitTests/*.cpp`.** Where one is genuinely the best
   spec of a component's contract, link to it **from that component's doc**
   (e.g. `BaseComponent.md` → `BaseComponentLayoutRowTests.cpp`).
4. **A fourth system has no source file here at all** — `pluginval` is an
   external binary plus `scripts/run_pluginval.py`. It is covered in
   `Tests/_module.md` anyway: the four systems are one subject, and splitting
   one out to mirror a thin wrapper would fragment the thing worth capturing.
5. **General principle this folder establishes:** a folder where files differ
   enormously in reasoning-density (here ~1146 lines of harness against
   28-line tests) should be documented by *reasoning*, not by file count.
   Check for that shape before starting any future folder.

## Ordering of work (scripts/)

**The first documented folder outside `src/`.** It mirrors as a *sibling* of
`src/` (`docs/human-documentation/scripts/`), which is the "repo root, not just
`src/`" clause of the mirroring rule being exercised for the first time — link
depths are one level shallower than the `src/...` docs as a result.

1. `scripts/_module.md` first. It carries the folder's shared reasoning — the
   three tiers, the defensive tool-discovery pattern, the Debug-vs-Release
   split, the **baseline-approval workflow** (which spans the scripts *and*
   the C++ runners, so it belongs to neither alone), and a catalogue of every
   script with one line each.
2. Then only the scripts with real depth: `new_file.py` (1142 lines),
   `check_warnings.py` (462), and `build_debug_tests.py` (72 — small, but
   shared infrastructure carrying two hard-won build lessons). The other seven
   are thin wrappers fully served by the catalogue.
3. **Sources, in order of usefulness:** the script docstrings themselves (this
   folder is unusually well self-documented), `docs/lessons.md`, commit
   messages, and the archived plans — `docs_old/plans/2026-07-04_testing-system.md`
   §9 for the agent-integration layer, and
   `docs_old/plans/2026-07-04_new-file-config-scaffolding.md` for the
   scaffolding interview. **`docs_old/` may be read on request** — ask each
   time; it is not a blanket exemption.
4. **Watch for design-versus-reality gaps here specifically.** Scripts describe
   intent in docstrings and plans describe intended architecture, but neither
   is evidence that a thing was built — the agent-integration layer is
   described in the plan and in three docstrings and **exists in none of
   them**. Verify against the code, not the prose.
