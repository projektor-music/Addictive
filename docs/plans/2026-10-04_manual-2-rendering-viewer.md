# Manual 2 — Rendering and the full-manual viewer

Draws parsed manual blocks on skin colours and fonts, hosts the whole manual in a detachable viewer, and puts the Manual and Manual Level entries in the menus (design: `docs/plugin-vision.md` §9 "Implementation design").

## Status

- **Finished** 2026-10-04; manual-3 is now the active plan of the set.
- Last completed: chapter 6.
- Next: nothing.
- Drift: `scripts/check_comments.py` bans the words "chapter", "plan" and ".md" in comments, so every comment this plan quotes is reworded around them (for example "manual file", "contents file", "Markdown page").

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigKeys.h` | `ManualType`, new colour, button and viewport keys |
| `src/Manual/ManualConfig.h` | new, header-only |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | `getManualConfig`/`setManualConfig`, registrations |
| `src/Graphics/Configs/ConfigRegistry.cpp` | `addFamily("Manual", ...)` |
| `src/Manual/ManualDocumentComponent.h/.cpp` | new |
| `src/Manual/ManualViewerComponent.h/.cpp` | new |
| `src/Manual/ManualViewerController.h/.cpp` | new |
| `src/Graphics/Units/PresetBrowserComponent.h/.cpp` | Manual entry, Manual Level folder; Help entry removed |
| `src/Graphics/Components/General/HeaderComponent.h/.cpp` | `setOpenManualHandler` |
| `src/Graphics/Components/General/PanelComponent.h/.cpp` | `setOpenManualHandler` |
| `src/PluginEditor.h/.cpp` | viewer controller, menu wiring, help window removed |
| `src/Graphics/Navigation/NavigationHelpComponent.h/.cpp` | deleted |
| `res/manual/contents.md`, `res/manual/keyboard-navigation.md`, `res/manual/manual.md` | updated / new |
| `docs/structure.md`, `docs/conventions.md` | updated |
| `docs/human-documentation/src/...` | new mirrors; `Graphics/Navigation/NavigationHelpComponent.md` deleted |

## Shared rules for every chapter

- Create `.h/.cpp` pairs with `python scripts/new_file.py --name <Name> --type cpp --dest <folder>` and header-only files with `--type header`.
- Run `python scripts/check_comments.py` before each commit; it must report 0 findings.
- Each new `src/` file gets a mirrored doc under `docs/human-documentation/src/` and a `docs/structure.md` line in the same commit.
- Every class here is message-thread only; say so once in its header comment.
- Rendering, layout and the viewer's look are verified by eye (testing rule 2), so chapters 1–3 are not testable.

---

## 1. The manual's config family

One config family styles every manual surface, so a skin can restyle the manual like anything else.

- [x] In `ConfigKeys.h` add `enum ManualType { Manual, };` with the comment `// The manual's document, viewer, tooltip and overlay`, placed beside `ConsoleType`.
- [x] In `ConfigKeys.h` `StateColorType` add, each with a one-line comment: `Manual_Background`, `Manual_Text`, `Manual_Heading`, `Manual_Link`, `Manual_CodeBackground`, `Manual_TableLine`, `ManualViewerSidebar_Background`, `ManualViewerHeader_Background`, `ManualViewerButton_Background`, `ManualViewerButton_Outline`, `ManualViewerButton_Text`.
- [x] In `ConfigKeys.h` `ButtonTextType` add `ManualViewerSidebarButton` and `ManualViewerDetachButton`; in `ViewportVerticalType` add `ManualViewport`; in `EdgeType` add `Manual_Padding`.
- [x] Create `src/Manual/ManualConfig.h`, following `src/Console/ConsoleConfig.h`'s shape exactly (constructor, getters, `operator==`, `describeFields()` with `FieldBounds::nonNegative()` on every size):

