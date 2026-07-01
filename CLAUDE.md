# Addictive — Claude Working Instructions

Written from the perspective of the programmer

## Who I am

I am the solo developer on this project. My background is in music production — I have been producing since 2012 and have always been drawn to the technical side of it: reading manuals, using analyzers, spending hours on a single synth patch. I am approaching this project by funneling that domain knowledge into code.

My formal background is four years of IT-focused high school, a bachelor's in applied computer science with a signal processing specialisation, and half a year of a music engineering master's degree (left because it was too academic for what I wanted at the time).

My strongest languages are JavaScript, Python, Java, C, and C#. My C++ experience is limited — this project is where I am building it.

---

## How we work together

General constraints:
- Do not compile the project or run any scripts to compile the project, instead ask me to compile for you. Automated compile checks are not needed.
- Stay focused on the question at hand, don't leap forward. If you are missing key information for a task, prompt me instead of making an assumption.

### Planning sessions (most common)

When I have an architectural idea or want to design a new system, I will describe it in plain language and ask you to help me turn it into a concrete implementation plan. The workflow is:

1. I describe what I want to build and why.
2. You explore the current codebase to understand the existing state.
3. You produce a detailed implementation plan — not full file rewrites, but class declarations, method signatures, code snippets that illustrate the key ideas, and a numbered list of steps in the order I should tackle them.
4. The plan is saved to `docs/architecture/` as a dated markdown file (e.g. `2026-06-27_header-panel-config.md`).
5. I implement it myself and come back if I get stuck.

Plans must be self-contained enough that I can implement without you — complete class declarations, all field names and types, include paths, any non-obvious layout math, and explicit notes about which existing files need to be touched and how.
I prefer written explanations with small segments of code to describe a function over a single code block of the whole function without explanation. If you choose a specific design pattern for the code, describe it and how it interacts with other components of the project when needed. 


### Implementation help

When I get stuck on a specific piece, I will paste the relevant code and describe the problem. Help me fix just that piece — do not refactor surrounding code unless I ask.

### Code reviews

Occasionally I will ask you to review what I have written. Focus on correctness and consistency with the rest of the codebase. Flag bugs and anything that will break; check for style consistency and adherence to the conventions below. Save your findings as a dated `.md` file in [`docs/overview/`](docs/overview/), following the existing naming convention.

---

## Component and config architecture

**This is the project-wide pattern for all custom graphical elements.** Every widget under `src/Graphics/` — and every plugin-specific UI built on them (e.g. under `src/Generators/`) — is driven by a config object. As the plugin grows we are deliberately building a reusable graphics library on top of JUCE, and each new element ships with its own config. Do **not** add ad-hoc style/layout arguments to a component's constructor; that data belongs in its config.

**What a config is.** A config is a value object carrying all visual style and layout data for one component. Each component is constructed from a single **key** (a `ConfigKeys::XxxType` enumerator); in its constructor it resolves its config from the `ConfigFactory` (`config(ConfigFactory::getInstance().getXxxConfig(key))`) and holds that `const XxxConfig&` reference for its lifetime. Per-instance content (a label string, a bound `parameter&`) stays a separate ctor argument. This keeps every construction site to a key plus any content, and lets new style fields be added later without breaking callers.

**Config data vs. component state.** A config is immutable, shared data: one instance is held by reference (eventually by every component built from the same key), so a config value is identical for all of them. A component may still hold its own fields — but *only* for **runtime state that changes independently of the config**, i.e. values the user or program can flip per instance after construction. `PanelComponent::floating` is the canonical example: whether a panel floats depends on the user choosing to float *that* window, not on a plugin-wide style value, so it lives on the component, not in `PanelConfig`. `minimized` is the same. Rule of thumb: if two components sharing one config reference must be able to differ in a value, it is state and belongs on the component; if they always share it, it is style and belongs in the config. When such state needs to be rendered by a child component, the owning component is the single source of truth and **pushes it down via a setter** (`PanelComponent::setFloating` → `HeaderComponent::setFloating`, and `setOutline` likewise) rather than duplicating it in the child's config.

**Ownership — `ConfigFactory`.** Configs are constructed once and vended by the `ConfigFactory` singleton (same `getInstance()` pattern as `ColorManager`/`FontManager`), retrieved by a descriptive style key. Exactly one instance of each config lives in memory; every component that needs it holds that same instance by reference. Editing a config's values in place and calling `repaint()` on the editor restyles the whole UI live — this is the foundation for the future skin system.

**Hierarchy — child configs via keys.** A config holds its children's **keys**, not embedded config objects — this is what lets editing one config in place restyle the whole tree (an embedded copy would go stale). `PanelConfig` holds an `std::optional<ConfigKeys::HeaderType>`: presence means "render this sub-component", `std::nullopt` means "don't". The data itself encodes the intent, so there is no separate `bool hasHeader` flag. The parent component reads the key (`config.getHeaderKey()`) and passes it straight to the child's constructor, which resolves its own config. Keys live in `ConfigKeys.h` (not `ConfigFactory.h`) so configs can reference key types without a circular include against the factory.

