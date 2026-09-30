# Console 2 of 4 — config reflection

The set runs 1 logging → **2 config reflection** → 3 commands and skins → 4 console window.

Every config field becomes addressable by a dot-path string, the substrate the console, skins and the validator share (`plugin-vision.md` §14.1).

## Status

- **Finished 2026-09-30.** Plan 3 is now the active plan.
- **Last completed:** chapter 4.
- **Next:** nothing; start plan 3.
- **Drift:** `ConfigRegistry.h` forward-declares `ConfigFactory` and adds the private `findMutableFamily()` and `addFamily()`; `check_comments.py` also learned to find a doc block above a `template <…>` line on its own, which every template in this plan needs.
- **Decisions already taken, so nothing below is open:** paths are `<Family>.<Key>.<field>` and the
  palette's are `Color.<Name>`; fields are exposed by a static `describeFields()` member-pointer table;
  enum names come from a Python script run by a CMake custom command; a write must parse as the field's
  type and may be bounded; `ColorManager::Transparent` is not addressable, because it means "don't draw"
  rather than a colour.
- **Tests come first:** this plan adds `ConfigRegistryTests.cpp`, the suite's 48th file, whose cases each
  chapter writes before its code.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `scripts/generate_enum_names.py` | 1 | New; writes the enum name tables. |
| `CMakeLists.txt` | 1 | Runs the script as a custom command; excludes the generated folder from the glob. |
| `.gitignore` | 1 | `src/Core/Reflection/Generated/`. |
| `scripts/check_comments.py` | 1 | Skips any path with a `Generated` folder in it. |
| `src/Core/Reflection/EnumNames.h` | 1 | New; `EnumName`, `EnumNameTable`, `ReflectedEnum`, `EnumNames`. |
| `src/Core/Managers/ColorManager.cpp` | 1 | Its hand-written name map becomes an `EnumNames` lookup. |
| `src/Tests/UnitTests/ConfigRegistryTests.cpp` | 1–4 | New; written ahead of each chapter's code. |
| `src/Core/Reflection/FieldCodec.h` | 2 | New; text ↔ value for every field type configs use. |
| `src/Core/Reflection/FieldTable.h` | 2 | New; `FieldBounds`, `FieldDescriptor`, `FieldTable`, `Fields`. |
| The 39 config headers listed in chapter 3 | 3 | Each gains `describeFields()`. |
| `src/Graphics/Configs/ConfigRegistry.h` / `.cpp` | 4 | New; families, paths, get/set, completion. |
| `CLAUDE.md` | 1 | The scripts table gains `generate_enum_names.py`. |
| `docs/structure.md` | 1, 2, 4 | `Core/Reflection/`, the script, `ConfigRegistry`. |
| `docs/conventions.md` | 3 | The field-table rule under "Component and config architecture". |
| `docs/human-documentation/…` | 1, 2, 4 | Mirrored docs for every new `src/` file except the generated header. |

## 1. Enum names

Every enum a config field can hold gets a generated name table, so a key or a font can be written as text.

### The script — `scripts/generate_enum_names.py`

- One required argument, `--out <path>`; it always rewrites the file.
- Sources, fixed in the script:

| Header | Scope | Enums | Qualifier for values | `typeName` |
|---|---|---|---|---|
| `src/Graphics/Configs/ConfigKeys.h` | `namespace ConfigKeys` | every `enum` | `ConfigKeys::` | the enum's own name, e.g. `EdgeType` |
| `src/Core/Managers/ColorManager.h` | `class ColorManager` | `Type` | `ColorManager::` | `ColorType` |
| `src/Core/Managers/FontManager.h` | `class FontManager` | `Type` | `FontManager::` | `FontType` |

- Parsing strips `/* */` then `//` comments, matches `enum\s+(class\s+)?(\w+)\s*\{([^}]*)\}`, splits the
  body on commas, and keeps each non-empty item's identifier before any `=`.
- A source enum that is not found exits 1 naming it.
- Output, in declaration order:

