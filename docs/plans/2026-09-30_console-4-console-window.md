# Console 4 of 4 — the console window

The set runs 1 logging → 2 config reflection → 3 commands and skins → **4 console window**.

The window the developer types into: a terminal, a level filter, a command field, a send button, and a host that is either its own OS window or an in-editor floating window (`plugin-vision.md` §14.1, §22.1, §22.3).

## Status

- **Finished.** All four console plans are finished; the developer's manual pass is next.
- **Last completed:** chapter 3.
- **Next:** nothing.
- **Drift:** `TextTerminalComponent` was scaffolded with `--type cpp` because the component interview is interactive, and `check_comments.py` now reads a `std::function<void()>` parameter correctly.
- **Decisions already taken, so nothing below is open:** the console opens in its own OS window by default
  with a button to swap it into an in-editor floating window; the OS window closes with the editor and
  whether it was open is remembered; the level dropdown filters what is shown, never what is captured; the
  terminal fills from the top or the bottom by config, in one font and colour except the highlight on config
  changes; Enter and the send button both send; the console opens from the main menu's "Console" entry and
  from Ctrl+Shift+L; `repaint` re-lays out every descendant of the editor and of the console.
- **Tests:** no new test file; the two new configs join `ConfigFactoryTests`' round trips and the two new
  settings join `UserSettingsManagerTests`; everything else here is layout and feel, verified by eye.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Graphics/Configs/ConfigKeys.h` | 1 | Seven enumerators across existing enums, two new enums, and the console's colour and edge keys. |
| `src/Graphics/Configs/Components/TextTerminalConfig.h` | 1 | New. |
| `src/Graphics/Components/General/TextTerminalComponent.h` / `.cpp` | 1 | New. |
| `src/Console/ConsoleConfig.h` | 1 | New. |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | 1 | Two families, and every console entry. |
| `src/Graphics/Configs/ConfigRegistry.cpp` | 1 | Registers `TextTerminal` and `Console`. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 1 | Round trips for the two new configs. |
| `src/Graphics/Components/Relayout.h` | 2 | New; re-lays out a whole tree. |
| `src/Graphics/Components/Window/OsWindowComponent.h` / `.cpp` | 2 | New. |
| `src/Graphics/Components/General/FloatingLayerComponent.h` / `.cpp` | 2 | `open()` takes an `onClosed`. |
| `src/Console/ConsoleComponent.h` / `.cpp` | 3 | New. |
| `src/Console/ConsoleController.h` / `.cpp` | 3 | New. |
| `src/Core/Managers/UserSettingsManager.h` / `.cpp` | 3 | `consoleOpen`, `consoleInOsWindow`. |
| `src/Tests/UnitTests/UserSettingsManagerTests.cpp` | 3 | The round trip covers both. |
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | 3 | `onOpenConsole` and its "Console" entry. |
| `src/PluginEditor.h` / `.cpp` | 3 | Owns the controller, the shortcut and the relayout. |
| `docs/structure.md`, `docs/glossary.md`, `docs/conventions.md` | 1–3 | New files, *Console*, *OS window*, the `Window/` family. |
| `docs/human-documentation/…` | 1–3 | Mirrored docs for every new `src/` file and every changed design. |

## 1. The terminal and the console's configs

Every style number the console uses is a config value, so the console can restyle itself live.

### `ConfigKeys.h`

Each goes in its enum's alphabetical position, with a trailing comment in the file's style.

```cpp
    enum ButtonIconType   { /* ... */ ConsoleButtonIcon,   /* The console's send button */ };
    enum ButtonTextType   { /* ... */ ConsoleButtonText,   /* The console's swap-window button */ };
    enum ConsoleType      { ConsoleComponent,              /* The logging and command window */ };
    enum MenuDropdownType { /* ... */ ConsoleMenuDropdown, /* The console's log-level filter */ };
    enum MenuItemType     { /* ... */ ConsoleMenuItem,     /* The console's log-level rows */ };
    enum TextEntryType    { /* ... */ ConsoleTextEntry,    /* The console's command field */ };
    enum TextTerminalType { ConsoleTextTerminal,           /* The console's scrolling log */ };
