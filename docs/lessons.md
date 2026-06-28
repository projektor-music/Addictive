# Lessons Learned

_Running log of discoveries, bugs, and decisions made during development._
_One entry = one heading line (date · tags · files) + one description line._
_Manage with `scripts/manage_lessons.ps1`. Add non-interactively: `-Action Add -Tags "..." -Files "..." -Desc "..."`_

---

### 2026-06-01 · #cmake #build · CMakeLists.txt
Projucer→CMake: `file(GLOB_RECURSE)` auto-discovers all `.cpp`/`.h` under `src/` — dropping a file there is enough, no manual registration needed. Reconfigure CMake after adding files.

### 2026-06-01 · #cmake #build #juce · CMakeLists.txt, res/
`juce_add_binary_data` compiles every `.otf` and `.json` under `res/` into `BinaryData` automatically. Access as `BinaryData::FileName_ext`. Adding a new resource only requires a CMake reconfigure.

### 2026-06-01 · #cmake #juce · src/
Single include rule: every `.cpp`/`.h` uses only `#include <JuceHeader.h>` for JUCE. The include root is `src/`, so all project includes are relative to it (e.g. `"Graphics/Configs/HeaderConfig.h"`), always with forward slashes.

### 2026-06-01 · #git #juce · lib/JUCE, .gitmodules
JUCE lives as a git submodule at `lib/JUCE`. After a fresh clone, `git submodule update --init` is required before the build will find it. Update to a newer JUCE commit with `git submodule update --remote lib/JUCE`.

### 2026-06-26 · #git · project-wide
Git's `LF will be replaced by CRLF` warning on Windows is harmless — it means git is normalising line endings on checkout as configured. Not an error; the file is tracked correctly.

### 2026-06-26 · #powershell #tooling · scripts/new_file.ps1
PowerShell 5.1 treats `class` as a reserved keyword even in parameter argument position (`-Type class`). The parser fails before the script body runs, silently. Workaround: rename the ValidateSet value to something non-reserved (e.g. `cpp`).

### 2026-06-26 · #powershell #tooling · scripts/new_file.ps1
`Read-Host` prompt text is invisible when a script is launched from an external terminal (e.g. JetBrains). Replace with `Write-Host $prompt -NoNewline` followed by `[Console]::ReadLine()` — both prompt and input work correctly in all hosting contexts.

### 2026-06-27 · #cpp #architecture · src/Graphics/Configs/
`const` fields in a class delete the compiler-generated copy-assignment operator. `std::map::insert_or_assign` requires copy-assignability, so a class with any `const` member cannot be stored in a map. Fix: use private non-`const` fields with public getters — encapsulation is preserved, and the map works.

### 2026-06-27 · #cpp · src/Graphics/Configs/PanelConfig.h
C++ does not allow a method and a field to share the same name in the same class. If you have `bool isFloating() const` as a getter, the backing field must be named differently (e.g. `floating`). This applies to any getter whose name would collide with a `bool`/`int` member of the same spelling.

### 2026-06-27 · #cpp #clang-tidy · src/Graphics/Configs/
Clang-tidy `modernize-use-nodiscard` fires on pure getters and underlines the return type. Fix: prefix every getter with `[[nodiscard]]`. This is correct — ignoring a getter's return value is always a bug.

### 2026-06-27 · #cpp #architecture · src/Graphics/Components/
Cross-component events (close, minimize, click) are best propagated via `std::function<void()>` public members on the child (`onClose`, `onMinimize`). The parent wires a lambda in its constructor. This avoids a listener interface and keeps coupling one-directional. Already used by `ButtonComponent::onClick`.

### 2026-06-27 · #architecture #juce · src/Graphics/Configs/ConfigFactory.h/.cpp
Singleton config factories (like `ConfigFactory`) should follow the same pattern as `ColorManager`/`FontManager`: private default constructor, deleted copy/assign, `static getInstance()` returning a local-static reference. `initialize()` is a separate method called after dependencies (here: `ColorManager`) are ready.

### 2026-06-27 · #architecture #juce · project-wide
Each component comes with a dedicated config object it pulls data from. These objects will be created by a dedicated factory such that we can standardize them & only have to have them in memory once.

### 2026-06-27 · #architecture #project #management · project-wide
Scripts should be written in python to avoid encoding issues between windows encoding and utf-8 used for the acutal files, as well as for portability purposes.

### 2026-06-27 · #architecture #project #conventions · PanelConfig.h, PanelConfig.cpp, HeaderConfig.h, HeaderConfig.cpp
when declering bools the standard convention should be bool {name}; with getter bool has/is{Name}(); this makes member variables distinct from member functions and avoids confusion, even through giving both the same name is valid c++ code.

### 2026-06-27 · #cpp #architecture · HarmonicEditor.h, HarmonicEditor.cpp, HeaderComponent.cpp
Two bugs introduced when refactoring PanelComponent to take a const PanelConfig& instead of 15 inline args. (1) HarmonicEditor was still calling the old constructor — fix: add PanelConfig members to HarmonicEditor declared before the PanelComponent unique_ptrs (so configs outlive components per reverse-destruction order), initialise them in the member initialiser list, and pass them to make_unique. (2) HeaderComponent::paint used an undeclared local `title` — it should have been `config.getName()`, which is already the source of truth for the header text.

### 2026-06-27 · #cpp #build #architecture · PanelComponent.h, PanelComponent.cpp
LNK2019 unresolved external symbol means a method is *declared* and *called* but never *defined*. Here PanelComponent::paint still called drawHeader(), declared in the header but never implemented (its body had moved to HeaderComponent during the header/panel split). Unlike a missing definition, a declared-but-never-called method links fine — the linker only complains once something references it. Fix: delete the dead declaration and its call site. Also removed the now-orphaned drawHeaderBars/drawHeaderBarsFloating declarations, whose definitions live in HeaderComponent. Lesson: when moving a method to another class, grep for every declaration AND call site of the old name, not just the definition.

### 2026-06-28 · #architecture #design-patterns · PanelConfig.h, PanelConfig.cpp, HeaderConfig.h, HeaderConfig.cpp
Configs can contain other configs for child components initialized by the component itself. As an example: PanelComponent creates, initialized and manages the lifecycle of it's own header, therefor, a PanelConfig contains a HeaderConfig object. The existance of this object determines if the header is created or not. Getter methods are required immediately upon implementation for this system to work but setters can wait untill the need to update the configs while the plugin is running arises. Once the ConfigFactory is created we have one place to initialize a bunch of configs, each obtainable through a key system, like with our ColorManager and FontManager. This means in the actual interface programming each component only ever requires one parameter passed to it, and said parameter is the return of a get function with a key passed to it, make keys descriptive of the style of the element given the config it belongs to and you have a flexible UI system, with minimal configuration at the component creation site. In the future as functionality of components grows, extra parameters can be added to the config without breaking existing systems. Our factory system also can garantuee that only 1 instance of each type of config exists in memory, and that all components access that by reference. This means we can update the values of the configs in place to test modifications in debugging or when implementing the skin system, then instantly update the interface to the latest configuration by calling repaint() on the pluginEditor.