```cpp
// Generated from ConfigKeys.h, ColorManager.h and FontManager.h by generate_enum_names.py. Do not edit.
#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

#include <array>

template <>
struct EnumNameTable<FontManager::Type>
{
    static constexpr const char* typeName = "FontType";
    static constexpr std::array<EnumName<FontManager::Type>, 5> entries { {
        { FontManager::Main,          "Main" },
        { FontManager::Header,        "Header" },
        { FontManager::Header_italic, "Header_italic" },
        { FontManager::Small,         "Small" },
        { FontManager::Icon,          "Icon" },
    } };
};

// ... one specialisation per enum, every ConfigKeys enum first, in file order
```

### `CMakeLists.txt`

Two changes: the glob excludes the generated folder, and a new section after "Sources" runs the script.

```cmake
list(FILTER PROJECT_HEADERS EXCLUDE REGEX "/src/Core/Reflection/Generated/")
```

```cmake
# ---------------------------------------------------------------------------
# Generated enum name tables -- rewritten whenever a header they are read from changes.
# ---------------------------------------------------------------------------
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(ENUM_NAMES_HEADER ${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Reflection/Generated/EnumNames.generated.h)

add_custom_command(
    OUTPUT  ${ENUM_NAMES_HEADER}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_enum_names.py
            --out ${ENUM_NAMES_HEADER}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_enum_names.py
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/Configs/ConfigKeys.h
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Managers/ColorManager.h
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Managers/FontManager.h
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating enum name tables"
    VERBATIM)

target_sources(Addictive PRIVATE ${ENUM_NAMES_HEADER})
```

### `src/Core/Reflection/EnumNames.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include <optional>
#include <type_traits>

/** One enumerator and its source spelling. */
template <typename Enum>
struct EnumName
{
    Enum value;
    const char* name;
};

/**
    The name table of one reflected enum: a `typeName` and an `entries` array in declaration order.

    Specialised only by the generated header included below, and deliberately given no primary
    definition, so asking for the names of an enum the script does not read fails to compile.
*/
template <typename Enum>
struct EnumNameTable;

#include "Core/Reflection/Generated/EnumNames.generated.h"

/** An enum the generated header has a name table for. */
template <typename T>
concept ReflectedEnum = std::is_enum_v<T> && requires { EnumNameTable<T>::entries; };

/** Name ↔ value lookups over the generated tables. Names are exact and case-sensitive. */
class EnumNames
{
public:
    EnumNames() = delete;

    /** `value`'s source spelling, or an empty string for a value outside the table. */
    template <ReflectedEnum Enum>
    [[nodiscard]] static juce::String toString(Enum value);

    /** The enumerator spelled `name`, or std::nullopt. */
    template <ReflectedEnum Enum>
    [[nodiscard]] static std::optional<Enum> fromString(const juce::String& name);

    /** Every enumerator's name, in declaration order. */
    template <ReflectedEnum Enum>
    [[nodiscard]] static juce::StringArray allNames();