```cpp
class ManualConfig
{
public:
    ManualConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType textKey,
                 ConfigKeys::StateColorType headingKey, ConfigKeys::StateColorType linkKey,
                 ConfigKeys::StateColorType codeBackgroundKey, ConfigKeys::StateColorType tableLineKey,
                 FontManager::Type bodyFont, FontManager::Type boldFont, FontManager::Type italicFont,
                 FontManager::Type codeFont, FontManager::Type headingFont,
                 float bodyTextHeight, float heading1TextHeight, float heading2TextHeight, float heading3TextHeight,
                 float lineSpacing, int blockGap, int listIndent, int tableCellPadding,
                 ConfigKeys::ViewportVerticalType viewportKey,
                 int viewerHeaderHeight, ConfigKeys::StateColorType viewerHeaderBackgroundKey,
                 ConfigKeys::ButtonTextType viewerDetachButtonKey, int viewerDetachButtonWidth,
                 int viewerSidebarWidth, int viewerSidebarRowHeight,
                 ConfigKeys::ButtonTextType viewerSidebarButtonKey, ConfigKeys::StateColorType viewerSidebarBackgroundKey,
                 int viewerOsWindowWidth, int viewerOsWindowHeight,
                 std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

    // One getter per field, named get<Field>() (getBodyFont(), getLineSpacing(), getViewerOsWindowWidth(), ...).
    bool operator==(const ManualConfig&) const = default;
    [[nodiscard]] static const FieldTable<ManualConfig>& describeFields();
    // private: one member per constructor parameter, same names.
};
```

- [x] Field meanings, one `@param` line each: `lineSpacing` is a multiple of the text height (bounds 1.0–10.0); `blockGap` is the vertical gap between blocks; `listIndent` is the left inset of list items and of each sidebar depth step; `tableCellPadding` insets every table cell.
- [x] In `ConfigFactory.h/.cpp` add `getManualConfig(ConfigKeys::ManualType)` and `setManualConfig(ConfigKeys::ManualType, const ManualConfig&)` plus the `std::map<ConfigKeys::ManualType, ManualConfig> manualConfigs;` member, copying the console pair's shape; include `"Manual/ManualConfig.h"`.
- [x] Register in `ConfigFactory.cpp`:
  - colours: `Manual_Background` → `Background_popup`, `Manual_Text` → `Text_main`, `Manual_Heading` → `Text_header`, `Manual_Link` → `Color_1`, `Manual_CodeBackground` → `Textfield`, `Manual_TableLine` → `Foreground_2`, `ManualViewerSidebar_Background` → `Background_2`, `ManualViewerHeader_Background` → `Background_2`, and the three `ManualViewerButton_*` with the same base/hover/select values as `TabButton_Background`, `TabButton_Outline`, `TabButton_Text`;
  - `edgeConfigs.emplace(Manual_Padding, EdgeConfig(10));`
  - `viewportVerticalConfigs.emplace(ManualViewport, ViewportVerticalConfig(150.0f));`
  - `ManualViewerSidebarButton` and `ManualViewerDetachButton` as `ButtonTextConfig(ManualViewerButton_Background, ManualViewerButton_Outline, ManualViewerButton_Text, FontManager::Main, 13, 1.0f, 3.0f)`;
  - `manualConfigs.emplace(Manual, ManualConfig(Manual_Background, Manual_Text, Manual_Heading, Manual_Link, Manual_CodeBackground, Manual_TableLine, FontManager::Header, FontManager::Header_italic, FontManager::Main, FontManager::Mono, FontManager::Header_italic, 14.0f, 22.0f, 18.0f, 15.0f, 1.25f, 8, 16, 4, ManualViewport, 26, ManualViewerHeader_Background, ManualViewerDetachButton, 80, 200, 22, ManualViewerSidebarButton, ManualViewerSidebar_Background, 900, 640, Manual_Padding));`
- [x] In `ConfigRegistry.cpp` add `addFamily("Manual", &ConfigFactory::getManualConfig, &ConfigFactory::setManualConfig);` in alphabetical position.
- [x] Commit: `feat(manual): the manual config family`.

## 2. The document renderer

One component draws a list of manual blocks, so the tooltip and the viewer cannot render the same text two ways.

- [x] Create `src/Manual/ManualDocumentComponent.h`:

