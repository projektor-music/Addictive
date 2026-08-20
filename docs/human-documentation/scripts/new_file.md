# new_file.py

## Related docs
- Module doc: [`docs/human-documentation/scripts/_module.md`](docs/human-documentation/scripts/_module.md).
- What it scaffolds into: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md), [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md), [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md).
- The colour roles it offers: [`docs/human-documentation/src/Core/Managers/ColorManager.md`](docs/human-documentation/src/Core/Managers/ColorManager.md), [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md).
- [`docs/conventions.md`](docs/conventions.md) — the file-structure and config conventions this script mechanizes.

## Role
Creates a new `.h`/`.cpp` pair from project-standard templates, and — for a component — runs an interactive interview that also writes its config class and wires it into the whole config system.

## Design reasoning

**It exists because adding a component touches five files, four of them far from the new one.** A new
component needs its own `.h`/`.cpp`, a `<Name>Config.h`, a [`ConfigKeys.h`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md) enum entry (in the right pool, in
alphabetical order), [`ConfigFactory.h`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) map and accessor declarations, and `ConfigFactory.cpp` include plus
constructor `emplace` entries. Doing that by hand is not hard, but it is **exactly the kind of task where one
forgotten site produces a confusing failure later** — and the config system's whole value depends on those
sites staying consistent. Mechanizing it removes a class of mistake rather than saving typing.

**It edits real source files by parsing them, and that is the source of most of its size.** The script does
not template out the config system from scratch; it reads `ConfigKeys.h` and `ConfigFactory.h`/`.cpp`, parses
their existing enum blocks, config tables and constructor bodies, works out where a new entry belongs, and
splices it in. That is why 1142 lines: `parse_type_enum_pools`, `split_pools`, `parse_config_entries`,
`scan_emplace_entries`, `find_constructor_body`, `find_matching_close` are all there to understand the files
well enough to modify them safely.

**Alphabetical insertion is computed, not appended.** `bisect_by_type` finds the correct position within the
right pool, honouring the project's alphabetical-ordering convention. Appending would be trivial and would
quietly erode a convention the config docs state.

> **Atomicity is the key design decision. Every edit is computed *before* any file is touched.**
> `compute_all_edits()` returns the full set of edits and new files, and raises `ScaffoldError` if **any**
> insertion point is ambiguous or missing — with the explicit contract, stated in the exception's own
> docstring, that *no files are touched when this is raised*. It also refuses upfront if any target file
> already exists.
>
> The reasoning is that a **partial** scaffold is much worse than none: half-wired config plumbing compiles
> in some configurations, fails confusingly in others, and leaves the developer reverse-engineering what the
> tool did before they can finish by hand. A clean abort leaves a known state.

**The interview asks only what cannot be derived.** Destination, type, and — for components — the colour
roles. Names, timestamps, author, include guards and the header comment block are all generated;
`get_author()` and `get_timestamp()` produce the standard Projucer-style block so new files match the
convention `cb3710c` enforced across the codebase.

**Colour selection is a picker over real values, not free text.** `load_skin_colors()` reads
`res/Skins/Default.json`, `all_color_manager_types()` parses [`ColorManager.h`](docs/human-documentation/src/Core/Managers/ColorManager.md)'s enum, and
`all_state_color_states()` parses [`StateColorConfig.h`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) — so the choices offered are always the ones that
actually exist, and adding a colour role to the codebase automatically offers it here. `print_color_picker`
renders them with ANSI colour (`_enable_windows_ansi()` exists solely so this works in a Windows terminal),
which turns an abstract role name into something a person can judge.

**`search_existing_state_color_keys()` steers toward reuse.** Before creating new colour-state entries the
interview lets the author search what already exists — because the `StateColorConfig` system's benefit is
shared roles, and a scaffolder that only ever creates new ones would work against it.

**Non-component types are deliberately trivial.** `--type cpp` and `--type header` produce a plain pair or a
single header with the standard comment block and nothing else. Only `component` triggers the interview,
because only components participate in the config system.

**It stages the new files in git**, so they appear in `git status` as intended additions rather than being
lost among untracked noise.

## History & evolution

**Created 2026-06-28** (`c4901a0`) as a much simpler tool — templates and git staging only, matching the
PowerShell script it replaced.

**The config-scaffolding interview was added later**, designed in its own session (archived at
`docs_old/plans/2026-07-04_new-file-config-scaffolding.md`) and shipped at `717ba34` as a "full
config-scaffolding interview (keys, ConfigFactory wiring, StateColorConfig role prompts)." That is where the
bulk of the file came from, and the timing matters: it arrived **with** the `StateColorConfig` system, at the
point where the number of wiring sites per new component grew enough to make hand-wiring genuinely
error-prone. The tool is a response to the config system reaching a size where its own consistency needed
mechanizing.