    /** The table's `typeName`, e.g. "EdgeType". */
    template <ReflectedEnum Enum>
    [[nodiscard]] static juce::String typeName();
};
```

The four templates are defined inline below the class, each a linear scan of `EnumNameTable<Enum>::entries`.

### `ColorManager.cpp`

`applyGraphicsObject()` drops `stringToColourType` and resolves each name with
`EnumNames::fromString<ColorManager::Type>(typeName)`, skipping `ColorManager::Transparent` exactly as the old
map did by omitting it.

### Checkboxes

- [x] Create `src/Tests/UnitTests/ConfigRegistryTests.cpp` (`juce::UnitTest("ConfigRegistry", "Graphics")`,
  registry-lookup category) with these cases first:
  - [x] "every ColorManager and FontManager name round-trips" — for each name in `allNames()`,
    `toString(*fromString(name)) == name`.
  - [x] "every ConfigKeys name round-trips" — the same for `EdgeType`, `StateColorType`, `PanelType` and
    `TextEntryType`.
  - [x] "a misspelt name is refused" — `fromString<FontManager::Type>("main")` is empty.
- [x] Write `scripts/generate_enum_names.py`.
- [x] Add the glob exclusion and the custom command to `CMakeLists.txt`.
- [x] Add `src/Core/Reflection/Generated/` to `.gitignore`.
- [x] Make `scripts/check_comments.py` skip any path with a `Generated` component, in both the full scan
  and `files_since()`.
- [x] Create `src/Core/Reflection/EnumNames.h` with `python scripts/new_file.py --type header --name EnumNames --dest src/Core/Reflection`.
- [x] Swap `ColorManager`'s name map for `EnumNames`.
- [x] Ask the developer to compile (reconfigure first); then run `python scripts/run_unit_tests.py`.
- [x] Add the script to `CLAUDE.md`'s scripts table: "Writes the enum name tables the console and skins read; run by CMake, never by hand."
- [x] Add `Core/Reflection/`, `Core/Reflection/Generated/` (gitignored, build output) and the script to `docs/structure.md`.
- [x] Create the mirrored doc for `EnumNames.h`, recording why names are generated rather than written or macro-built.
- [x] Add a lesson with `scripts/manage_lessons.py` if the VS generator needed anything beyond the snippet above.
- [x] Commit `feat(reflection): generate enum name tables`.

## 2. Field codecs and field tables

The typed text conversion every field write goes through, which is the validator §14 shares with skins.

### `src/Core/Reflection/FieldCodec.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Reflection/EnumNames.h"

#include <optional>
#include <vector>

/**
    Converts one field type to and from text.

    Every specialisation provides:
        static juce::String typeName();
        static juce::String format(const T& value);
        static std::optional<T> parse(const juce::String& text);   // std::nullopt when the text is not a T

    parse() trims surrounding whitespace first, and format() then parse() gives back the same value
    exactly, which is what lets a skin or a console write a value back unchanged. There is no primary
    definition, so a config field of an unsupported type fails to compile.
*/
template <typename T>
struct FieldCodec;
```

| Type | `typeName()` | `format()` | `parse()` accepts |
|---|---|---|---|
| `int` | `"int"` | `std::to_chars` | `std::from_chars` consuming the whole text |
| `float` | `"float"` | `std::to_chars` shortest round-trip form | `std::from_chars` consuming the whole text |
| `double` | `"double"` | as `float` | as `float` |
| `bool` | `"bool"` | `true` / `false` | `true` / `false` only |
| `juce::String` | `"string"` | the value wrapped in double quotes | text wrapped in one pair of double quotes (removed), or bare text |
| `juce::Colour` | `"colour"` | `RRGGBB`, or `AARRGGBB` when not opaque, uppercase | an optional `#` then exactly 6 or 8 hex digits |
| `juce::Justification` | `"justification"` | the name below matching the flags exactly, else the integer flags | a name below, or an integer |
| `std::vector<double>` | `"list of numbers"` | `[a, b, c]`, each as `double` | optional brackets around comma-separated doubles; `[]` is empty |
| any `ReflectedEnum` | `EnumNames::typeName<T>()` | `EnumNames::toString` | `EnumNames::fromString` |
| `std::optional<T>` | `"<inner> or none"` | `none`, or the inner format | `none`, or the inner parse |

Justification names: `left`, `right`, `horizontallyCentred`, `top`, `bottom`, `verticallyCentred`,
`horizontallyJustified`, `centred`, `centredLeft`, `centredRight`, `centredTop`, `centredBottom`, `topLeft`,
`topRight`, `bottomLeft`, `bottomRight`, each mapped to the `juce::Justification` constant of that name.

### `src/Core/Reflection/FieldTable.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Reflection/FieldCodec.h"

#include <functional>
#include <optional>
#include <vector>

/** An inclusive range a numeric field's value must fall in. */
struct FieldBounds
{
    double min;
    double max;