```

`EdgeType` gains, with these values:

| Key | Value |
|---|---|
| `ConsoleButtonIcon_Margin` | `EdgeConfig(1, 2)` |
| `ConsoleButtonText_Margin` | `EdgeConfig(1, 2)` |
| `ConsoleComponent_Padding` | `EdgeConfig(4)` |
| `ConsoleMenuDropdown_Margin` | `EdgeConfig(1, 2)` |
| `ConsoleMenuDropdown_Padding` | `EdgeConfig(0, 0, 0, 6)` |
| `ConsoleMenuItem_Padding` | `EdgeConfig(0, 0, 0, 6)` |
| `ConsoleTextEntry_Margin` | `EdgeConfig(1, 2)` |
| `ConsoleTextEntry_Padding` | `EdgeConfig(1, 2, 1, 3)` |
| `ConsoleTextTerminal_Padding` | `EdgeConfig(4)` |

`StateColorType` gains, each copying the named existing entry's `StateColorConfig` exactly:

| Key | Copies |
|---|---|
| `ConsoleButton_Background` / `_Outline` / `_Text` | `PresetBrowserButtonIcon_Background` / `_Outline` / `_Icon` |
| `ConsoleComponent_Background` | `StateColorConfig(ColorManager::Background_1)` |
| `ConsoleMenu_Background` / `_BackgroundDeepest` / `_Outline` / `_Text` | `PresetBrowserMenu_` of the same suffix |
| `ConsoleMenuDropdown_ListBackground` / `_ListOutline` | `PresetBrowserMenuDropdown_` of the same suffix |
| `ConsoleTextEntry_Background` / `_Caret` / `_Outline` / `_Selection` / `_Text` | `TextEntry_` of the same suffix |
| `ConsoleTextTerminal_Background` | `StateColorConfig(ColorManager::Textfield)` |
| `ConsoleTextTerminal_Highlight` | `StateColorConfig(ColorManager::Color_1)` |
| `ConsoleTextTerminal_Outline` | `StateColorConfig(ColorManager::Foreground_2)` |
| `ConsoleTextTerminal_Text` | `StateColorConfig(ColorManager::Text_main)` |

`ConsoleButton_*` is one shared role for both buttons, because they are permanently co-located in the console's row (`ConfigKeys.h` rules 7–8).

### `src/Graphics/Configs/Components/TextTerminalConfig.h`

```cpp
class TextTerminalConfig
{
public:
    /**
        @param backgroundKey  Key for the terminal's fill colour.
        @param outlineKey     Key for its outline colour.
        @param textKey        Key for an ordinary line's colour.
        @param highlightKey   Key for a line reporting a config change.
        @param font           Which FontManager font every line uses.
        @param textHeight     MAXIMUM line text height in pixels, capped by the content box like every textHeight.
        @param lineSpacing    Pixels between two lines.
        @param fillFromBottom Whether the newest line sits on the bottom edge even when the lines do not fill the box.
        @param outlineWidth   Outline stroke width in pixels.
        @param fixedWidth     Pixel width the terminal keeps, or std::nullopt if that axis flexes.
        @param fixedHeight    Pixel height, same rule as fixedWidth.
        @param marginKey      Key for the terminal's margin, or std::nullopt for none.
        @param paddingKey     Key for the inset between its border and its lines, or std::nullopt for none.
    */
    TextTerminalConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::StateColorType textKey, ConfigKeys::StateColorType highlightKey,
                       FontManager::Type font, int textHeight, int lineSpacing, bool fillFromBottom,
                       float outlineWidth,
                       std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

    // One getter per field, named get<Field>() except isFillFromBottom().

    bool operator==(const TextTerminalConfig&) const = default;

    [[nodiscard]] static const FieldTable<TextTerminalConfig>& describeFields();

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType highlightKey;
    FontManager::Type font;
    int textHeight;
    int lineSpacing;
    bool fillFromBottom;
    float outlineWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
```

### `src/Graphics/Components/General/TextTerminalComponent.h`

```cpp
/**
    A read-only, scrolling block of text lines, newest last.

    Shows the newest lines while pinned; the wheel scrolls back through older ones, and a view that is not
    pinned keeps showing the same lines as new ones arrive. Lines never wrap: one too wide is cut with an ellipsis.
*/
class TextTerminalComponent  : public BaseComponent
{
public:
    /** One line to show. */
    struct Line
    {
        juce::String text;
        bool highlight = false;
    };

    /** Resolves `key`'s config; throws if it was never registered. */
    explicit TextTerminalComponent(ConfigKeys::TextTerminalType key);

    /** Replaces every line. A pinned view stays pinned; an unpinned one shifts by the lines added. */
    void setLines(std::vector<Line> newLines);