**Parent/child data flow.** A parent may need its child's style as input to its own layout. `PanelComponent` reads the header's `getTextOffset()` + `getTextHeight()` to compute its header strip height before the `HeaderComponent` draws itself. Since the panel holds only the header *key*, it resolves the `HeaderConfig` from the factory (`ConfigFactory::getInstance().getHeaderConfig(config.getHeaderKey())`) — see `PanelComponent::headerStripHeight()`. Guard every such access with `hasHeader()` before calling `getHeaderKey()`; the latter dereferences the optional and is undefined behaviour when empty.

**Bool convention.** Field is the bare noun (`floating`, `outline`, `close`); getter is `is/has{Name}()` (`isFloating()`, `hasOutline()`, `hasClose()`). This keeps members and member functions visually distinct — see `docs/lessons.md`.

**Lifetime rule.** A component holds `const XxxConfig&`, so the config must outlive it. The `ConfigFactory` singleton owns every vended config and outlives all components, so anything resolved from a key is safe — and because every component now resolves its own config from a key, no component (nor `PluginEditor`, nor `HarmonicEditor`) holds a config by value any more. A component needing a panel/slider/etc. that used to be a local config simply gets its own `ConfigKeys` entry and `ConfigFactory` map row (e.g. `HarmonicBorderPanel`, `HarmonicContentPanel`).

**Folder layout.** `ConfigFactory` lives in the `src/Graphics/Configs/` root. Every other config lives in a subfolder mirroring the element it styles: `Configs/Components/` for `Graphics/Components/` widgets, `Configs/Units/` for `Graphics/Units/` composites. A config's include path is therefore e.g. `"Graphics/Configs/Components/PanelConfig.h"`.

**Config key & naming conventions.** These keep the `ConfigFactory` enums/maps/keys consistent (the canonical copy is mirrored as a comment above the first enum in `ConfigKeys.h` and the first `emplace` in `ConfigFactory.cpp`; reference it whenever touching the system):

1. **Enums (and their maps) are declared in alphabetical order**, mirroring the alphabetical file order of the components in `Graphics/Components`.
2. **Component classes/filenames end in `Component`, named primary-function-first then lesser**, so relatives group together: `TextLabelStaticComponent`, `TextLabelDraggableComponent`, `BoxSliderVerticalComponent`, `BoxSliderHorizontalComponent`, `ViewportHorizontalComponent`.
3. **A component's related objects share its name** — the config is the component name with `Config` in place of `Component` (`TextLabelStaticConfig`), and so is its map in `ConfigFactory`.
4. **Keys are grouped by the element they configure**, the group sorted alphabetically within its map and kept together, the **general key first and more specific keys after**. An **underscore** marks a key for one specific parameter/element, e.g. `TuningTextLabelDraggable`, `TuningTextLabelDraggable_CoarsePitch`, `TuningTextLabelDraggable_Octave`.
5. **When one general config isn't enough** and a component needs several for different targets, append the distinguishing style to the name (no underscore), e.g. `TuningTextLabelDraggableBold`, `TuningTextLabelDraggableItalic`.

**Documentation style (so it surfaces in CLion).** Document every config with Doxygen `/** */` blocks, and place the full `@param` list in **two** spots:

1. On the **constructor** — drives CLion's parameter-info popup (Ctrl+P) while filling in arguments.
2. On the **class** (the file-level block above `class XxxConfig`) — drives the Quick Documentation popup (Ctrl+Q / hover) at *construction sites*. When a `HeaderConfig(...)` is built inline inside `PluginEditor`, CLion shows the **class** doc there, not the constructor doc, so duplicating the `@param` list onto the class is what makes the field guide visible exactly where configs are written.

Keep the class block's prose brief (what the config is for) above the duplicated `@param` list. The `@param` descriptions are the priority — they are the field-by-field guide consulted when authoring a new config.

**Coverage.** Every Graphics component and Unit is config-driven: `PanelConfig`, `HeaderConfig`, `ButtonConfig`, `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig`, `TextLabelDraggableConfig`, `TextLabelStaticConfig`, `ViewportHorizontalConfig` (Components) and `TuningConfig` (Units). Each component type has its own config type — a strict 1-to-1 match (e.g. the box slider is split into vertical/horizontal components, each with its own config, even though they share fields). New components ship with a matching `<Name>Config` and a `ConfigFactory` map plus a key enum in `ConfigKeys.h` and a getter.