    /** The range every size-like field takes: zero up to far more than any window. */
    [[nodiscard]] static constexpr FieldBounds nonNegative() noexcept { return { 0.0, 100000.0 }; }
};

/** One named field of `Config`: how to print it and how to write it from text. */
template <typename Config>
struct FieldDescriptor
{
    juce::String name;
    juce::String typeName;

    std::function<juce::String(const Config&)> format;

    /**
        Parses `text` and, only if it is valid, stores it in the config.

        Fails with "expected <typeName>, got '<text>'" when the text does not parse, and with
        "<value> is outside <min>..<max>" when it breaks the field's bounds; the config is untouched on failure.
    */
    std::function<juce::Result(Config&, const juce::String&)> parse;
};

/** Every field of one config type, in declaration order. */
template <typename Config>
using FieldTable = std::vector<FieldDescriptor<Config>>;

/** Builders for field-table entries, and the one lookup over a table. */
class Fields
{
public:
    Fields() = delete;

    /**
        An entry reading and writing a data member directly.

        @param bounds checked after parsing when T is arithmetic, or an optional of arithmetic holding a value;
                      ignored for every other type.
    */
    template <typename Config, typename T>
    [[nodiscard]] static FieldDescriptor<Config> member(const juce::String& name, T Config::* pointer,
                                                        std::optional<FieldBounds> bounds = std::nullopt);

    /** An entry for a value that is not a single data member; the template arguments are explicit. */
    template <typename Config, typename T>
    [[nodiscard]] static FieldDescriptor<Config> accessor(const juce::String& name,
                                                          std::function<T(const Config&)> get,
                                                          std::function<void(Config&, const T&)> set,
                                                          std::optional<FieldBounds> bounds = std::nullopt);

    /** The entry named `name`, or nullptr. */
    template <typename Config>
    [[nodiscard]] static const FieldDescriptor<Config>* find(const FieldTable<Config>& table,
                                                             const juce::String& name);
};
```

All three are defined inline below the class; `member()` builds an `accessor()` from the pointer.

### Checkboxes

- [x] Add these cases to `ConfigRegistryTests.cpp` first:
  - [x] "every codec round-trips its own output" — `0.1f`, `-3`, `true`, `"Name"`, `Colour(0x801A1A2E)`,
    `Justification::centredLeft`, `{1.0, 2.5}`, `std::optional<int>()`, `ConfigKeys::TextEntry_Margin`.
  - [x] "a codec refuses what is not its type" — `"12px"` as `int`, `"1.2.3"` as `float`, `"yes"` as `bool`,
    `"#12345"` as colour, `"[1, x]"` as a list.
  - [x] "a bounded member refuses a value outside its bounds and leaves the config alone" — a test-local
    struct with an `int` member bounded by `nonNegative()` refuses `-1` and keeps its value.
- [x] Create `FieldCodec.h` and `FieldTable.h` with `new_file.py --type header` under `src/Core/Reflection`.
- [x] Run the unit suite until green.
- [x] Create both mirrored docs, recording why `to_chars` (exact round trip) and why bounds are optional.
- [x] Add both files to `docs/structure.md`.
- [x] Commit `feat(reflection): add field codecs and field tables`.

## 3. Every config describes its fields

Mechanical: each config gains one table, so nothing about a config is reachable by name until this chapter is done.

The shape, shown on `EdgeConfig`:

```cpp
#include "Core/Reflection/FieldTable.h"

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<EdgeConfig>& describeFields()
    {
        static const FieldTable<EdgeConfig> table {
            Fields::member("top",    &EdgeConfig::top,    FieldBounds::nonNegative()),
            Fields::member("right",  &EdgeConfig::right,  FieldBounds::nonNegative()),
            Fields::member("bottom", &EdgeConfig::bottom, FieldBounds::nonNegative()),
            Fields::member("left",   &EdgeConfig::left,   FieldBounds::nonNegative()),
        };

        return table;
    }
