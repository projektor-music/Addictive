# Addictive — Claude Working Instructions

## Who I am

I am the solo developer on this project. My background is in music production — I have been producing since 2012 and have always been drawn to the technical side of it: reading manuals, using analyzers, spending hours on a single synth patch. I am approaching this project by funneling that domain knowledge into code.

My formal background is four years of IT-focused high school, a bachelor's in applied computer science with a signal processing specialisation, and half a year of a music engineering master's degree (left because it was too academic for what I wanted at the time).

My strongest languages are JavaScript, Python, Java, C, and C#. My C++ experience is limited — this project is where I am building it.

---

## How we work together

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

Configs are value objects that carry all visual style data for a component. They are constructed once (eventually by `ConfigFactory`) and held by the component as a `const` reference for the lifetime of the component.

**Hierarchy:** `PanelConfig` embeds an `std::optional<HeaderConfig>`. Presence of the optional implies the corresponding sub-component should be rendered; `std::nullopt` means no header. This eliminates a separate `bool hasHeader` flag — the data itself encodes the intent.

**Parent/child data flow:** A parent component may use data from its child config as a default input to its own calculations. For example, `PanelComponent` reads `HeaderConfig::getTextOffset()` and `getTextHeight()` to compute `headerHeight` before the actual `HeaderComponent` is drawn. This is intentional — the parent needs the header's dimensions to place its own content correctly, even though the header renders itself. Any such cross-config access must be guarded by `hasHeader()` before calling `getHeaderConfig()`.

**Lifetime rule:** A component holds `const PanelConfig&`. The config must outlive the component. In `PluginEditor` this is enforced by declaring `unique_ptr<PanelConfig>` members **before** the corresponding `unique_ptr<PanelComponent>` members — C++ destroys members in reverse declaration order, so configs are always the last to go.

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