```cpp
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Manual/ManualConfig.h"
#include "Manual/ManualLibrary.h"

/** Draws manual blocks top to bottom at whatever width it is given; its height comes from getHeightForWidth(). */
class ManualDocumentComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config; `library` supplies images and must outlive this. */
    ManualDocumentComponent(ConfigKeys::ManualType key, const ManualLibrary& library);

    /** Replaces what is shown and re-lays out at the current width. */
    void setBlocks(std::vector<ManualBlock> blocksToShow);

    /** Lays the blocks out at `width` and returns the height they need, padding included. */
    [[nodiscard]] int getHeightForWidth(int width);

    /** The top of the heading carrying `anchor`, in this component's coordinates, from the last layout. */
    [[nodiscard]] std::optional<int> getAnchorY(const juce::String& anchor) const;

    /** Fired with the target anchor when a link is clicked. */
    std::function<void(const juce::String& anchor)> onLinkClicked;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** One thing paint() draws, in this component's coordinates. */
    struct Piece
    {
        enum class Kind { Text, Fill, Line, Image };

        Kind kind = Kind::Text;
        juce::Rectangle<float> area;
        juce::TextLayout layout;              // Text only
        juce::Image image;                    // Image only
        ConfigKeys::StateColorType colourKey; // Fill and Line only
    };

    /** A clickable link's area and target. */
    struct LinkArea
    {
        juce::Rectangle<float> area;
        juce::String anchor;
    };

    /** Rebuilds `pieces`, `links` and `anchorYs` for `width`; a no-op when already laid out at it. */
    void layOut(int width);

    /** `spans` as one attributed string in `baseFont` at `height`, links in the link colour. */
    [[nodiscard]] juce::AttributedString attributedFor(const std::vector<ManualSpan>& spans,
                                                       FontManager::Type baseFont, float height,
                                                       ConfigKeys::StateColorType colourKey) const;

    /** The link areas of a laid-out text piece at `origin`, matched by character range. */
    void collectLinks(const juce::TextLayout& layout, juce::Point<float> origin,
                      const std::vector<ManualSpan>& spans);

    const ManualConfig& config;
    const ManualLibrary& library;

    std::vector<ManualBlock> blocks;
    std::vector<Piece> pieces;
    std::vector<LinkArea> links;
    std::map<juce::String, int> anchorYs;

    int laidOutWidth = -1;
    int laidOutHeight = 0;
};
```

- [x] Implement the layout in `layOut(width)`, working inside the padded content width and stacking blocks with `blockGap` between them:
  - Heading: heading font at the heading-level height, `Manual_Heading` colour; record `anchorYs[anchor]` at the piece's top.
  - Paragraph: body font at body height, `Manual_Text` colour, word-wrapped by `juce::TextLayout::createLayout(attributed, width)`.
  - Lists: each item is a text piece inset by `listIndent`, with a marker piece (`•` or `<n>.`) in the indent.
  - Code block: a `Fill` piece in `Manual_CodeBackground` behind a code-font text piece inset by `tableCellPadding`.
  - Table: equal-width columns, each cell a text piece inset by `tableCellPadding`, row height the tallest cell, `Line` pieces in `Manual_TableLine` between rows and columns and around the table, header row in the bold font.
  - Image: `library.getImage(imageFile)` scaled down to the content width keeping its aspect ratio, never scaled up; a missing image draws its alt text as a paragraph instead.
- [x] In `attributedFor()`, pick per span: code font if `code`, else bold font if `bold`, else italic font if `italic`, else `baseFont`; colour `Manual_Link` if `linkAnchor` is set; extra line spacing `(lineSpacing - 1) * height`.
- [x] In `collectLinks()`, walk the layout's lines and runs, and for every run whose `stringRange` intersects a link span's character range add the run's glyph bounds (line ascent to descent) at `origin` as a `LinkArea`.
- [x] `mouseMove` sets `juce::MouseCursor::PointingHandCursor` over a link and the normal cursor elsewhere; `mouseUp` fires `onLinkClicked` for the link under the pointer.
- [x] `paint()` fills `Manual_Background` across the bounds, then draws every piece in order; colours resolve through `ConfigFactory::getStateColorConfig(key).getBase()` and `ColorManager`.
- [x] Commit: `feat(manual): the manual document renderer`.

## 3. The viewer and its controller

The full manual opens in one floating window that can detach into an OS window, like the console.

- [x] Create `src/Manual/ManualViewerComponent.h`:

```cpp
/** The full manual: a header strip with the Detach button, a contents sidebar, and the document scrolled to a requested anchor. */
class ManualViewerComponent  : public BaseComponent, private juce::ChangeListener
{
public:
    /** Builds every child from `key`'s config and renders `library` at `level`; `library` must outlive this. */
    ManualViewerComponent(ConfigKeys::ManualType key, ManualLibrary& library, ManualLevel level);

    /** Stops listening to the library. */
    ~ManualViewerComponent() override;

    /** Scrolls the document so the heading carrying `anchor` is at the top; does nothing for an unknown anchor. */
    void scrollToAnchor(const juce::String& anchor);

    /** Re-renders at `level`, keeping the chapter at the top of the view in place. */
    void setLevel(ManualLevel level);

    /** Labels the header button "Attach" when detached, "Detach" otherwise. */
    void setDetached(bool isDetached);

    /** Fired when the header button is pressed. */
    std::function<void()> onDetachToggled;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    /** Re-renders on a reload. */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    /** Rebuilds the sidebar rows and the document from the library at the current level. */
    void rebuild();

    const ManualConfig& config;
    ManualLibrary& library;
    ManualLevel level;

    std::unique_ptr<ButtonTextComponent> detachButton;
    std::unique_ptr<ViewportVerticalComponent> sidebarViewport;
    juce::Component sidebarHolder;
    std::vector<std::unique_ptr<ButtonTextComponent>> sidebarRows;
    std::unique_ptr<ViewportVerticalComponent> documentViewport;
    std::unique_ptr<ManualDocumentComponent> document;
};
```