**Its templates track the codebase's conventions and have been revised with them** — the component template
follows the key-based constructor shape settled at `a7d2200`, not the earlier inline-arguments or
`const Config&` forms.

**It is deliberately *not* extended to scaffold documentation.** `_process.md`'s "Scaffolding new files"
section records this as a decision, not an omission.

## Open questions / friction with Plugin-vision

- **It scaffolds code but not its doc.** A new component gets its config wired automatically while its
  `docs/human-documentation/` doc is created by hand or forgotten — and nothing surfaces the omission, which
  is the same silent-drift problem the 2026-07-06 `Components/` reorganization caused. Worth revisiting now
  that the doc tree is near-complete, even though the original decision was deliberate.
- **It only knows the `Graphics/` config system.** Paths to `ConfigKeys.h`, `ConfigFactory.*`, and
  `StateColorConfig.h` are hardcoded to `src/Graphics/Configs/`. A component created outside `Graphics/` —
  as [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) was — gets no config
  wiring, which is one mechanical contributor to that file having no config at all. Chapter 5.1's planned
  relocation of section-specific configs will break these paths outright.
- **Parsing real source is inherently brittle.** The script understands `ConfigKeys.h`/`ConfigFactory.*` by
  their current textual shape; a reformat or a structural change can turn a working scaffold into a
  `ScaffoldError`. The atomic-abort design contains the damage, but the failure is still a maintenance
  burden that grows with the config system.
- **No dry-run mode.** Given that the script computes every edit before applying any, printing them instead
  of writing would be a small addition and would make a risky run inspectable first.

## Reference

Grouped by role. Templates and interview helpers are collapsed to one line per *pattern* where they repeat.

**Types**
- `ScaffoldError` — raised when an insertion point is ambiguous or missing; contract is that no files have
  been touched.
- `ColorRole`, `ScaffoldPlan`, `EnumBlock`, `ConfigTableEntry`, `Edit`, `NewFile` *(dataclasses)* — the
  interview's result, the parsed structures, and the pending changes.

**Paths (module-level)** — `PROJECT_ROOT`, `CONFIG_KEYS_PATH`, `CONFIG_FACTORY_H_PATH`,
`CONFIG_FACTORY_CPP_PATH`, `COLOR_MANAGER_H_PATH`, `STATE_COLOR_CONFIG_H_PATH`, `DEFAULT_SKIN_PATH`.

**Small helpers** — `ask()`, `get_timestamp()`, `get_author()`, `header_block()`, `_enable_windows_ansi()`. `get_author()` returns the fixed string `Projektor`: it used to read `git config user.name`, which is the GitHub handle `projektor-music`, so **every file the script generated disagreed with every hand-written one** — and by 2026-08-20 the generated form was the majority, 47 files to 28. Settled that day: `Projektor` is the name in the source tree, the handle belongs to git, and the 47 were swept to match. Nothing enforces this — `check_comments.py` does not look at file-header banners — so it is only the script that keeps it true.

**Templates** — one function per generated artifact: `template_cpp_h`/`template_cpp_cpp` (plain pair),
`template_header_h` (header-only), `template_component_h`/`template_component_cpp` (key-based component),
`template_config_h` (the matching config class, including its colour roles).

**Interview** — `pick_dest()`, `ask_menu()`, `ask_multi_select()`, `print_color_picker()`,
`search_existing_state_color_keys()`, `run_color_role_loop()`, and `run_component_interview()` which drives
them and returns a `ScaffoldPlan`.

**Live-source readers** — `load_skin_colors()` (from `Default.json`), `all_color_manager_types()` (from
`ColorManager.h`), `all_state_color_states()` (from `StateColorConfig.h`).

**Parsers** — `parse_type_enum_pools()`, `split_pools()`, `find_enum_block()`, `find_namespace_open()`,
`parse_state_color_groups()`, `parse_config_entries()`, `scan_emplace_entries()`, `find_constructor_body()`,
`find_matching_close()`.

**Edit computation** — one function per target site: `compute_type_enum_edit()`,
`compute_state_color_keys_edit()`, `compute_config_keys_edits()`, `compute_include_edit()`,
`compute_getter_setter_map_edits()`, `compute_config_factory_h_edits()`, `compute_state_color_emplace_edit()`,
`compute_main_emplace_edit()`; plus `type_to_group_map()` and `bisect_by_type()` (alphabetical placement).

**Application** — `compute_all_edits()` (the atomicity gate — computes everything, raises before touching
anything) and `apply_edits()`.

## Source files

**Documents this file:**
- [`scripts/new_file.py`](scripts/new_file.py)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