    /** Whether the newest line is in view. */
    [[nodiscard]] bool isPinned() const noexcept { return scrollOffsetLines == 0; }

    void paint(juce::Graphics& g) override;

    /** Scrolls wheelLinesPerNotch lines per notch, never past the oldest line or below pinned. */
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    static constexpr int wheelLinesPerNotch = 3;

private:
    /** How many whole lines fit the content box. */
    [[nodiscard]] int visibleLineCount() const;

    const TextTerminalConfig& config;
    std::vector<Line> lines;

    // Lines between the newest line and the newest one shown; 0 is pinned.
    int scrollOffsetLines = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextTerminalComponent)
};
```

`paint()` fills `getBorderBounds()`, draws the outline with `drawRect` (which keeps the stroke inside), and
draws each visible line in `getContentBounds()` at a pitch of `resolveTextHeight(textHeight) + lineSpacing`,
using `FontManager::getInstance().get(config.getFont())`.

### `src/Console/ConsoleConfig.h`

```cpp
class ConsoleConfig
{
public:
    /**
        @param backgroundKey    Key for the console's fill behind everything.
        @param terminalKey      Key for the scrolling log.
        @param levelDropdownKey Key for the log-level filter.
        @param entryKey         Key for the command field.
        @param sendButtonKey    Key for the send button.
        @param swapButtonKey    Key for the swap-window button.
        @param rowHeight        Height in pixels of the bottom row holding the four controls.
        @param osWindowWidth    Width the OS window opens at.
        @param osWindowHeight   Height the OS window opens at.
        @param paddingKey       Key for the inset between the console's edge and its children, or std::nullopt for none.
    */
    ConsoleConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::TextTerminalType terminalKey,
                  ConfigKeys::MenuDropdownType levelDropdownKey, ConfigKeys::TextEntryType entryKey,
                  ConfigKeys::ButtonIconType sendButtonKey, ConfigKeys::ButtonTextType swapButtonKey,
                  int rowHeight, int osWindowWidth, int osWindowHeight,
                  std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

    // One getter per field, named get<Field>().

    bool operator==(const ConsoleConfig&) const = default;

    [[nodiscard]] static const FieldTable<ConsoleConfig>& describeFields();

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::TextTerminalType terminalKey;
    ConfigKeys::MenuDropdownType levelDropdownKey;
    ConfigKeys::TextEntryType entryKey;
    ConfigKeys::ButtonIconType sendButtonKey;
    ConfigKeys::ButtonTextType swapButtonKey;
    int rowHeight;
    int osWindowWidth;
    int osWindowHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
```

### `ConfigFactory` entries

`ConfigFactory` gains `getConsoleConfig`/`setConsoleConfig` over `ConfigKeys::ConsoleType` and
`getTextTerminalConfig`/`setTextTerminalConfig` over `ConfigKeys::TextTerminalType`, with their maps, in
alphabetical position; the `ConsoleConfig.h` include is marked in place as the plugin-specific exception.

```cpp
    buttonIconConfigs.emplace(ConsoleButtonIcon,
        ButtonIconConfig(ConsoleButton_Background, ConsoleButton_Outline, ConsoleButton_Text,
                         FontManager::Icon, 13, 1.0f, 3.0f, 28, std::nullopt, ConsoleButtonIcon_Margin));

    buttonTextConfigs.emplace(ConsoleButtonText,
        ButtonTextConfig(ConsoleButton_Background, ConsoleButton_Outline, ConsoleButton_Text,
                         FontManager::Main, 13, 1.0f, 3.0f, false, 110, std::nullopt, ConsoleButtonText_Margin));

    consoleConfigs.emplace(ConsoleComponent,
        ConsoleConfig(ConsoleComponent_Background, ConsoleTextTerminal, ConsoleMenuDropdown, ConsoleTextEntry,
                      ConsoleButtonIcon, ConsoleButtonText, 26, 640, 360, ConsoleComponent_Padding));

    menuItemConfigs.emplace(ConsoleMenuItem,
        MenuItemConfig(ConsoleMenu_Background, ConsoleMenu_BackgroundDeepest, ConsoleMenu_Outline, ConsoleMenu_Text,
                       FontManager::Main, 13, 1.0f, 22, std::nullopt, std::nullopt, ConsoleMenuItem_Padding));

