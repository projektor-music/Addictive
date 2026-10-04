# Manual 1 — Content model

Sequenced set, in order: **manual-1** (this) → manual-2 rendering and viewer → manual-3 anchors → manual-4 manual mode → manual-5 content → manual-6 PDF.

Builds the headless half of the manual system: the Markdown-subset parser, the library that loads `res/manual/**`, the level preference and the `manual.reload` command (design: `docs/plugin-vision.md` §9 "Implementation design").

## Status

- **Finished** 2026-10-04; manual-2 is now the active plan of the set.
- Last completed: chapter 6.
- Next: nothing.
- Drift: `scripts/check_comments.py` bans the words "chapter", "plan" and ".md" in comments, so every comment this plan quotes is reworded around them (for example "manual file", "contents file", "Markdown page").

## Files to be touched

| File | Change |
|---|---|
| `CMakeLists.txt` | `*.md` and `*.png` join the BinaryData glob; `ADDICTIVE_MANUAL_SOURCE_DIR` definition |
| `src/Manual/ManualLevel.h` | new, header-only |
| `src/Manual/ManualMarkdown.h/.cpp` | new |
| `src/Manual/ManualLibrary.h/.cpp` | new |
| `src/Core/Managers/UserSettingsManager.h/.cpp` | `manualLevel`, `manualViewerInOsWindow` |
| `src/Console/CommandInterpreter.h/.cpp` | `manual.reload` |
| `src/Tests/UnitTests/ManualCoverageTests.cpp` | new |
| `res/manual/contents.md`, `res/manual/interface.md` | new |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md` | updated |
| `docs/human-documentation/src/Manual/*.md` | new mirrors |

## Shared rules for every chapter

- Create every `.h/.cpp` pair with `python scripts/new_file.py --name <Name> --type cpp --dest src/Manual` and every header-only file with `--type header`.
- Run `python scripts/check_comments.py` before each commit; it must report 0 findings.
- Each new `src/` file gets a mirrored doc under `docs/human-documentation/src/` and a line in `docs/structure.md`, in the same commit.
- Message thread only applies to every class in this plan; state it once in each class's header comment.

---

## 1. Build inputs and the level preference

The manual's files must reach BinaryData and the level must persist before anything reads them.

- [x] In `CMakeLists.txt`, add `"${CMAKE_CURRENT_SOURCE_DIR}/res/*.md"` and `"${CMAKE_CURRENT_SOURCE_DIR}/res/*.png"` to the `BINARY_RESOURCES` glob and update its comment to name manual pages and images.
- [x] In `CMakeLists.txt`, add `ADDICTIVE_MANUAL_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/res/manual"` to the `target_compile_definitions(Addictive PUBLIC ...)` list.
- [x] Create `src/Manual/ManualLevel.h`:

```cpp
#pragma once
#include <JuceHeader.h>

/** The three expertise levels; a level renders its own band and every band below it. */
enum class ManualLevel { Beginner = 0, Advanced = 1, Expert = 2 };

/** How many levels exist, and so how many bands an entry can hold. */
inline constexpr int manualLevelCount = 3;

/** "Beginner", "Advanced" or "Expert" -- also the band heading text a manual file uses. */
[[nodiscard]] inline juce::String manualLevelName(ManualLevel level)
{
    switch (level)
    {
        case ManualLevel::Beginner: return "Beginner";
        case ManualLevel::Advanced: return "Advanced";
        case ManualLevel::Expert:   return "Expert";
    }
    return "Beginner";
}

/** `index` clamped into 0..2 and cast, so a hand-edited settings file can never hold an invalid level. */
[[nodiscard]] inline ManualLevel manualLevelFromIndex(int index)
{
    return static_cast<ManualLevel>(juce::jlimit(0, manualLevelCount - 1, index));
}
```

- [x] Add to `UserSettingsManager.h`, beside the keyboard-navigation pair, following the existing one-getter/one-setter shape:

```cpp
/** The manual's expertise level as 0 Beginner, 1 Advanced, 2 Expert; defaults to 0. */
[[nodiscard]] int getManualLevel() const;

/** Stores the manual level, clamped to 0..2; nothing is written to disk. */
void setManualLevel(int level);

/** Whether the manual viewer lives in its own OS window rather than the editor; defaults to false. */
[[nodiscard]] bool isManualViewerInOsWindow() const;

/** Stores which host the manual viewer lives in; nothing is written to disk. */
void setManualViewerInOsWindow(bool inOsWindow);