**Content vs. style — keep config count low.** Configs hold only *shared style*. Per-instance content stays a constructor argument so one config serves many instances: e.g. `ButtonComponent`'s `label`, and `TextLabelDraggableComponent`'s bound `parameter&`. A single `TabButton` key drives all four tab buttons; one `TuningTextLabelDraggable` key styles the whole-number tuning fields. (Otherwise ten same-styled buttons would need ten configs.) Live `juce` references (a bound parameter) can *never* go in a value config and are always ctor args.

**`resizes` flag.** Every config carries a `bool resizable` (field) / `isResizable()` (getter), set from a trailing `resizes` ctor param — meaning the element rescales with its parent (`true`) or keeps a fixed shape (`false`). This is **groundwork**: the flag exists and is threaded through, but no component consumes it in `resized()` yet. It is **duplicated per config** rather than held in a base class — configs stay flat, independent value objects; revisit a base config only if genuinely-universal fields multiply.

**Subclassing `PanelComponent`.** A subclass that overrides `resized()` must (1) lay its own children out starting at `getContentTop()` (header height + lower offset — the same threshold `updateChildVisibility()` uses), and (2) call `PanelComponent::resized()` **last**, after its children are positioned, so the base header layout + visibility pass see real bounds. Minimize/restore is authoritative over content visibility (`updateChildVisibility(true)`); routine resizes are passive and leave externally-hidden children alone. `OvertoneComponent` is the reference example.

---

## Usability & design practices

How the interface should behave, so interactions stay consistent as the plugin grows. Some of these describe systems that don't exist yet — treat them as the agreed direction to build toward.

