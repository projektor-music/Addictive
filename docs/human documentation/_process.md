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

- Doc root: `docs/human documentation/`, mirroring the **repo root** 1:1,
  including the `src/` segment itself — e.g.
  `src/Graphics/Components/HeaderComponent.{h,cpp}` →
  `docs/human documentation/src/Graphics/Components/HeaderComponent.md`.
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
- Next candidate top-level folder: `src/Core/` (it has the most captured-but-unwritten reasoning
  waiting — the manager split→consolidate reversal, ParameterConfigs/Constants centralization, the
  Cordic removal), then `src/Generators/`, `src/Tests/`, and the root plugin files.
  - **Note (2026-07-25): reconstruction ran ahead of that write order for `src/Generators/`.** `Core/`'s
    write step is blocked on an external source (an early-dev ChatGPT export), so the
    `src/Generators/OvertoneGenerator/` *mechanical reconstruction* was done first — its findings and gap
    list live in `docs/plans/2026-07-17_codebase-cleanup.md`, not here. **The write order above is
    unchanged**: `Core/` docs still come before `Generators/` docs. Only the research ran out of order.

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

## Per-file doc template

Sections, in this order (Related docs first, for quick navigation):

```markdown
# <FileName>

## Related docs
- **Source**: a real, verified relative markdown link to the mirrored `.h` (and `.cpp`, when one
  exists) in `src/`, e.g. `[src/Graphics/Components/General/HeaderComponent.h](../../../../../src/Graphics/Components/General/HeaderComponent.h)`
  — label shows the project-root-relative path (matching how paths are written everywhere else
  in this codebase's docs), but the actual link target is a working file-relative path. Omitted
  for `_module.md`s, since a module doc doesn't mirror exactly one source file.
- Links to the relevant `_module.md`(s), `docs/conventions.md` section(s),
  `docs/glossary.md` term(s), and the sibling Component/Config doc — all as real relative
  markdown links (`[label](../path.md)`), not plain backtick-styled path text, so the whole tree
  is click-through navigable. Verify a new batch of links resolve (e.g. a small script comparing
  every `](.)()` target against the filesystem) before considering a linking pass done.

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
- **Re-run the link-existence check after any `src/` folder move or rename.**
  Because this doc tree mirrors `src/` 1:1 *and* links into it with relative
  paths, a source-folder reorganization silently breaks both the mirror and
  every affected `](target)` link — no compiler error, no test failure. The
  2026-07-06 `Components/` split went unnoticed for ~3 weeks and left 22 broken
  links; catch it next time by resolving every `](target)` in the doc tree
  against the filesystem (a small script comparing each link target to the
  actual file) whenever source folders move — same check the template's
  "Related docs" section calls for when adding a batch of links.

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
