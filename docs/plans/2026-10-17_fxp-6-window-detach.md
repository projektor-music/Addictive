# Effects Polish 6 — Window Detach

Lets every floating window detach into its own OS window through one title-bar menu, which makes effect windows and the LFO pop-out detachable and moves the console's and manual viewer's own Detach paths onto the same mechanism.

## Status

- **Finished 2026-10-18.**
- Order: fxp-1-canvas-fixes → fxp-2-nodes-and-endpoints → fxp-3-visualizers → fxp-4-editor-windows → fxp-5-standard-header → **fxp-6-window-detach** → fxp-7-modulation-display.
- Last completed: chapter 5.
- Next: fxp-7-modulation-display.
- Drift: the manual viewer's `lastAnchor` went with its swap path, and `res/manual/manual.md` named no Detach button, so it is unchanged.
- Unit tests pass except `UserSettingsManager`'s standalone keyboard default, which depends on this machine's saved settings.

## Settled decisions

- Every floating window's title bar carries one menu holding Detach, and every detached OS window a strip menu holding Attach, because it matches the menus the component headers already use (2026-10-17 question round; conventions "Detach lives in a floating window's title-bar menu").
- The manual viewer's title-bar Detach button and the console menu's Detach entry go, since both windows now get the shared menu (2026-10-17 question round).
- A detached window stays open across tab switches and closes only when its owner is destroyed, its OS close button is pressed, or the editor closes (2026-10-17 question round).
- Detach moves the same content component into the OS window rather than rebuilding it, so an editor knows nothing about where it is hosted.
- The layer owns detached windows too and keeps their ids, so every opener keeps asking the layer by id.
- The console and manual viewer still remember their host in settings, now through the layer's detached-changed callback.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Units/WindowMenuComponent.h` / `.cpp` | New. |
| `src/Graphics/Components/Window/OsWindowComponent.h` / `.cpp` | Strip with the Attach menu; content moves in and out. |
| `src/Graphics/Components/General/FloatingWindowComponent.h` / `.cpp` | Title-bar menu; `releaseContent()`; `setTitleBarAccessories()` removed. |
| `src/Graphics/Components/General/FloatingLayerComponent.h` / `.cpp` | Detach, attach and detached entries. |
| `src/Graphics/Configs/Components/FloatingWindowConfig.h` | Three fields. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Keys and entries below. |
| `src/Console/ConsoleController.h` / `.cpp`, `ConsoleComponent.h` / `.cpp` | Own detach path removed. |
| `src/Manual/ManualViewerController.h` / `.cpp`, `ManualViewerComponent.h` / `.cpp`, `ManualConfig.h` | Own detach path removed. |
| `src/Manual/ManualAnchors.h` / `.cpp` | `windowMenu`. |
| `res/manual/panel.md`, `console.md`, `manual.md` | Sections below. |
| `docs/structure.md`, `docs/glossary.md`, `docs/human-documentation/src/...` | Chapter 5. |

---

## Chapter 1 — The window menu and the OS window

A floating window had no way out of the editor, and the OS window existed only for the console's and manual's own swap code.

Not testable: an OS window needs a native peer, which the headless tests do not have.

### Declaration — `src/Graphics/Units/WindowMenuComponent.h`

```cpp
/** A menu button opening a one-level list of window actions, for a floating window's title bar or a detached window's strip. Message thread. */
class WindowMenuComponent final : public BaseComponent
{
public:
    /** Builds the button from `buttonKey` and the list from `menuKey`; the list starts empty. */
    WindowMenuComponent(ConfigKeys::ButtonIconType buttonKey, ConfigKeys::MenuDropdownType menuKey);

    /** Hides the list if it is open. */
    ~WindowMenuComponent() override;

    /** Replaces the entries; `chosen` gets the picked leaf's id after the list has hidden, so it may destroy this component. */
    void setEntries(std::vector<MenuNode> entries, std::function<void(const juce::String& id)> chosen);

    void resized() override;

private:
    /** Opens the list under the button, or hides it when open; onDismiss hides it. */
    void toggleMenu();

    std::unique_ptr<ButtonIconComponent> button;
    std::unique_ptr<MenuListComponent> menu;
    std::vector<MenuNode> entries;
    std::function<void(const juce::String&)> chosen;
};
```