```

The rules every table follows:

- It sits in the `public:` section directly after `operator==`.
- It has one entry per private data member, in declaration order, named exactly as the member.
- A member gets `FieldBounds::nonNegative()` when its name contains `Width`, `Height`, `Size`, `Gap`,
  `Radius`, `Thickness` or `Spacing`, or is exactly `height`; every other member is unbounded.
- `StateColorConfig` is the one exception: `base` is a member entry, and `hover` and `select` are
  `Fields::accessor<StateColorConfig, ColorManager::Type>` entries whose getter is `resolve(State::…)` and
  whose setter writes `states[State::…]`.

The 39 headers:

`Generate/Overtone/OvertoneConfig.h`, `Generate/Overtone/Units/EffectsStripConfig.h`,
`Generate/Overtone/Units/HarmonicEditorConfig.h`, `Generate/Overtone/Units/HarmonicGlobalsConfig.h`,
`Generate/Overtone/Units/InsertSlotConfig.h`, `Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h`,
`Generate/Overtone/Units/Views/WaveformComputedViewConfig.h`,
`Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h`, `Generate/Overtone/Units/WaveformDisplayConfig.h`,
`Graphics/Configs/Components/BoxSliderHorizontalConfig.h`, `Graphics/Configs/Components/BoxSliderVerticalConfig.h`,
`Graphics/Configs/Components/ButtonIconConfig.h`, `Graphics/Configs/Components/ButtonTextConfig.h`,
`Graphics/Configs/Components/CurveEditorConfig.h`, `Graphics/Configs/Components/FloatingWindowConfig.h`,
`Graphics/Configs/Components/HeaderConfig.h`, `Graphics/Configs/Components/KnobConfig.h`,
`Graphics/Configs/Components/MenuDropdownConfig.h`, `Graphics/Configs/Components/MenuItemConfig.h`,
`Graphics/Configs/Components/ModulationRowConfig.h`, `Graphics/Configs/Components/PanelConfig.h`,
`Graphics/Configs/Components/ScrollBarHorizontalConfig.h`, `Graphics/Configs/Components/TextEntryConfig.h`,
`Graphics/Configs/Components/TextLabelDraggableConfig.h`, `Graphics/Configs/Components/TextLabelStaticConfig.h`,
`Graphics/Configs/Components/ViewportHorizontalConfig.h`, `Graphics/Configs/Components/ViewportVerticalConfig.h`,
`Graphics/Configs/Shared/EdgeConfig.h`, `Graphics/Configs/Shared/StateColorConfig.h`,
`Graphics/Configs/Units/MusicalScaleConfig.h`, `Graphics/Configs/Units/OutputSectionConfig.h`,
`Graphics/Configs/Units/ParameterPopupConfig.h`, `Graphics/Configs/Units/PresetBrowserConfig.h`,
`Graphics/Configs/Units/TuningConfig.h`, `Modulation/Ahdsr/AhdsrConfig.h`, `Modulation/Ahdsr/AhdsrGraphConfig.h`,
`Modulation/Lfo/LfoConfig.h`, `Modulation/ModulationBarConfig.h`, `Modulation/ModulationChipConfig.h`.

### Checkboxes

- [x] Add `describeFields()` to all 39 headers, following the rules above.
- [x] Append to `docs/conventions.md` → "Component and config architecture": "Every config declares
  `describeFields()`, one entry per data member in declaration order, so a new field is live-editable and
  skinnable the moment it exists."
- [x] Ask the developer to compile; a field of an unsupported type is a compile error naming `FieldCodec`.
- [x] Update each touched config's mirrored doc only where its design reasoning changed, which is none
  except `StateColorConfig`'s (why hover and select are accessors).
- [x] Commit `feat(reflection): every config describes its fields`.

Not testable on its own; chapter 4's round-trip case covers every table.

## 4. `ConfigRegistry`

The one place a dot-path is resolved to a config field or a palette colour, read, written or completed.

### Declaration — `src/Graphics/Configs/ConfigRegistry.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>
#include <vector>