    menuDropdownConfigs.emplace(ConsoleMenuDropdown,
        MenuDropdownConfig(ConsoleMenuItem, ConsoleMenu_Background, ConsoleMenu_Outline, ConsoleMenu_Text,
                           FontManager::Main, 13, 1.0f, 3.0f,
                           ConsoleMenuDropdown_ListBackground, ConsoleMenuDropdown_ListOutline,
                           1, 90, 160, 90, std::nullopt, ConsoleMenuDropdown_Margin, ConsoleMenuDropdown_Padding));

    textEntryConfigs.emplace(ConsoleTextEntry,
        TextEntryConfig(ConsoleTextEntry_Background, ConsoleTextEntry_Outline, ConsoleTextEntry_Text,
                        ConsoleTextEntry_Caret, ConsoleTextEntry_Selection, FontManager::Main, 13, 1.0f,
                        std::nullopt, std::nullopt, ConsoleTextEntry_Margin, ConsoleTextEntry_Padding));

    textTerminalConfigs.emplace(ConsoleTextTerminal,
        TextTerminalConfig(ConsoleTextTerminal_Background, ConsoleTextTerminal_Outline, ConsoleTextTerminal_Text,
                           ConsoleTextTerminal_Highlight, FontManager::Main, 13, 2, true, 1.0f,
                           std::nullopt, std::nullopt, std::nullopt, ConsoleTextTerminal_Padding));
```

### Checkboxes

- [x] Add round-trip cases for `ConsoleConfig` (flipping `osWindowWidth`) and `TextTerminalConfig`
  (flipping `fixedWidth`) to `ConfigFactoryTests.cpp` first, in its existing shape.
- [x] Add every key above to `ConfigKeys.h`.
- [x] Create `TextTerminalConfig.h` and `TextTerminalComponent.h` / `.cpp` with `python scripts/new_file.py --type component`,
  then reconcile the scaffold with the declarations above.
- [x] Create `src/Console/ConsoleConfig.h`, both `describeFields()` tables following plan 2's rules, and every
  `ConfigFactory` getter, setter, map and entry above.
- [x] Register `Console` and `TextTerminal` in `ConfigRegistry`'s constructor, alphabetically among the others.
- [x] Ask the developer to compile, then run the unit suite; `ConfigRegistryTests`' every-path cases now cover both families.
- [x] Add both files and `Console/ConsoleConfig.h` to `docs/structure.md`, and create their mirrored docs.
- [x] Commit `feat(console): add the terminal component and the console's configs`.

## 2. Hosts

The two places a console can live: an OS window, and a floating window whose closing the console hears about.

### `src/Graphics/Components/Relayout.h`

```cpp
/** Re-runs layout over a whole component tree, for a config edit that changed sizes nobody resized. */
class Relayout
{
public:
    Relayout() = delete;

    /** Calls resized() on `root` and then on every descendant, parents before children, then repaints `root`. */
    static void wholeTree(juce::Component& root);
};
```

### `src/Graphics/Components/Window/OsWindowComponent.h`

```cpp
/**
    Hosts one component in its own top-level OS window, with the platform's native title bar.

    Not always on top, so the host application can cover it. Its close button only REQUESTS a close, like
    FloatingWindowComponent's, because the owner decides what closing means and when it is safe.
*/
class OsWindowComponent  : public juce::DocumentWindow
{
public:
    /**
        Takes ownership of `content`, sizes the window to `width` x `height`, centres it and shows it.

        Resizable, with close and minimise buttons, filled with ColorManager::Background_1.
    */
    OsWindowComponent(const juce::String& title, std::unique_ptr<juce::Component> content, int width, int height);

    /** Fired when the title bar's close button is pressed. */
    std::function<void()> onCloseRequested;

    /** Calls a stack copy of onCloseRequested, and nothing else. */
    void closeButtonPressed() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OsWindowComponent)
};
```

### `FloatingLayerComponent::open()`

```cpp
        @param onClosed called once when this window is closed by close(), a queued requestClose() or
                        closeWindowsWithHiddenOwner(); never by closeAll() or the layer's destruction.
    WindowId open(std::unique_ptr<juce::Component> content, const juce::String& title,
                  juce::Component* owner, std::function<void()> onClosed = {});
```

`Entry` gains `std::function<void()> onClosed;`, and each of the two closing paths erases the entry first,
then calls a stack copy of its `onClosed`.

### Checkboxes

- [x] Create `Relayout.h` (`new_file.py --type header`) and `Window/OsWindowComponent.h` / `.cpp` (`--type cpp`).
- [x] Add `onClosed` to `FloatingLayerComponent`.
- [x] Append to `docs/conventions.md`'s folder rule: `Components/Window/` holds `juce::DocumentWindow` descendants.
- [x] Add *OS window* to `docs/glossary.md`: a panel hosted in its own top-level window, as opposed to a floating window inside the editor.
- [x] Add the files to `docs/structure.md`, create their mirrored docs, and update the floating layer's.
- [x] Commit `feat(ui): add the OS window host and a floating window's close notification`.

Not testable: both are hosting behaviour a unit test cannot observe without a window peer.

## 3. The console

The console component, the controller that decides where it lives, and the editor wiring that opens it.

### `src/Console/ConsoleComponent.h`

```cpp
/**
    The logging and command window's content: the terminal, then a row of level filter, command field,
    send button and swap-window button.

    Polls its log every pollIntervalMs and rebuilds the terminal only when the log's sequence moved or the
    level filter changed. Enter and the send button both run the field's line; Up and Down browse the
    history; Tab completes, and a Tab that changes nothing lists the candidates in the log.
*/
class ConsoleComponent  : public BaseComponent,
                          private juce::Timer,
                          private juce::KeyListener
{
public:
    /** Resolves `key`'s config and builds the five children; `log`, `interpreter` and `history` must outlive it. */
    ConsoleComponent(ConfigKeys::ConsoleType key, LogHistory& log, CommandInterpreter& interpreter,
                     CommandHistory& history);

    ~ConsoleComponent() override;

    /** Fired when the swap-window button is clicked; the owner moves the console to its other host. */
    std::function<void()> onSwapHost;

    void paint(juce::Graphics& g) override;

    /** The row comes off the bottom at rowHeight and is laid out with layoutRow(); the terminal takes the rest. */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    static constexpr int pollIntervalMs = 100;

private:
    void timerCallback() override;

    /** Handles Up, Down and Tab pressed in the command field; every other key passes through. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    /** Runs the field's line, records it in the history and clears the field. */
    void submit();

    /** Rebuilds the terminal from the log entries at or above the chosen level. */
    void refreshTerminal();

    const ConsoleConfig& config;
    LogHistory& log;
    CommandInterpreter& interpreter;
    CommandHistory& history;

    std::unique_ptr<TextTerminalComponent> terminal;
    std::unique_ptr<MenuDropdownComponent> levelDropdown;
    std::unique_ptr<TextEntryComponent> entry;
    std::unique_ptr<ButtonIconComponent> sendButton;
    std::unique_ptr<ButtonTextComponent> swapButton;

    LogLevel minimumLevel = LogLevel::Info;
    juce::uint64 shownSequence = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleComponent)
};
```

Details the implementation must hold to:

- The level dropdown is built flat from `{ "Debug", "Info", "Warning", "Error" }` with index 1 selected, and its `onSelect` sets `minimumLevel` and refreshes.
- The send button's glyph is `0xE13A`, the caret-right codepoint `PresetBrowserComponent` already uses.
- The swap button's label is `"Swap Window"`, one permanent label because it performs one action.
- `entry->onReturnKey` calls `submit()`, the send button's `onClick` calls `submit()`, and the console adds itself as a `KeyListener` on `entry`.
- A terminal line is `LogHistory::format(entry)`, highlighted when the entry is.

### `src/Console/ConsoleController.h`

```cpp
/**
    Decides where the console lives and keeps that choice and whether it is open in settings.json.

    Owned by the editor and declared after its floating layer, so it closes its window before the layer is
    destroyed. A close or swap requested from inside the console is deferred to the next message-loop turn,
    because it destroys the component whose click is still on the stack.
*/
class ConsoleController  : private juce::AsyncUpdater
{
public:
    /**
        @param log                   this instance's log.
        @param commandHistoryStorage the processor's command history list.
        @param floatingLayer         the editor's layer, for the in-editor host.
        @param relayoutEditor        re-lays out the editor; the controller adds its own OS window to it.
        @param persistSettings       writes settings.json.
    */
    ConsoleController(LogHistory& log, juce::StringArray& commandHistoryStorage,
                      FloatingLayerComponent& floatingLayer, std::function<void()> relayoutEditor,
                      std::function<void()> persistSettings);

    /** Closes whichever host is open without recording it as closed, so the next editor reopens it. */
    ~ConsoleController() override;

    /** Opens the console in the remembered host, or brings an open one to the front; records it as open. */
    void open();

    /** Closes the console and records it as closed. */
    void close();

    /** close() when open, open() otherwise. */
    void toggle();

    [[nodiscard]] bool isOpen() const;

    /** Queues moving the console to its other host and recording that host. */
    void requestSwap();

private:
    void handleAsyncUpdate() override;

    [[nodiscard]] std::unique_ptr<ConsoleComponent> buildContent();
    void openInOsWindow();
    void openInFloatingLayer();

    /** Closes both hosts, touching no setting. */
    void closeHosts();

    /** The relayout the interpreter's repaint and every skin load call. */
    void relayoutAll();

    enum class Pending { None, Close, Swap };

    FloatingLayerComponent& floatingLayer;
    std::function<void()> relayoutEditor;
    std::function<void()> persistSettings;

    LogHistory& log;
    CommandHistory history;
    CommandInterpreter interpreter;

    std::unique_ptr<OsWindowComponent> osWindow;
    FloatingLayerComponent::WindowId floatingWindowId = FloatingLayerComponent::invalidWindowId;

    Pending pending = Pending::None;

    // Set while closeHosts() or the destructor runs, so the floating window's onClosed does not record a user close.
    bool closingInternally = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleController)
};
```

- The interpreter's context is this instance's log, `relayoutAll`, `persistSettings`, `UserFolders::skins()` and `UserFolders::logs()`.
- The OS window opens at the console config's `osWindowWidth` x `osWindowHeight`, titled `"Console"`; its
  `onCloseRequested` sets `pending = Close` and triggers the updater.
- The floating host opens with a null owner, titled `"Console"`; its `onClosed` records a user close unless
  `closingInternally` is set.
- `relayoutAll()` calls `relayoutEditor()` and, when the OS window is open, `Relayout::wholeTree(*osWindow)`.

### `UserSettingsManager`

```cpp
    /** Whether the console was open when last left; restored by the next editor. Defaults to false. */
    [[nodiscard]] bool isConsoleOpen() const;
    void setConsoleOpen(bool open);

    /** Whether the console lives in its own OS window rather than the editor. Defaults to true. */
    [[nodiscard]] bool isConsoleInOsWindow() const;
    void setConsoleInOsWindow(bool inOsWindow);

private:
    bool consoleOpen = false;
    bool consoleInOsWindow = true;
```

Stored as `"consoleOpen"` and `"consoleInOsWindow"`.

### `PresetBrowserComponent`

```cpp
    /**
        Fired when the menu's Console entry is chosen.

        The entry appears only when this is wired, the same rule as onResetInterfaceSize.
    */
    std::function<void()> onOpenConsole;
```

`rebuildMenu()` appends `{ "Console", openConsoleId, {} }` after the interface-size entry when it is wired.

### `PluginEditor`

```cpp
    /** The key that opens and closes the console. */
    [[nodiscard]] static juce::KeyPress consoleKey()
    {
        return juce::KeyPress('L', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0);
    }

private:
    /** Re-lays out and repaints every descendant; what the console's repaint command reaches. */
    void relayoutWholeEditor();

    // Declared after floatingLayer, so it is destroyed first and closes its window into a layer that still exists.
    std::unique_ptr<ConsoleController> console;
```

- The constructor builds `console` after `floatingLayer` is added, wires `presetBrowser->onOpenConsole` to
  `console->open()`, and calls `console->open()` last when `isConsoleOpen()` is set.
- `persistSettings` is `UserSettingsManager::getInstance().save(getSettingsFile())`.
- `keyPressed()` toggles the console on `consoleKey()` and returns true.
- `relayoutWholeEditor()` is `Relayout::wholeTree(*this)`.

### Checkboxes

- [x] Extend `UserSettingsManagerTests`' round-trip case with both console settings first.
- [x] Add the two settings to `UserSettingsManager`.
- [x] Create `ConsoleComponent` and `ConsoleController` under `src/Console` with `new_file.py --type cpp`.
- [x] Add `onOpenConsole` and the "Console" entry to `PresetBrowserComponent`.
- [x] Wire the editor.
- [x] Ask the developer to compile, then run the unit suite.
- [x] Add *Console* to `docs/glossary.md`: the logging and command window, hosted in an OS window or a floating window.
- [x] Add both files to `docs/structure.md` and create their mirrored docs; update the editor's and the preset browser's.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Commit `feat(console): add the console window`.
- [x] Update `plugin-vision.md` §21 item 3 to say the command window is built, in one sentence.
- [x] Tick this plan's boxes and set Status to finished; the developer's manual pass is next.

Otherwise not testable: layout, focus, the OS window and the swap are verified by the developer in a host.