### Declaration — `FloatingWindowConfig`, appended after `minVisibleTopHeight`

```cpp
ConfigKeys::ButtonIconType menuButtonKey;      // getMenuButtonKey();      "The title-bar menu button, also on a detached window's strip."
ConfigKeys::MenuDropdownType menuKey;          // getMenuKey();            "The window menu's list."
ConfigKeys::StateColorType detachedStripKey;   // getDetachedStripKey();   "The fill of a detached window's strip."
```

### Declaration — `src/Graphics/Components/Window/OsWindowComponent.h`

```cpp
/** Hosts one component in its own OS window under a strip carrying the window menu with Attach; native title bar, not always on top. */
class OsWindowComponent  : public juce::DocumentWindow
{
public:
    /** Takes ownership of `content` at its current size, below a strip styled by `key`'s config; centres and shows the window. */
    OsWindowComponent(ConfigKeys::FloatingWindowType key, const juce::String& title, std::unique_ptr<juce::Component> content);

    /** Out of line, because the frame type is only declared here. */
    ~OsWindowComponent() override;

    /** Fired when the native close button is pressed. */
    std::function<void()> onCloseRequested;

    /** Fired when the strip menu's Attach is chosen. */
    std::function<void()> onAttachRequested;

    /** Calls a stack copy of onCloseRequested, and nothing else. */
    void closeButtonPressed() override;

    /** The hosted content, or nullptr once released. */
    [[nodiscard]] juce::Component* getContent() const noexcept;

    /** Takes the hosted content back out, leaving the window empty, for the layer's attach. */
    [[nodiscard]] std::unique_ptr<juce::Component> releaseContent();

private:
    /** The strip and the content below it; the window's content component. Declared in the .cpp. */
    class Frame;
    std::unique_ptr<Frame> frame;
};
```

### Declaration — `OsWindowComponent::Frame`, in `OsWindowComponent.cpp`

```cpp
class OsWindowComponent::Frame final : public juce::Component
{
public:
    /** Owns `content`; the strip is the floating header's height, from `config`'s panel. */
    Frame(const FloatingWindowConfig& config, std::unique_ptr<juce::Component> content);

    void paint(juce::Graphics& g) override;   // fills the strip in config.getDetachedStripKey()
    void resized() override;                  // strip on top, the menu a square at its right, content below

    const FloatingWindowConfig& config;
    const int stripHeight;
    std::unique_ptr<juce::Component> content;
    std::unique_ptr<WindowMenuComponent> menu;
};
```

### Declaration — `FloatingWindowComponent` (public), added

```cpp
/** Fired when the title-bar menu's Detach is chosen; the layer performs it, deferred. */
std::function<void()> onDetachRequested;

/** Takes the hosted content back out, leaving the window empty, for the layer's detach. */
[[nodiscard]] std::unique_ptr<juce::Component> releaseContent();
```

- [x] Write `WindowMenuComponent`: the button draws glyph `0xE2F0` (an `iconList` constant), titled "Window Menu", anchored `ManualAnchors::windowMenu`; the list's `onDismiss` hides it; a leaf hides the list, then calls a stack copy of `chosen`.
- [x] `ManualAnchors`: add `windowMenu { "window.menu" }` to the header and to `all()`.
- [x] `ConfigKeys`: `ButtonIconType` gains `FloatingWindowMenuButtonIcon`; `MenuDropdownType` gains `FloatingWindowMenuDropdown`; `StateColorType` gains `FloatingWindowDetachedStrip_Background`.
- [x] Register `FloatingWindowMenuButtonIcon` as `ButtonIconConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text, FontManager::Icon, 14, 2.0f, 4.0f)`, `FloatingWindowMenuDropdown` with `ConsoleMenuDropdown`'s arguments, and the strip colour as `StateColorConfig(ColorManager::Background_2)`.
- [x] `FloatingWindowConfig`: add the three fields to the constructor, getters, `describeFields()` and members, and pass the three keys in the `FloatingWindow` entry.
- [x] `FloatingWindowComponent`: build a `WindowMenuComponent` with one entry `{ "Detach", "detach" }` calling a stack copy of `onDetachRequested`, set it as the header's only accessory at `strip->getHeaderHeight()` wide, and delete `setTitleBarAccessories()`.
- [x] `releaseContent()` removes the content from this window and returns it.
- [x] Rewrite `OsWindowComponent` to the declaration above: `Frame` sized to the content plus the strip, set with `setContentNonOwned(frame.get(), true)`, then `centreWithSize(getWidth(), getHeight())`, resizable, visible; its strip menu has one entry `{ "Attach", "attach" }` calling a stack copy of `onAttachRequested`.
- [x] Commit.