**Modifier keys — consistent meaning across every control.** Where a control can sensibly support it:
- **Ctrl → finer control** of the current action: slower/higher-resolution dragging, and bypassing value snapping (e.g. the harmonic volume sliders' 0.5 standard-series snap). Always read **live** (`ModifierKeys::getCurrentModifiersRealtime()`), so it engages/disengages mid-gesture, never only at gesture start.
- **Alt → alternative tool / alternate action** for the control.
- **Shift → modulation-related** interactions (exact behaviour TBD, pending the modulation system design).

**Manual & preset system (planned — `TODO.txt`).** Headers will gain a preset browser plus two manual buttons, added as header components:
- **Presets** are scoped to the component the header belongs to (e.g. the `OvertoneComponent`), capturing values for all that component's relevant child parameters/components — local to the component, not global.
- A **manual-mode button** toggles a mode where clicking any child (parameter, button, label, …) of that header's component shows a component-specific tooltip.
- A **manual button** opens the plugin's actual manual (a PDF, or an in-plugin window rendering `.md` files).

**Configurable constants (planned — `TODO.txt`).** Values currently hard-coded as constants should become user-adjustable without recompiling, via a config file and/or an in-plugin menu: edit live in the plugin while debugging, then export a `.json` that ships with the release.

**Logging (planned — `TODO.txt`).** A logging system tracks plugin activity and errors to aid debugging, especially inside a DAW. A small in-plugin window displays the log output and may double as a command input (e.g. for setting the configurable constants above).

---

## Project conventions

- **Naming:** `camelCase` for members and locals, `PascalCase` for classes and files.
- **File header:** Projucer-style block comment with filename, date, and author on every `.h` and `.cpp`.
- **Separator:** `//==============================================================================` with a blank line above and below it, placed between the include block and the first declaration/definition in every file.
- **Comments:** Only when the *why* is non-obvious — a hidden constraint, a workaround, a subtle invariant. No boilerplate (`// In your constructor...`, etc.).
- **Managers:** Singletons accessed via `getInstance()` (`ColorManager`, `FontManager`, `ConfigFactory`). New singletons must follow the same pattern.

---

## Tools & environment

### IDE — CLion

CLion 2026.1 (JetBrains). Project settings live in [`.idea/`](.idea/) (CMake profile, code inspections, workspace state). Clangd formatting is disabled; CLion uses its own formatter driven by [`.editorconfig`](.editorconfig).

- **Indentation:** 4 spaces, no tabs (enforced by `.editorconfig` for `*.h` and `*.cpp`).

### Build system — CMake

CMake 3.22+, targeting Visual Studio 17 2022 / MSVC. Two build directories exist:

- `cmake-build-debug/` — Ninja debug build (CLion default).
- `cmake-build-debug-visual-studio/` — Visual Studio generator, used by the debug launch script.

Key CMake behaviours to know:
- **Source discovery is automatic.** Any `.cpp` or `.h` dropped anywhere under `src/` is picked up by `file(GLOB_RECURSE ...)` on the next CMake configure — no manual file listing.
- **Binary resources are automatic.** Any `.otf` or `.json` placed under `res/` is compiled into `BinaryData` by `juce_add_binary_data` and accessible as `BinaryData::FileName_ext`.
- `src/` is the single include root. Every `#include` path is relative to it (e.g. `"Graphics/Components/ButtonComponent.h"`), using forward slashes.

### JUCE

JUCE 8 is included as a git submodule pinned at `lib/JUCE` (upstream: `juce-framework/JUCE`). It is added to the build via `add_subdirectory(lib/JUCE)` in `CMakeLists.txt`. Every source file that needs JUCE uses a single include: `#include <JuceHeader.h>`.

To update JUCE: `git submodule update --remote lib/JUCE`, then rebuild.

### Git

- Single remote: `origin`.
- Active branch: `master` (daily work). `main` is the clean/reviewed branch.
- `lib/JUCE` is a git submodule (declared in `.gitmodules`). Always run `git submodule update --init` after a fresh clone.
- `VST_SDK/` contains the VST3 SDK headers; it is not a submodule and is tracked directly.
- Build output directories (`cmake-build-*/`, `VST Build/`, `VST3 Release/`) are in `.gitignore`.

### Scripts — [`scripts/`](scripts/)

All scripts are Python 3 (`.py`) and live in [`scripts/`](scripts/). Run with `python scripts/<name>.py` from the project root, or invoke via CLion External Tools.

| Script | Purpose |
|---|---|
| [`new_file.py`](scripts/new_file.py) | Interactive wizard that creates a new `.h`/`.cpp` pair from project-standard templates and stages them in git. Accepts `--name`, `--type` (`component` / `cpp` / `header`), `--dest`. |
| [`manage_lessons.py`](scripts/manage_lessons.py) | Add, list, filter, and search entries in `docs/lessons.md`. Accepts `--action` (`add` / `list` / `search`), `--tags`, `--files`, `--desc`, `--query`. |
| [`launch_host_debug.py`](scripts/launch_host_debug.py) | Builds `Addictive_VST3` (Debug) and opens JUCE AudioPluginHost with the plugin loaded for live testing. |
| [`launch_standalone_debug.py`](scripts/launch_standalone_debug.py) | Builds `Addictive_Standalone` (Debug) and launches the standalone exe directly. |
| [`build_release_vst3.py`](scripts/build_release_vst3.py) | Runs a Release CMake build of `Addictive_VST3` and reports the output path. |
| [`check_warnings.py`](scripts/check_warnings.py) | Runs `clang-tidy` on C++ files changed since `main`, then calls `claude --print` to judge each warning and write a dated fix plan to `docs/fix-plans/`. Accepts `--since <ref>` (default: `main`). |

---

### Dependencies

All tools required to build, run, or maintain this project.

| Tool | Version | Required for | How to get |
|---|---|---|---|
| Python 3 | 3.x | All scripts | [python.org](https://www.python.org/downloads/) |
| CMake | 3.22+ | Build | [cmake.org](https://cmake.org/download/) or bundled with CLion |
| Visual Studio / MSVC | 2022 (v17) | Build | Visual Studio installer |
| Ninja | any | `check_warnings.py` (cmake-build-clang-tidy) | Bundled with CLion at `C:\Program Files\JetBrains\CLion*\bin\ninja\win\x64\` |
| JUCE 8 | pinned submodule | Build | `git submodule update --init` |
| VST3 SDK | tracked in `VST_SDK/` | Build | Already in repo |
| clang-tidy | any | `check_warnings.py` | Bundled with CLion at `C:\Program Files\JetBrains\CLion*\bin\clang\win\x64\bin\`; or install [LLVM](https://llvm.org/releases/) |
| claude CLI | latest | `check_warnings.py` | Standalone CLI (not the Desktop bundle). PowerShell: `irm https://claude.ai/install.ps1 \| iex` — installs to `~/.local/bin/claude.exe` and adds it to PATH; auto-updates. |

**Note on clang-tidy:** `check_warnings.py` prefers `cmake-build-debug/compile_commands.json` (your existing CLion Ninja+MSVC build). If that doesn't exist, it auto-configures `cmake-build-clang-tidy/` using Ninja + MSVC via `vcvarsall.bat`. MinGW is not used — JUCE 8 explicitly blocks it on Windows (`#error "MinGW is not supported"`). If clang-tidy produces "unknown argument" errors for MSVC-specific flags, uncomment the `--extra-arg=--driver-mode=cl` line in `check_warnings.py`.

---

## Project structure

The project structure is documented in [`docs/structure.md`](docs/structure.md) as an annotated ASCII tree. Whenever you add, move, rename, or delete a file or folder, update that file to match. Also maintain documentation based on changes in the project.

---

## Docs folder layout

```
docs/
  overview/       # Codebase snapshots and code review reports — updated after major sprints
  plans/          # Implementation plans from planning sessions — one file per session
```

- Plans → `docs/plans/YYYY-MM-DD_short-name.md`
- Overviews / reviews → `docs/overview/YYYY-MM-DD_description.md`