/** A parsed address: a palette path leaves `field` empty. */
struct ConfigPath
{
    juce::String family;
    juce::String key;
    juce::String field;

    /** "Family.Key.field", or "Family.Key" for a palette path. */
    [[nodiscard]] juce::String toString() const;
};

/** The result of parsing a path: exactly one of the two is set. */
struct ConfigPathParse
{
    std::optional<ConfigPath> path;
    juce::String error;
};

/** The result of a write: on failure `error` says why and nothing changed. */
struct ConfigSetOutcome
{
    bool ok = false;
    juce::String error;
    juce::String oldValue;
    juce::String newValue;
};

/** What a partial path can become, one level deep. */
struct ConfigPathCompletion
{
    // Full paths, without the "config." prefix, whose last segment starts with the partial's last segment.
    juce::StringArray candidates;

    // Whether the candidates are complete paths rather than a family or a key still needing a segment.
    bool leaf = false;
};

/** One addressable family: a config type over its ConfigKeys enum, or the palette. */
class ConfigFamily
{
public:
    virtual ~ConfigFamily() = default;

    /** The config type's name without "Config", or "Color" for the palette. */
    [[nodiscard]] virtual juce::String getName() const = 0;

    /** Every key's name, in enum declaration order. */
    [[nodiscard]] virtual juce::StringArray getKeyNames() const = 0;

    /** Every field's name in table order; empty for the palette, whose keys are its values. */
    [[nodiscard]] virtual juce::StringArray getFieldNames() const = 0;

    /** The field's codec type name; `field` is ignored by the palette. */
    [[nodiscard]] virtual juce::String getTypeName(const juce::String& field) const = 0;

    /** The formatted value, or std::nullopt for an unknown key or field. */
    [[nodiscard]] virtual std::optional<juce::String> getValue(const juce::String& key,
                                                               const juce::String& field) const = 0;

    /** Validates and writes one value through the owning manager's own setter. */
    virtual ConfigSetOutcome setValue(const juce::String& key, const juce::String& field,
                                      const juce::String& text) = 0;
};

/**
    Resolves dot-paths against every config family and the palette.

    Holds no values of its own: every read and write goes to ConfigFactory or ColorManager, so a write
    restyles every component using that key, in every open instance. It does not log and does not
    repaint; callers decide both.

    Singleton, message thread only, like the two managers it reads.
*/
class ConfigRegistry
{
public:
    static ConfigRegistry& getInstance();

    ConfigRegistry(const ConfigRegistry&) = delete;
    ConfigRegistry& operator=(const ConfigRegistry&) = delete;

    /**
        Parses "Family.Key.field", or "Color.Name" for the palette, naming the first segment that is wrong.

        Errors: "unknown family 'X'", "unknown key 'Y' in Header", "unknown field 'z' in Header",
        "Header paths are Header.<Key>.<field>", "Color paths are Color.<Name>".
    */
    [[nodiscard]] ConfigPathParse parsePath(const juce::String& text) const;

    [[nodiscard]] std::optional<juce::String> get(const ConfigPath& path) const;
    ConfigSetOutcome set(const ConfigPath& path, const juce::String& text);
    [[nodiscard]] juce::String getTypeName(const ConfigPath& path) const;

    /** Every addressable path, family by family in registration order. */
    [[nodiscard]] juce::StringArray getAllPaths() const;

    /** Completes the last segment of `partialPath`, given that every earlier segment names something real. */
    [[nodiscard]] ConfigPathCompletion complete(const juce::String& partialPath) const;

    /** The family named `name`, or nullptr. */
    [[nodiscard]] const ConfigFamily* findFamily(const juce::String& name) const;

private:
    /** Registers every family below, the palette last. */
    ConfigRegistry();