## Chapter 2 — The layer detaches and attaches

The layer only knew floating windows, so a window leaving the editor would have dropped out of every id lookup.

Not testable: an OS window needs a native peer.

### Declaration — `FloatingLayerComponent::Entry`, added

```cpp
juce::String title;                                  // what the window was opened with, for re-hosting it
std::unique_ptr<OsWindowComponent> osWindow;         // set while detached, when `window` is null
std::function<void(bool detached)> onDetachedChanged;
```

### Declaration — `FloatingLayerComponent` (public), added

```cpp
/** Queues detaching `id` until the current callback has finished, for requestClose()'s reason. */
void requestDetach(WindowId id);

/** Queues attaching `id` until the current callback has finished. */
void requestAttach(WindowId id);

/** Moves `id`'s content into its own OS window at the content's current size, keeping the id; does nothing for an id that is gone or detached. */
void detach(WindowId id);

/** Moves detached `id`'s content back into a floating window at the next cascade position; does nothing unless `id` is detached. */
void attach(WindowId id);

/** Whether `id` is open, floating or detached. */
[[nodiscard]] bool isOpen(WindowId id) const;

/** Whether `id` is in its own OS window. */
[[nodiscard]] bool isDetached(WindowId id) const;

/** The content `id` hosts, floating or detached, or nullptr. */
[[nodiscard]] juce::Component* getContent(WindowId id) const;

/** Calls `callback` with the new state after `id` is detached or attached; replaces any earlier one. */
void setDetachedChangedCallback(WindowId id, std::function<void(bool detached)> callback);

/** Re-lays out every detached window's tree, which the editor's own relayout cannot reach. */
void relayoutDetachedWindows();
```

### Declaration — `FloatingLayerComponent` (private), added

```cpp
/** Sets the window's close, raise and detach callbacks to act on `id`. */
void wireWindow(FloatingWindowComponent& window, WindowId id);

std::vector<WindowId> pendingDetaches, pendingAttaches;
```

- [x] `open()` stores the title and calls `wireWindow()`; `handleAsyncUpdate()` runs the queued closes, then detaches, then attaches.
- [x] `detach()`: read the content's size, `releaseContent()`, reset `window`, build `osWindow` from `ConfigKeys::FloatingWindow`, the title and the content, wire its close to `requestClose(id)` and its Attach to `requestAttach(id)`, then call a stack copy of `onDetachedChanged(true)`.
- [x] `attach()`: `releaseContent()` from the OS window, reset it, build a `FloatingWindowComponent`, `setContentSize()` it to the content's size, place it with `cascadePosition()` and `clampToLayer()`, `wireWindow()`, add it, then call `onDetachedChanged(false)` through a stack copy.
- [x] `close()` and `closeAll()` destroy `osWindow` along with `window`.
- [x] `closeWindowsWithHiddenOwner()`: a detached entry closes only when it had an owner and that owner is destroyed.
- [x] `bringToFront()` and `focusWindow()` on a detached entry call `osWindow->toFront(true)`, `focusWindow()` also giving the content focus; `toggleWindowFocus()`, `aWindowHasFocus()` and `childBoundsChanged()` consider floating windows only.
- [x] `getWindow()`'s doc: "The floating window with `id`, or nullptr when it is gone or detached."
- [x] `relayoutDetachedWindows()` calls `Relayout::wholeTree()` on each `osWindow`.
- [x] Commit.