// private:
int manualLevel = 0;
bool manualViewerInOsWindow = false;
```

- [x] In `UserSettingsManager.cpp`, read and write both under the JSON keys `"manualLevel"` and `"manualViewerInOsWindow"`, clamping `manualLevel` with `juce::jlimit(0, 2, ...)` on load.
- [x] Commit: `feat(manual): manual files reach BinaryData and the level persists`.

Not testable beyond the existing `UserSettingsManagerTests`; nothing here has a right answer of its own.

## 2. The Markdown subset parser

The plugin renders its own subset of Markdown, so the parser is the one place that decides what a manual file means.

- [x] Create `src/Tests/UnitTests/ManualCoverageTests.cpp` (category `"Graphics"`, class `ManualCoverageTests`, name `"ManualCoverage"`, static instance `manualCoverageTests`) and write these parser cases first, each against `ManualMarkdown::parse()`:
  - `# Tuning {#tuning}` gives one Heading block, level 1, text `Tuning`, anchor `tuning`.
  - `### Beginner` gives a Heading block, level 3, empty anchor.
  - Two adjacent text lines give one Paragraph whose spans join them with one space.
  - `**a** *b* _c_ `d` [e](#f)` gives five spans: bold `a`, italic `b`, italic `c`, code `d`, and `e` with `linkAnchor` `f`, separated by plain-space spans.
  - `\*x\*` gives the literal text `*x*`.
  - `- a` / `- b` gives one BulletList with two items; `1. a` / `2. b` gives one NumberedList.
  - A fenced block keeps its inner lines verbatim, newlines included, in `code`.
  - A header row, a `|---|---|` separator and one body row give a Table whose `rows` holds two rows of two cells.
  - `![Alt text](knob.png)` alone on a line gives an Image with `imageFile` `knob.png` and `imageAlt` `Alt text`.
  - `#### Deep`, `> quote`, `<b>x</b>`, `---`, a nested list item and `[x](https://a.b)` each add exactly one problem naming its line number.
  - An unterminated fence adds one problem and keeps the code block.
- [x] Add `beginTest("the subset parser")` as the first section; run `python scripts/run_unit_tests.py --filter ManualCoverage` and confirm it fails to compile or fails, since the parser does not exist yet.
- [x] Create `src/Manual/ManualMarkdown.h` with exactly this public surface:

```cpp
#pragma once
#include <JuceHeader.h>
#include <vector>

/** One run of inline text with a single style. */
struct ManualSpan
{
    juce::String text;
    bool bold = false;
    bool italic = false;
    bool code = false;

    // Non-empty when this run is a link; the anchor it points at, without the '#'.
    juce::String linkAnchor;

    bool operator==(const ManualSpan&) const = default;
};

/** One block of a parsed manual file. Which fields mean anything depends on `kind`. */
struct ManualBlock
{
    enum class Kind { Heading, Paragraph, BulletList, NumberedList, CodeBlock, Table, Image };

    Kind kind = Kind::Paragraph;

    // Heading only: 1, 2 or 3, and the {#anchor} without braces or '#', empty when absent.
    int headingLevel = 0;
    juce::String anchor;

    // Heading and Paragraph.
    std::vector<ManualSpan> spans;

    // BulletList and NumberedList: one span run per item.
    std::vector<std::vector<ManualSpan>> items;

    // CodeBlock: the fenced lines verbatim, joined with '\n'.
    juce::String code;

    // Table: rows[0] is the header row; each row is its cells, each cell a span run.
    std::vector<std::vector<std::vector<ManualSpan>>> rows;

    // Image: the file name as written, and its alt text.
    juce::String imageFile;
    juce::String imageAlt;
};

/** What parse() produces: the blocks, and every out-of-subset construct it met, as "line N: reason". */
struct ManualParseResult
{
    std::vector<ManualBlock> blocks;
    juce::StringArray problems;
};

/** The manual's Markdown subset, and the only code that decides what a manual file means. */
namespace ManualMarkdown
{
    /** Parses one whole file; never throws, and out-of-subset text is kept as paragraph text with a problem recorded. */
    [[nodiscard]] ManualParseResult parse(const juce::String& text);

    /** Parses one line's inline markup into spans, appending a problem for an external link. */
    [[nodiscard]] std::vector<ManualSpan> parseInline(const juce::String& text, int lineNumber,
                                                      juce::StringArray& problems);
}
```