    std::vector<std::unique_ptr<ConfigFamily>> families;
};
```

### Implementation — `ConfigRegistry.cpp`

- A private template in the `.cpp`, `ConfigFamilyOf<Config, Key>`, holds the family name and two
  member-function pointers, `const Config& (ConfigFactory::*)(Key)` and `void (ConfigFactory::*)(Key, const Config&)`.
- Its `setValue()` copies the current config, calls the field's `parse` on the copy, and only on success
  hands the copy to the setter; a `std::out_of_range` from the getter becomes the error "<Family>.<Key> is not populated".
- `PaletteFamily` (also `.cpp`-local) lists `EnumNames::allNames<ColorManager::Type>()` minus `Transparent`,
  and reads and writes through `ColorManager::get`/`set` with `FieldCodec<juce::Colour>`.
- The constructor registers, in this order, each as `ConfigFamilyOf<XConfig, ConfigKeys::XType>("X", &ConfigFactory::getXConfig, &ConfigFactory::setXConfig)`:
  `Ahdsr`, `AhdsrGraph`, `BoxSliderHorizontal`, `BoxSliderVertical`, `ButtonIcon`, `ButtonText`, `CurveEditor`,
  `Edge`, `EffectsStrip`, `FloatingWindow`, `HarmonicEditor`, `HarmonicGlobals`, `Header`, `InsertSlot`, `Knob`,
  `Lfo`, `MenuDropdown`, `MenuItem`, `ModulationBar`, `ModulationChip`, `ModulationRow`, `MusicalScale`,
  `OutputSection`, `Overtone`, `Panel`, `ParameterPopup`, `PresetBrowser` (over `ConfigKeys::PresetType`),
  `ScrollBarHorizontal`, `SpectrumMeasuredView`, `StateColor`, `TextEntry`, `TextLabelDraggable`,
  `TextLabelStatic`, `Tuning`, `ViewportHorizontal`, `ViewportVertical`, `WaveformComputedView`,
  `WaveformDisplay`, `WaveformMeasuredView`, then `Color`.
- `complete()` splits on `.`; with one segment it matches family names (leaf false); with two it matches that
  family's keys (leaf true for the palette, false otherwise); with three it matches field names (leaf true).

### Checkboxes

- [x] Add these cases to `ConfigRegistryTests.cpp` first:
  - [x] "every path reads a value" — `getAllPaths()` is non-empty and `get()` returns a value for each.
  - [x] "writing every path's own value back changes nothing" — for each path, `set(path, *get(path))`
    succeeds and `get()` returns the same text.
  - [x] "a write reaches the factory" — `Edge.TextEntry_Margin.top = 7` makes
    `ConfigFactory::getInstance().getEdgeConfig(ConfigKeys::TextEntry_Margin).getTop()` 7; restore.
  - [x] "a wrong type is refused and the value kept" — `Edge.TextEntry_Margin.top = abc`.
  - [x] "an unknown enum name is refused" — `TextEntry.TextEntry.font = Nope`.
  - [x] "a bound is enforced" — `Edge.TextEntry_Margin.top = -1`.
  - [x] "an optional accepts none" — `TextEntry.TextEntry.marginKey = none`, then restore.
  - [x] "the palette reads and writes hex" — `Color.Background_1 = #1A1A2E` reads back `1A1A2E` and
    `ColorManager::get` returns `0xFF1A1A2E`; restore.
  - [x] "Transparent is not addressable" — `parsePath("Color.Transparent")` fails.
  - [x] "a malformed path names what is wrong" — each of the five error forms above.
  - [x] "completion goes one level at a time" — `"Hea"` gives `Header` (not leaf); `"Color.Background_"`
    gives the four `Background_*` names (leaf); `"Edge.TextEntry_Margin.t"` gives `top` (leaf).
- [x] Create `ConfigRegistry.h` / `.cpp` with `new_file.py --type cpp` in `src/Graphics/Configs`.
- [x] Run the unit suite until green.
- [x] Add `ConfigRegistry` to `docs/structure.md` and create its mirrored doc, recording why it holds no
  values and why the palette is a family.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Commit `feat(reflection): add the config registry`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 3 and mark it active.