- [x] `rebuild()` makes one sidebar row per chapter, labelled with the chapter title and inset by `depth * listIndent`, whose click calls `scrollToAnchor(chapter.overview.anchor)`; it hands `library.renderAll(level)` to the document.
- [x] `resized()` takes `viewerHeaderHeight` off the top (detach button right-aligned at `viewerDetachButtonWidth`), `viewerSidebarWidth` off the left for the sidebar viewport, and gives the document viewport the rest; the document's height is `document->getHeightForWidth(viewportWidth)` passed to `documentViewport->layOutContent()`.
- [x] `document->onLinkClicked` calls `scrollToAnchor`; `scrollToAnchor` uses `documentViewport->setViewPosition(0, *document->getAnchorY(anchor))`.
- [x] `setLevel()` notes the chapter whose anchor Y is nearest above the current view position, rebuilds, then scrolls back to it.
- [x] `paint()` fills the header strip with `viewerHeaderBackgroundKey` and the sidebar with `viewerSidebarBackgroundKey`.
- [x] Create `src/Manual/ManualViewerController.h`, mirroring `ConsoleController` member for member:

```cpp
/** Decides where the manual viewer lives, remembers that in settings.json, and opens it at an anchor. */
class ManualViewerController  : private juce::AsyncUpdater
{
public:
    /** `library` and `floatingLayer` must outlive this; `persistSettings` writes settings.json. */
    ManualViewerController(ManualLibrary& library, FloatingLayerComponent& floatingLayer,
                           std::function<void()> persistSettings);

    /** Closes whichever host is open. */
    ~ManualViewerController() override;

    /** Opens the viewer in the remembered host, or brings an open one forward, then scrolls to `anchor` (empty = top). */
    void open(const juce::String& anchor);

    /** Closes the viewer. */
    void close();

    /** Whether either host currently shows the viewer. */
    [[nodiscard]] bool isOpen() const;

    /** Re-renders an open viewer at `level`, and opens later ones at it. */
    void setLevel(ManualLevel level);

    /** Queues moving the viewer to its other host and recording that host. */
    void requestSwap();

private:
    void handleAsyncUpdate() override;
    [[nodiscard]] std::unique_ptr<ManualViewerComponent> buildContent(bool detached);
    void openInOsWindow();
    void openInFloatingLayer();
    void closeHosts();
    [[nodiscard]] ManualViewerComponent* currentViewer() const;

    enum class Pending { None, Close, Swap };

    ManualLibrary& library;
    FloatingLayerComponent& floatingLayer;
    std::function<void()> persistSettings;

    ManualLevel level;
    std::unique_ptr<OsWindowComponent> osWindow;
    FloatingLayerComponent::WindowId floatingWindowId = FloatingLayerComponent::invalidWindowId;
    Pending pending = Pending::None;

    // The anchor a swap reopens at, so moving hosts keeps the reader's place.
    juce::String lastAnchor;
};
```

- [x] The constructor reads `level` from `manualLevelFromIndex(UserSettingsManager::getInstance().getManualLevel())`; the window title is `"Manual"`; the OS window opens at `viewerOsWindowWidth` x `viewerOsWindowHeight`; the host choice is `UserSettingsManager::isManualViewerInOsWindow()`, flipped and persisted on a swap, exactly as `ConsoleController::handleAsyncUpdate()` does.
- [x] `currentViewer()` returns the OS window's content component or the floating window's `getContent()`, cast to `ManualViewerComponent*`.
- [x] Commit: `feat(manual): the full-manual viewer`.

## 4. Menus and the editor

"Help" becomes "Manual", every component header can open its own chapter, and the level is chosen from the global menu.

- [x] In `PresetBrowserComponent.h` remove `onOpenKeyboardHelp` and add:

```cpp
/** Fired when the "Manual" entry is chosen; the entry is offered only when this is set. */
std::function<void()> onOpenManual;

/** Fired with the chosen level when a "Manual Level" entry is chosen; the folder is offered only when this is set. */
std::function<void(ManualLevel)> onManualLevelChosen;

/** Ticks the "Manual Level" entry for `level` without firing onManualLevelChosen. */
void setManualLevel(ManualLevel level);

// private:
ManualLevel manualLevel = ManualLevel::Beginner;
```