- [x] Implement `ManualMarkdown.cpp` as a line-by-line state machine with these rules, each a one-line comment where it is coded:
  - Strip `\r`; a blank line closes any open paragraph, list or table.
  - `# `, `## `, `### ` open a heading; a trailing ` {#anchor}` with anchor characters `[A-Za-z0-9_.-]` sets `anchor` and is removed from the text.
  - Four or more `#` is a problem and the line becomes paragraph text.
  - ` ``` ` opens a fence until the next ` ``` ` line; the fence's info string is ignored.
  - `- ` or `* ` at column 0 is a bullet item, `<digits>. ` a numbered item; a line indented by two or more spaces continues the last item; an indented marker is a problem and becomes a flat item.
  - A line starting with `|` is a table row; cells split on `|` not preceded by `\`, outer pipes dropped, cells trimmed; the second row must be cells of only `-`, `:` and spaces and is dropped, else it is a problem and the first row is still treated as the header.
  - A line that is exactly `![alt](file)` is an Image.
  - A line starting with `>` or `<`, or that is `---`, `***` or `===` after trimming, is a problem and becomes paragraph text.
  - Anything else joins the open paragraph with a single space.
  - Inline: `**` toggles bold, a single `*` or `_` toggles italic, a backtick pair is code with no markup inside, `[text](#anchor)` is a link, `\` escapes the next character, an unmatched marker is literal text, and a link target not starting with `#` is a problem rendered as its plain text.
- [x] Run the filter until the parser section passes.
- [x] Commit: `feat(manual): the Markdown subset parser`.

## 3. The manual library

One object loads every manual file, orders chapters from `contents.md`, and answers what is documented at a level.

- [x] Add a second section `beginTest("the library")` to `ManualCoverageTests.cpp`, each case building its own `ManualLibrary` and calling `loadFromStrings()`:
  - A two-file manual with `contents.md` listing `a.md` then, indented two spaces, `b.md` gives two chapters in that order with depths 0 and 1.
  - An entry with only a `### Expert` band is not documented at Beginner or Advanced and is documented at Expert.
  - An entry with Beginner and Expert bands renders, at Expert, its heading followed by the Beginner blocks then the Expert blocks.
  - `### Advanced` before `### Beginner` in one entry is a problem.
  - A repeated anchor across two files is a problem.
  - A file missing from `contents.md`, and a `contents.md` line naming no file, are one problem each.
  - A file whose first heading is not a level-1 heading with an anchor is a problem.
  - An `##` heading without an anchor is a problem.
  - Text between an entry heading and its first band heading is a problem.
  - `find("b.entry")` returns the entry and `find("missing")` returns nullptr.
- [x] Run the filter and confirm the new section fails.
- [x] Create `src/Manual/ManualLibrary.h` with exactly this public surface:

```cpp
#pragma once
#include <JuceHeader.h>
#include <array>
#include <map>
#include <vector>

#include "Manual/ManualLevel.h"
#include "Manual/ManualMarkdown.h"

/** One documented element, or one chapter's overview. */
struct ManualEntry
{
    juce::String anchor;
    juce::String title;

    // The anchor of the chapter this entry belongs to; equal to `anchor` for an overview.
    juce::String chapterAnchor;
    bool isChapter = false;

    // Indexed by ManualLevel; an empty vector means the band is absent.
    std::array<std::vector<ManualBlock>, manualLevelCount> bands;

    /** Whether any band at or below `level` is present. */
    [[nodiscard]] bool isDocumentedAt(ManualLevel level) const;
};

/** One manual file: its overview and its entries, in file order. */
struct ManualChapter
{
    juce::String fileName;
    int depth = 0;
    ManualEntry overview;
    std::vector<ManualEntry> entries;
};

/**
    Every manual page, ordered by contents.md, and the questions the interface asks of them.

    Constructible for tests; the plugin shares getInstance(). Broadcasts a change after every load.
*/
class ManualLibrary  : public juce::ChangeBroadcaster
{
public:
    ManualLibrary() = default;

    /** The plugin-wide library; loads BinaryData on first access. */
    [[nodiscard]] static ManualLibrary& getInstance();

    /** Replaces the content with every `.md` and `.png` in BinaryData. */
    void loadFromBinaryData();

    /** Replaces the content with every `.md` and `.png` under `folder`, recursively; returns false and changes nothing when `folder/contents.md` does not exist. */
    bool loadFromFolder(const juce::File& folder);

    /** Replaces the content with `markdownFiles` (file name -> text) and no images; the test seam. */
    void loadFromStrings(const std::map<juce::String, juce::String>& markdownFiles);

    /** `res/manual` in the source tree this build came from, which exists only on the developer's machine. */
    [[nodiscard]] static juce::File getSourceFolder();

    /** Chapters in contents.md order, depth-first. */
    [[nodiscard]] const std::vector<ManualChapter>& getChapters() const noexcept { return chapters; }

    /** The entry or chapter overview carrying `anchor`, or nullptr. */
    [[nodiscard]] const ManualEntry* find(const juce::String& anchor) const;

    /** Whether `anchor` names an entry or overview documented at `level`. */
    [[nodiscard]] bool isDocumented(const juce::String& anchor, ManualLevel level) const;

    /** `entry`'s heading (level 1 for an overview, 2 otherwise, carrying its anchor) then every band at or below `level`, in order. */
    [[nodiscard]] static std::vector<ManualBlock> render(const ManualEntry& entry, ManualLevel level);

    /** The whole manual at `level`: render() of every overview and entry documented at it, chapter by chapter. */
    [[nodiscard]] std::vector<ManualBlock> renderAll(ManualLevel level) const;

    /** Every parse and structure problem from the last load, each prefixed with its file name. */
    [[nodiscard]] const juce::StringArray& getProblems() const noexcept { return problems; }

    /** The image loaded under `fileName`, or an invalid image. */
    [[nodiscard]] juce::Image getImage(const juce::String& fileName) const;

    /** How many files the last load read, for the reload command's report. */
    [[nodiscard]] int getFileCount() const noexcept { return fileCount; }

private:
    /** Builds chapters, the anchor index and problems from file texts and images, then broadcasts. */
    void build(const std::map<juce::String, juce::String>& markdownFiles, std::map<juce::String, juce::Image> images);

    /** One file's blocks split into its overview and entries, appending structure problems. */
    [[nodiscard]] ManualChapter buildChapter(const juce::String& fileName, int depth, const ManualParseResult& parsed);

    std::vector<ManualChapter> chapters;

    // Anchor -> (chapter index, entry index or -1 for the overview).
    std::map<juce::String, std::pair<int, int>> index;

    std::map<juce::String, juce::Image> images;
    juce::StringArray problems;
    int fileCount = 0;
    bool loaded = false;
};
```

- [x] Implement `ManualLibrary.cpp` with these rules:
  - `contents.md` is read line by line: a line `<2n spaces>- <name>.md` lists `<name>.md` at depth `n`; any other non-blank line is a problem; it is never a chapter itself.
  - A chapter file must open with a level-1 heading carrying an anchor, and may hold only that one level-1 heading.
  - Blocks between the level-1 heading and the first band heading are a problem and are dropped.
  - A level-2 heading opens an entry and must carry an anchor.
  - A level-3 heading must read exactly `Beginner`, `Advanced` or `Expert`, at most once each per entry and in that order; every following block until the next heading of level 2 or 3 belongs to it.
  - A duplicate anchor anywhere is a problem and the later one is not indexed.
  - Duplicate file names under the folder are a problem.
  - `loadFromBinaryData()` walks `BinaryData::namedResourceList` up to `BinaryData::namedResourceListSize`, takes each `BinaryData::originalFilenames[i]`, reads `.md` as UTF-8 text and `.png` with `juce::ImageCache::getFromMemory`.
  - `getInstance()` holds a function-local static and calls `loadFromBinaryData()` once on first access.
  - `getSourceFolder()` returns `juce::File(ADDICTIVE_MANUAL_SOURCE_DIR)`.
  - Parser problems are kept, prefixed `"<file>: "`.
- [x] Run the filter until both sections pass.
- [x] Commit: `feat(manual): the library that loads and orders the manual`.

## 4. The shipped skeleton

The built-in manual must exist and be problem-free from the first build.

- [x] Create `res/manual/contents.md` containing exactly `- interface.md`.
- [x] Create `res/manual/interface.md`:

```markdown
# Addictive {#interface}

### Beginner

Addictive is a synthesiser built to get you from a blank patch to a finished sound quickly.
```

- [x] Add a third section `beginTest("the shipped manual")` asserting `ManualLibrary` built with `loadFromBinaryData()` has an empty `getProblems()` and at least one chapter.
- [x] Run the filter until it passes.
- [x] Commit: `feat(manual): the built-in manual skeleton`.

## 5. The reload command

Authoring reads the source folder live, so a text edit shows without a rebuild.

- [x] In `CommandInterpreter`, add `"manual.reload"` to `getCommandNames()` in alphabetical position and a `runManualReload()` private method declared as `/** Runs manual.reload. */`.
- [x] `runManualReload()` calls `ManualLibrary::getInstance().loadFromFolder(ManualLibrary::getSourceFolder())`; on false it logs an Error naming the folder, else an Info line `Manual reloaded: <n> files` and one Warning per problem.
- [x] Add the help line `"manual.reload  re-reads the manual from the source folder"`.
- [x] Commit: `feat(console): manual.reload re-reads the manual from disk`.

Not testable: the outcome depends on the developer's source folder.

## 6. Documentation

- [x] `docs/conventions.md` Testing rule 5: append "It was raised to 53 on 2026-10-04 for the manual system's `ManualCoverageTests`."
- [x] `docs/conventions.md` "Manual & preset system": add one bullet stating the file format (chapter `#` heading with anchor, `##` entries with anchors, `###` band headings in order) and that `contents.md` orders chapters.
- [x] `docs/glossary.md`: add **Manual chapter**, **Manual entry** and **Band**, one sentence each.
- [x] `docs/structure.md`: add `res/manual/` and `src/Manual/` with every file from this plan; add the `.md`/`.png` resource note to the `res/` line.
- [x] Tick every box above, set Status to "finished", set manual-2's Status to active and remove its ⛔ banner.
- [x] Commit: `docs(manual): record the content model`.