## Chapter 3 — The console uses the layer's detach

The console swapped hosts by destroying and rebuilding itself, through a Detach entry in its own menu.

Not testable: an OS window needs a native peer.

- [x] `ConsoleController`: delete `osWindow`, `openInOsWindow()`, `requestSwap()`, `handleAsyncUpdate()`, `Pending`, `pending` and the `juce::AsyncUpdater` base; `buildContent()` takes no argument.
- [x] `open()`: bring `floatingWindowId` forward when `floatingLayer.isOpen()` says so, else `openInFloatingLayer()`; then `recordOpen(true)` as today.
- [x] `openInFloatingLayer()`: after `open()`, set the detached-changed callback to `setConsoleInOsWindow(detached)` plus `persistSettings()`, and when `isConsoleInOsWindow()` call `setContentSize(config.getOsWindowWidth(), config.getOsWindowHeight())` on the window, then `floatingLayer.detach()`.
- [x] `isOpen()` asks `floatingLayer.isOpen()`; `closeHosts()` closes the one id; `relayoutAll()` calls `relayoutEditor` then `floatingLayer.relayoutDetachedWindows()`.
- [x] `ConsoleComponent`: delete `setDetached()`, `detached`, `onDetachToggled`, `detachId` and the Detach node; the class and `rebuildMenu()` docs name the Log Level folder only.
- [x] Commit.

## Chapter 4 — The manual viewer uses the layer's detach

The manual viewer kept its own OS window and a title-bar Detach button, which the shared menu replaces.

Not testable: an OS window needs a native peer.

- [x] `ManualViewerController`: the same removals as the console's, with `isManualViewerInOsWindow()`, `setManualViewerInOsWindow()` and `getViewerOsWindowWidth()` / `Height()`; `currentViewer()` casts `floatingLayer.getContent(floatingWindowId)`.
- [x] `ManualViewerComponent`: delete `detachButton`, `setDetached()`, `getDetachButton()`, `onDetachToggled`, `detached` and `stripHeight()`, and the strip from `paint()` and `resized()`; the class doc drops the strip.
- [x] `ManualConfig`: delete `viewerHeaderHeight`, `viewerHeaderBackgroundKey`, `viewerDetachButtonKey` and `viewerDetachButtonWidth` everywhere; the `Manual` entry's `ManualViewport, 26, ManualViewerHeader_Background, ManualViewerDetachButton, 64, 200, 22,` becomes `ManualViewport, 200, 22,`.
- [x] Delete the `ManualViewerDetachButton` and `ManualViewerHeader_Background` keys and their entries.
- [x] Commit.

## Chapter 5 — Manual, docs and verification

- [x] `res/manual/panel.md`: a "Window Menu {#window.menu}" section with all three bands — Beginner: "Detach moves the window into its own window outside the plugin, and Attach brings it back."; Advanced: "A detached window stays open when you switch tabs."; Expert: "The console and the manual remember which host they were last in."
- [x] `res/manual/console.md`: the menu entry text drops detaching and points to the window menu; `res/manual/manual.md`: any mention of a Detach button points to the window menu.
- [x] `docs/structure.md` lists `WindowMenuComponent`; `docs/glossary.md`: "Window menu — the title-bar menu on every floating window, and the strip menu on a detached one, holding Detach or Attach."
- [x] Create `docs/human-documentation/src/Graphics/Units/WindowMenuComponent.md` from this plan's decisions, and append one sentence each to the mirrored docs of `OsWindowComponent`, `FloatingWindowComponent`, `FloatingLayerComponent`, `ConsoleController`, `ConsoleComponent`, `ManualViewerController`, `ManualViewerComponent` and `ManualConfig`, without reading them; then `python scripts/check_doc_links.py`.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes, `ManualCoverage` included.
- [x] Commit, tick, and set Status to finished with fxp-7 active.