- [x] In `PresetBrowserComponent.cpp` replace `openKeyboardHelpId` with `openManualId = "open-manual"` and add `manualLevelIdPrefix = "manual-level-"`; `rebuildMenu()` appends, after Keyboard Navigation, a "Manual" leaf when `onOpenManual` is set and a "Manual Level" folder when `onManualLevelChosen` is set, whose three leaves are labelled by `manualLevelName()`, carry ids `manual-level-0..2`, and have `checked` true only for `manualLevel`.
- [x] Choosing a level leaf hides the menu, stores the level and fires `onManualLevelChosen(manualLevelFromIndex(<suffix>))`.
- [x] Add to `HeaderComponent` and to `PanelComponent`:

```cpp
/** Offers a "Manual" entry in this header's preset menu that calls `handler`; an empty function removes it. Does nothing without a preset browser. */
void setOpenManualHandler(std::function<void()> handler);
```

  `HeaderComponent` assigns it to `presetBrowser->onOpenManual` when the browser exists; `PanelComponent` forwards to its header when it has one.
- [x] In `PluginEditor.h` remove the `NavigationHelpComponent` include and `keyboardHelpWindow`, include `"Manual/ManualViewerController.h"`, and add `std::unique_ptr<ManualViewerController> manualViewer;` declared after `console`, with the comment that it is destroyed before the floating layer it opens into.
- [x] In the editor constructor build `manualViewer` beside `console`, with `ManualLibrary::getInstance()`, `*floatingLayer` and the same settings-saving lambda.
- [x] Wire `presetBrowser->onOpenManual = [this] { manualViewer->open({}); };`.
- [x] Wire `presetBrowser->setManualLevel(manualLevelFromIndex(UserSettingsManager::getInstance().getManualLevel()))` and `presetBrowser->onManualLevelChosen` to store the index in `UserSettingsManager`, save `getSettingsFile()`, and call `manualViewer->setLevel(level)`.
- [x] Wire `testGenerator->setOpenManualHandler([this] { manualViewer->open("overtone"); });` and `modulatorPanel->setOpenManualHandler([this] { manualViewer->open("modulation"); });` (manual-3 replaces both literals with `ManualAnchors` constants).
- [x] Commit: `feat(manual): Manual and Manual Level menu entries open the viewer`.

Not testable beyond `PresetBrowserMenuTests`, which must still pass unchanged: run `python scripts/run_unit_tests.py --filter PresetBrowserMenu`.

## 5. The key list becomes a chapter

The settled navigation convention says the Help key list grows into the manual, so it moves into one.

- [x] Create `res/manual/keyboard-navigation.md` with `# Keyboard Navigation {#keyboardNavigation}`, a `### Beginner` band holding one sentence saying the mode is switched in the main menu, then a two-column pipe table `| Keys | Action |` holding exactly the ten rows of `NavigationHelpComponent::rows`, in order.
- [x] Create `res/manual/manual.md` with `# Using the Manual {#manual}` and a `### Beginner` band of three sentences: F1 or the header's question-mark button switches manual mode, clicking anything then explains it, and the main menu's Manual Level picks how deep the explanations go.
- [x] Set `res/manual/contents.md` to:

```markdown
- interface.md
- manual.md
- keyboard-navigation.md
```

- [x] Delete `src/Graphics/Navigation/NavigationHelpComponent.h/.cpp` and `docs/human-documentation/src/Graphics/Navigation/NavigationHelpComponent.md`, and grep `src/` and `docs/` (excluding `docs_old/`) for `NavigationHelpComponent` and `onOpenKeyboardHelp`, fixing every hit.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage`; the shipped-manual case must still report no problems.
- [x] Run `python scripts/check_doc_links.py`.
- [x] Commit: `feat(manual): the keyboard key list is a manual chapter`.

## 6. Documentation

- [x] `docs/conventions.md` Keyboard navigation bullet "the preset browser's menu offers a Help entry…": rewrite as "The global menu's Manual entry opens the full manual, whose Keyboard Navigation chapter holds the key list."
- [x] `docs/structure.md`: add the three new `src/Manual/` pairs and `ManualConfig.h`, the two new `res/manual/` files, and remove `NavigationHelpComponent`.
- [x] Tick every box, set Status to finished, set manual-3's Status to active and remove its ⛔ banner.
- [x] Commit: `docs(manual): record the viewer`.
