# Console polish 1 of 2 — layout and log

The set runs **1 layout and log** → 2 completion dropdown → default skin file → visual fixes (the chip assignment menu was done first, at the developer's call).

The console's testing round found its control row unintuitive and its log unselectable, so this plan gives it a header menu, a normal command row and a read-only text log in a monospace font.

## Status

- **Finished 2026-10-02**; console polish 2 is now the active plan.
- **Last completed:** chapter 3.
- **Next:** nothing.
- **Drift:** none; written against `master` at `5949b6c`.
- **Decisions already taken, so nothing below is open:** the console draws its own header with a menu button in both hosts; the menu holds a Log Level submenu and a Detach/Attach entry, replacing the level dropdown and the Swap Window button; the send button is a square on the right and the command field fills the rest; the log is a read-only `juce::TextEditor` (scrollbar, selection, copy), which drops fill-from-bottom; the console's log and command field use JetBrains Mono (SIL OFL), not the italic Main font.
- **Developer's reasoning, recorded:** the four evenly spaced controls made the console "not intuitive", and a console should look like one.
- **Tests:** no new test file; `LogHistoryTests` gains a snapshot case and `ConfigFactoryTests`' two console round trips follow the new constructors.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `res/Fonts/Mono.ttf`, `res/Fonts/jetbrains_mono/` | 1 | New; JetBrains Mono NL Regular and its licence. |
| `res/Fonts/FONTS.txt` | 1 | Lists `Mono.ttf`. |
| `CMakeLists.txt` | 1 | The resource glob takes `*.ttf`. |
| `src/Core/Managers/FontManager.h` / `.cpp` | 1 | `FontManager::Mono`. |
| `src/Core/Logging/LogHistory.h` / `.cpp` | 1 | `LogSnapshot` and `getSnapshot()`. |
| `src/Tests/UnitTests/LogHistoryTests.cpp` | 1 | Snapshot case. |
| `src/Graphics/Configs/ConfigKeys.h` | 2 | Console keys added and removed. |
| `src/Graphics/Configs/Components/TextTerminalConfig.h` | 2 | Rewritten for the text-editor terminal. |
| `src/Graphics/Components/General/TextTerminalComponent.*` → `src/Graphics/Components/TextEditor/TextTerminalComponent.*` | 2 | Moved and rewritten on `BaseTextEditorComponent`. |
| `src/Console/ConsoleConfig.h` | 3 | Header, menu and new constructor. |
| `src/Console/ConsoleComponent.h` / `.cpp` | 3 | Header menu, square send button, incremental log mirroring. |
| `src/Console/ConsoleController.h` / `.cpp` | 3 | Tells the console which host it is in. |
| `src/Graphics/Configs/ConfigFactory.cpp` | 2, 3 | Console entries. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 2, 3 | Round-trip rebuilds follow the new constructors. |
| `docs/structure.md`, `docs/conventions.md`, `docs/plugin-vision.md`, `docs/lessons.md` | 1–3 | See each chapter. |
| `docs/human-documentation/…` | 2, 3 | Terminal doc moved, console docs updated. |

## 1. The monospace font and the log snapshot

The two foundations the console needs: a font every OS renders the same, and a log read that cannot tear.

### The font

- Download `https://github.com/JetBrains/JetBrainsMono/releases/download/v2.304/JetBrainsMono-2.304.zip` into the scratchpad, extract `fonts/ttf/JetBrainsMonoNL-Regular.ttf` (the no-ligatures cut, so `->` and `!=` stay as typed) and `OFL.txt`.
- Copy both into `res/Fonts/jetbrains_mono/`, and copy the `.ttf` again as `res/Fonts/Mono.ttf`, which becomes `BinaryData::Mono_ttf`.
- `CMakeLists.txt`'s `BINARY_RESOURCES` glob gains `"${CMAKE_CURRENT_SOURCE_DIR}/res/*.ttf"`, and its comment becomes "fonts (.otf, .ttf) and skin config (.json)".

`FontManager.h`:

```cpp
    enum Type
    {
        Main,
        Header,
        Header_italic,
        Small,
        Icon,
        Mono
    };

    /** The alias names as strings, parallel to Type. Nothing in src/ reads this today. */
    const char* TypeStrings[6] = { "Main", "Header", "Header_italic", "Small", "Icon", "Mono" };
```

`FontManager::loadFonts()` gains:

```cpp
    fonts[Mono] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::Mono_ttf, BinaryData::Mono_ttfSize)));
```

`FONTS.txt` gains `Mono.ttf -> JetBrains Mono NL, Regular (jetbrains_mono/JetBrainsMonoNL-Regular.ttf), SIL OFL 1.1, licence in jetbrains_mono/OFL.txt` and lists `jetbrains_mono/` under the source families.

### `LogHistory`

Declared after `LogEntry`:

```cpp
/** Every kept line and the sequence they correspond to, read under one lock so the two cannot disagree. */
struct LogSnapshot
{
    std::vector<LogEntry> entries;
    juce::uint64 sequence = 0;
};
```

Member, after `getSequence()`:

```cpp
    /** A copy of every kept line, oldest first, with the sequence number of the newest. */
    [[nodiscard]] LogSnapshot getSnapshot() const;
```

The body takes `lock`, copies `entries` and loads `sequence`; this is consistent because `append()` increments `sequence` while holding the same lock.

### Checkboxes

- [x] Add "a snapshot's sequence matches its entries" to `LogHistoryTests.cpp` first: three `add()` calls, then `getSnapshot().entries.size()` is 3 and `getSnapshot().sequence` equals `getSequence()`.
- [x] Add `LogSnapshot` and `getSnapshot()`.
- [x] Fetch the font, add it to `res/Fonts/`, extend the CMake glob and `FONTS.txt`.
- [x] Add `FontManager::Mono`.
- [x] Run the unit suite until green.
- [x] Add `res/Fonts/jetbrains_mono/` and `Mono.ttf` to `docs/structure.md`'s `res/` tree.
- [x] Append to `docs/conventions.md` → "General engineering conventions": "Text a user reads as code — the console's log and command field — uses `FontManager::Mono`."
- [x] Commit `feat(fonts): add JetBrains Mono and a tear-free log snapshot`.

## 2. The text-editor terminal

The log becomes a read-only `juce::TextEditor`, which already scrolls, selects and copies.

### `ConfigKeys.h`

- `StateColorType` gains, in the console group: `ConsoleHeader_Background` ("Fill behind the console's header strip"), `ConsoleTextTerminal_Selection` ("The console terminal's fill behind selected text"), `ConsoleTextTerminal_ScrollBar` ("The console terminal's scrollbar thumb").

### `src/Graphics/Configs/Components/TextTerminalConfig.h`

The whole class is replaced by this declaration (constructor body, getters, `operator==` and `describeFields()` follow the existing file's pattern, one getter per field named `get<Field>()`).

```cpp
/**
    Visual style data for a TextTerminalComponent.

    Colour fields are single-state StateColorType keys; the terminal only ever reads their base colour.
*/
class TextTerminalConfig
{
public:
    /**
        @param backgroundKey Key for the terminal's fill colour.
        @param outlineKey    Key for its outline colour.
        @param textKey       Key for an ordinary line's colour.
        @param highlightKey  Key for a line reporting a config change.
        @param selectionKey  Key for the fill behind selected text.
        @param scrollBarKey  Key for the scrollbar thumb.
        @param font          Which FontManager font every line uses.
        @param textHeight    MAXIMUM line text height in pixels, capped by the content box like every textHeight.
        @param lineSpacing   Line pitch as a multiple of the line height, at least 1.
        @param outlineWidth  Outline stroke width in pixels.
        @param fixedWidth    Pixel width the terminal keeps, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
        @param marginKey     Key for the terminal's margin, or std::nullopt for none.
        @param paddingKey    Key for the inset between its border and its lines, or std::nullopt for none.
    */
    TextTerminalConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::StateColorType textKey, ConfigKeys::StateColorType highlightKey,
                       ConfigKeys::StateColorType selectionKey, ConfigKeys::StateColorType scrollBarKey,
                       FontManager::Type font, int textHeight, float lineSpacing, float outlineWidth,
                       std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const;
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const;
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const;
    [[nodiscard]] ConfigKeys::StateColorType getHighlightKey()  const;
    [[nodiscard]] ConfigKeys::StateColorType getSelectionKey()  const;
    [[nodiscard]] ConfigKeys::StateColorType getScrollBarKey()  const;
    [[nodiscard]] FontManager::Type  getFont()         const;
    [[nodiscard]] int                getTextHeight()   const;
    [[nodiscard]] float              getLineSpacing()  const;
    [[nodiscard]] float              getOutlineWidth() const;
    [[nodiscard]] std::optional<int> getFixedWidth()   const;
    [[nodiscard]] std::optional<int> getFixedHeight()  const;
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const;
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const;

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const TextTerminalConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<TextTerminalConfig>& describeFields();

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType highlightKey;
    ConfigKeys::StateColorType selectionKey;
    ConfigKeys::StateColorType scrollBarKey;
    FontManager::Type  font;
    int                textHeight;
    float              lineSpacing;
    float              outlineWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
```

`describeFields()` lists every field in declaration order; `textHeight`, `outlineWidth`, `fixedWidth` and `fixedHeight` take `FieldBounds::nonNegative()`, and `lineSpacing` takes `FieldBounds { 1.0, 10.0 }`.

### `src/Graphics/Components/TextEditor/TextTerminalComponent.h`

Moved with `git mv` from `General/`, because it now derives `BaseTextEditorComponent` (the folder-mirrors-inheritance rule).

```cpp
#include <JuceHeader.h>

#include <deque>
#include <optional>
#include <vector>

#include "Graphics/Components/BaseTextEditorComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextTerminalConfig.h"

/**
    A read-only, scrolling, selectable block of text lines, newest last, built on juce::TextEditor.

    Shows the newest line while pinned; a user who scrolls back, or selects text, keeps that view and
    that selection as lines are added or trimmed. Lines never wrap: a long one scrolls sideways.
*/
class TextTerminalComponent  : public BaseTextEditorComponent
{
public:
    /** One line to show. */
    struct Line
    {
        juce::String text;
        bool highlight = false;
    };

    /** Resolves `key`'s config and configures the editor as a read-only, non-wrapping log; throws if `key` was never registered. */
    explicit TextTerminalComponent(ConfigKeys::TextTerminalType key);

    /** Appends lines at the end; a pinned view follows them, while an unpinned view and any selection hold still. */
    void appendLines(const std::vector<Line>& newLines);

    /** Removes the `count` oldest lines, keeping the selection and an unpinned view on the same text. */
    void removeLeadingLines(int count);

    /** Removes every line. */
    void clearLines();

    /** How many lines are shown. */
    [[nodiscard]] int getLineCount() const noexcept { return (int) lines.size(); }

    /** Whether the view shows the newest line. */
    [[nodiscard]] bool isPinned() const;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** Fills the border box, having first re-applied the config's colours and font. */
    void paint(juce::Graphics& g) override;

    /** Draws the outline over the text. */
    void paintOverChildren(juce::Graphics& g) override;

    /** Re-derives JUCE's text inset from the box model, then lets juce::TextEditor lay itself out. */
    void resized() override;

private:
    /** Pushes the config's colours and font; re-inserts every line when the font or a line colour changed. */
    void applyStyle();

    /** Inserts `toInsert` at the end, each line in its own colour, leaving view and selection to the caller. */
    void insertLines(const std::vector<Line>& toInsert);

    /** Clears the editor and re-inserts every stored line, restoring the view and the selection. */
    void rebuildText();

    /** One StateColorType key resolved to a live colour. */
    [[nodiscard]] juce::Colour resolveColour(ConfigKeys::StateColorType key) const;

    /** juce::TextEditor's own viewport, which JUCE keeps private but adds as the editor's only Viewport child. */
    [[nodiscard]] juce::Viewport* findViewport() const;

    const TextTerminalConfig& config;

    // Every shown line, oldest first; the editor's text is always these joined with newlines.
    std::deque<Line> lines;

    // What applyStyle() last pushed, so a repaint only rebuilds the text when something changed.
    std::optional<juce::Font> appliedFont;
    juce::Colour appliedTextColour;
    juce::Colour appliedHighlightColour;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextTerminalComponent)
};
```

Implementation rules:

- Constructor: `setMultiLine(true, false)`, `setReadOnly(true)`, `setCaretVisible(false)`, `setScrollbarsShown(true)`, `setScrollToShowCursor(false)`.
- `paint()`, `paintOverChildren()` and `resized()` copy `TextEntryComponent`'s three bodies, with `applyStyle()` first in `paint()`.
- `applyStyle()` sets `highlightColourId` from the selection key, `highlightedTextColourId` to the text colour, both outline ids to transparent, `ScrollBar::thumbColourId` on both of the viewport's scrollbars (a scrollbar does not inherit colours from the editor), and `setLineSpacing(config.getLineSpacing())` when it differs; when the resolved font, text colour or highlight colour differs from the applied one it calls `setFont(font)`, stores all three, and calls `rebuildText()`.
- `insertLines()`: for each line, `moveCaretToEnd()`, `setColour(textColourId, highlight ? highlightColour : textColour)`, `insertTextAtCaret(line.text + "\n")`; afterwards `setColour(textColourId, textColour)`.
- `appendLines()`: read `isPinned()`, the viewport's view position and `getHighlightedRegion()`; append to `lines`; `insertLines()`; `setHighlightedRegion(saved)`; then `setViewPosition` to the bottom when it was pinned, else to the saved position.
- `removeLeadingLines()`: clamp `count` to the line count; sum `text.length() + 1` over the removed lines into `chars`; pop them; save pinned, view position, selection and the viewed component's height; `setHighlightedRegion({ 0, chars })` and `insertTextAtCaret({})`; restore the selection shifted down by `chars` (each end floored at 0); restore the view at the bottom when pinned, else at its y minus the height the viewed component lost.
- `clearLines()`: `lines.clear()` and `clear()`.
- `isPinned()`: true without a viewport or viewed component, else `viewY + viewHeight >= viewedHeight - 1`.
- A read-only editor has no undo manager, so neither insertion nor removal grows memory.

### Checkboxes

- [x] Add the three `StateColorType` keys.
- [x] Rewrite `TextTerminalConfig.h`.
- [x] `git mv` the terminal's `.h`/`.cpp` into `Components/TextEditor/` and rewrite them.
- [x] Replace the `ConsoleTextTerminal` entry and add the three colours to `ConfigFactory.cpp`: `TextTerminalConfig(ConsoleTextTerminal_Background, ConsoleTextTerminal_Outline, ConsoleTextTerminal_Text, ConsoleTextTerminal_Highlight, ConsoleTextTerminal_Selection, ConsoleTextTerminal_ScrollBar, FontManager::Mono, 13, 1.0f, 1.0f, std::nullopt, std::nullopt, std::nullopt, ConsoleTextTerminal_Padding)`, with `ConsoleHeader_Background` = `Background_2`, `ConsoleTextTerminal_Selection` = `Foreground_1`, `ConsoleTextTerminal_ScrollBar` = `Foreground_2`.
- [x] Update `ConfigFactoryTests`' `TextTerminalConfig` rebuild to the new constructor.
- [x] Temporarily keep `ConsoleComponent` compiling: its terminal include becomes `Graphics/Components/TextEditor/TextTerminalComponent.h`, and `terminal->setLines(std::move(lines))` becomes `terminal->clearLines(); terminal->appendLines(lines);` (chapter 3 replaces this).
- [x] Run the unit suite until green.
- [x] Add to `docs/lessons.md` via `manage_lessons.py`: "`TextEditor::applyFontToAllText()` recolours every character, so a multi-colour editor must re-insert its text after a font change."
- [x] Add to `docs/lessons.md`: "A `ScrollBar` inside a `TextEditor` does not inherit colours set on the editor; set them on the scrollbar, reached through the editor's only `Viewport` child."
- [x] Move the terminal's line in `docs/structure.md` to `TextEditor/` and describe it as above; update `TextTerminalConfig`'s line.
- [x] `git mv` `docs/human-documentation/src/Graphics/Components/General/TextTerminalComponent.md` to `…/TextEditor/`, fix its source links, append "## Why it is a read-only text editor" — "The developer chose a read-only `juce::TextEditor` for its scrollbar, selection and copy over extending the custom-painted terminal, accepting the loss of fill-from-bottom.", and run `python scripts/check_doc_links.py`.
- [x] Commit `feat(console): rebuild the terminal on a read-only text editor`.

## 3. The console's header, row and log mirroring

The level dropdown and swap button move into a header menu, and the row becomes a field with a square send button.

### `ConfigKeys.h`

- `ButtonIconType` gains `ConsoleMenuButtonIcon` ("The console header's menu button") after `ConsoleButtonIcon`.
- `ButtonTextType` loses `ConsoleButtonText`.
- `EdgeType` loses `ConsoleButtonText_Margin`, `ConsoleMenuDropdown_Margin` and `ConsoleMenuDropdown_Padding`, and gains `ConsoleMenuButtonIcon_Margin` ("Spacing around the console header's menu button").
- `MenuDropdownType`'s `ConsoleMenuDropdown` comment becomes "The console header's menu list".

### `src/Console/ConsoleConfig.h`

```cpp
    /**
        @param backgroundKey       Key for the console's fill behind everything.
        @param headerBackgroundKey Key for the header strip's fill.
        @param terminalKey         Key for the scrolling log.
        @param menuButtonKey       Key for the header's menu button.
        @param menuDropdownKey     Key for the menu list the header button opens.
        @param entryKey            Key for the command field.
        @param sendButtonKey       Key for the send button.
        @param headerHeight        Height in pixels of the header strip.
        @param rowHeight           Height in pixels of the bottom row; the send button is this wide too.
        @param osWindowWidth       Width the OS window opens at.
        @param osWindowHeight      Height the OS window opens at.
        @param paddingKey          Key for the inset between the console's edge and its children, or std::nullopt for none.
    */
    ConsoleConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType headerBackgroundKey,
                  ConfigKeys::TextTerminalType terminalKey, ConfigKeys::ButtonIconType menuButtonKey,
                  ConfigKeys::MenuDropdownType menuDropdownKey, ConfigKeys::TextEntryType entryKey,
                  ConfigKeys::ButtonIconType sendButtonKey,
                  int headerHeight, int rowHeight, int osWindowWidth, int osWindowHeight,
                  std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);
```

Fields, getters (`get<Field>()`) and `describeFields()` follow the parameter list in order; the four ints take `FieldBounds::nonNegative()`.

### `ConfigFactory.cpp` entries

```cpp
    buttonIconConfigs.emplace(ConsoleButtonIcon,
        ButtonIconConfig(ConsoleButton_Background, ConsoleButton_Outline, ConsoleButton_Text,
                         FontManager::Icon, 13, 1.0f, 3.0f, std::nullopt, std::nullopt, ConsoleButtonIcon_Margin));

    buttonIconConfigs.emplace(ConsoleMenuButtonIcon,
        ButtonIconConfig(ConsoleButton_Background, ConsoleButton_Outline, ConsoleButton_Text,
                         FontManager::Icon, 13, 1.0f, 3.0f, std::nullopt, std::nullopt, ConsoleMenuButtonIcon_Margin));

    consoleConfigs.emplace(ConsoleComponent,
        ConsoleConfig(ConsoleComponent_Background, ConsoleHeader_Background, ConsoleTextTerminal,
                      ConsoleMenuButtonIcon, ConsoleMenuDropdown, ConsoleTextEntry, ConsoleButtonIcon,
                      24, 26, 640, 360, ConsoleComponent_Padding));

    // A list style only: the header's icon button is the trigger, so there is no trigger box to style.
    menuDropdownConfigs.emplace(ConsoleMenuDropdown,
        MenuDropdownConfig(ConsoleMenuItem, ConsoleMenu_Background, ConsoleMenu_Outline, ConsoleMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           ConsoleMenuDropdown_ListBackground, ConsoleMenuDropdown_ListOutline,
                           1, 90, 200));
```

- `ConsoleButtonText`'s entry and the three removed edges' entries go; `ConsoleMenuButtonIcon_Margin` is `EdgeConfig(2)`.
- `ConsoleTextEntry`'s font becomes `FontManager::Mono`.
- `ConfigKeys.h`'s `ConsoleButton_Background` comment becomes "Shared fill color for the console's send and menu buttons".

### `src/Console/ConsoleComponent.h`

```cpp
#include <JuceHeader.h>

#include <deque>
#include <functional>
#include <memory>
#include <optional>

#include "Console/CommandHistory.h"
#include "Console/CommandInterpreter.h"
#include "Console/ConsoleConfig.h"
#include "Core/Logging/LogHistory.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Components/TextEditor/TextTerminalComponent.h"

/**
    The logging and command window's content: a header strip with a menu button, the terminal, and a
    command field with a square send button.

    Polls its log every pollIntervalMs and mirrors it into the terminal incrementally: new entries are
    appended and entries the log trimmed are removed, so a selection or a scrolled-back view survives.
    The header menu holds the Log Level filter and the Detach or Attach entry. Enter and the send button
    both run the field's line; Up and Down browse the history; Tab completes.
*/
class ConsoleComponent  : public BaseComponent,
                          private juce::Timer,
                          private juce::KeyListener
{
public:
    /** Resolves `key`'s config and builds the children; `log`, `interpreter` and `history` must outlive it. */
    ConsoleComponent(ConfigKeys::ConsoleType key, LogHistory& log, CommandInterpreter& interpreter,
                     CommandHistory& history);

    ~ConsoleComponent() override;

    /** Fired when the menu's Detach or Attach entry is chosen; the owner moves the console to its other host. */
    std::function<void()> onDetachToggled;

    /** Whether the console is in its own OS window, which names the menu entry Attach rather than Detach. */
    void setDetached(bool isDetached);

    void paint(juce::Graphics& g) override;

    /** The header comes off the top, the row off the bottom with a square send button on its right, and the terminal takes the rest. */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** How often the log is checked for new lines. */
    static constexpr int pollIntervalMs = 100;

private:
    void timerCallback() override;

    /** Handles Up, Down and Tab pressed in the command field; every other key passes through. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    /** Runs the field's line, records it in the history and clears the field. */
    void submit();

    /** Opens the header menu under its button, or closes it when open. */
    void toggleMenu();

    /** Fills the header menu: the Log Level folder with the current level selected, then Detach or Attach. */
    void rebuildMenu();

    /** Appends the log's new entries and removes the ones it trimmed, or rebuilds when too much moved to tell. */
    void syncTerminal();

    /** Clears the terminal and mirrors every kept entry again, for a filter change. */
    void rebuildTerminal();

    /** The header strip, in local coordinates. */
    [[nodiscard]] juce::Rectangle<int> getHeaderBounds() const;

    const ConsoleConfig& config;
    LogHistory& log;
    CommandInterpreter& interpreter;
    CommandHistory& history;

    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<MenuListComponent> menu;
    std::unique_ptr<TextTerminalComponent> terminal;
    std::unique_ptr<TextEntryComponent> entry;
    std::unique_ptr<ButtonIconComponent> sendButton;

    LogLevel minimumLevel = LogLevel::Info;
    bool detached = false;
    juce::uint64 shownSequence = 0;

    // One flag per log entry the terminal mirrors, oldest first: whether that entry passed the filter.
    std::deque<bool> mirroredShown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleComponent)
};
```

Implementation rules:

- Glyphs: the menu button is `0xE2F0` (the list icon the preset browser's menu button uses) and the send button stays `0xE13A`.
- `menu` is `std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuDropdownKey()))`, its `onDismiss` hides it, and `toggleMenu()` follows `PresetBrowserComponent::toggleMenu()`: hide when showing, else `rebuildMenu()` and `menu->showFor(*menuButton, menuButton->getLocalBounds())`.
- Menu ids: the folder `{ "Log Level", {}, { { "Debug", "level/Debug", {} }, { "Info", "level/Info", {} }, { "Warning", "level/Warning", {} }, { "Error", "level/Error", {} } } }`, then `{ detached ? "Attach" : "Detach", "detach", {} }`; `menu->setSelectedId("level/" + current name)` before showing.
- The leaf handler hides the menu first; a `level/` id sets `minimumLevel` from its index in `{ "Debug", "Info", "Warning", "Error" }` and calls `rebuildTerminal()`; `detach` calls `onDetachToggled` when set.
- `resized()`: `auto bounds = getContentBounds();` header = `bounds.removeFromTop(headerHeight)`, `menuButton->setBounds(header.removeFromRight(header.getHeight() + menuButton->getTotalMarginWidth()))`; row = `bounds.removeFromBottom(rowHeight)`, `sendButton->setBounds(row.removeFromRight(row.getHeight() + sendButton->getTotalMarginWidth()))`, `entry->setBounds(row)`; `terminal->setBounds(bounds)`.
- `paint()`: fills all with the background key, then `getHeaderBounds()` with the header background key.
- `syncTerminal()`: take `log.getSnapshot()`; `moved = snapshot.sequence - shownSequence`; return when 0; call `rebuildTerminal()` when `moved` exceeds the snapshot's entry count; otherwise `added = (int) moved`, `dropped = (int) mirroredShown.size() + added - (int) entries.size()`, pop `dropped` flags counting the true ones and pass that count to `terminal->removeLeadingLines()`, then append the last `added` entries that pass the filter (`{ LogHistory::format(entry), entry.highlight }`) in one `appendLines()` call, pushing one flag per added entry; finally store the snapshot's sequence.
- `rebuildTerminal()`: `terminal->clearLines()`, clear `mirroredShown`, mirror every snapshot entry, store the sequence.
- `timerCallback()` calls `syncTerminal()`; `submit()` calls it after `interpreter.execute()`; the constructor calls `rebuildTerminal()`.
- `keyPressed()` is unchanged, except a Tab that changes nothing still adds the candidates as one Info line (plan 2 replaces this).

### `ConsoleController`

- `buildContent()` gains `bool detached`, calls `content->setDetached(detached)` and wires `content->onDetachToggled = [this] { requestSwap(); }`.
- `openInOsWindow()` passes `true` and `openInFloatingLayer()` passes `false`.

### Checkboxes

- [x] Update `ConfigFactoryTests`' `ConsoleConfig` rebuild to the new constructor first.
- [x] Apply the `ConfigKeys.h` changes.
- [x] Rewrite `ConsoleConfig.h` and the `ConfigFactory.cpp` entries.
- [x] Rewrite `ConsoleComponent` and update `ConsoleController`.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Update `ConsoleComponent`'s and `ConsoleConfig`'s lines in `docs/structure.md`.
- [x] Append to `docs/human-documentation/src/Console/ConsoleComponent.md` "## Why the log is mirrored incrementally" — "Rebuilding the terminal on every new line would drop the user's selection and scroll position, so only new and trimmed entries change it."
- [x] Update `docs/plugin-vision.md` §14.1: the **Window** bullet ends "switched through a Detach/Attach entry in the console header's menu"; the **Levels and history** bullet says "the header menu's Log Level submenu filters display, never capture"; add a **Layout** bullet: "a header with a menu button, a read-only selectable log in JetBrains Mono, and a command field with a square send button, because the evenly spaced row read as unintuitive. *Rejected:* a custom-painted terminal with its own selection, since a read-only text editor brings scrolling, selection and copy."
- [x] Commit `feat(console): header menu, square send button and a selectable log`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 2 and mark it active.
