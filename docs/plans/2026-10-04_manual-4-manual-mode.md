# Manual 4 — Manual mode

Builds the global read-only exploration mode: the header toggle and F1, the overlay that outlines documented elements and intercepts clicks, the scrolling tooltip, and the keyboard route (design: `docs/plugin-vision.md` §9 "Implementation design").

## Status

- **Finished** 2026-10-05; manual-5 is now the active plan of the set.
- Last completed: chapter 7.
- Next: nothing.
- Drift: `scripts/check_comments.py` bans the words "chapter", "plan" and ".md" in comments, so every comment this plan quotes is reworded around them (for example "manual file", "contents file", "Markdown page").
- Drift: JUCE's default click flags equal `setInterceptsMouseClicks(true, false)` and still pass clicks to children, so `componentBeneath()` follows JUCE's own routing through `hitTest()` and the test asserts a `(false, false)` child is skipped instead.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigKeys.h` | tooltip, overlay and toggle keys |
| `src/Manual/ManualConfig.h` | tooltip and overlay fields |
| `src/Graphics/Configs/ConfigFactory.cpp` | registrations |
| `src/Manual/ManualTooltipComponent.h/.cpp` | new |
| `src/Manual/ManualModeOverlayComponent.h/.cpp` | new |
| `src/Manual/ManualModeController.h/.cpp` | new |
| `src/Graphics/Navigation/NavigationController.h/.cpp` | `manualInterceptor`, `cancelAdjust()` |
| `src/PluginEditor.h/.cpp` | toggle button, controller, keys, right-click on chrome, layering |
| `src/Tests/UnitTests/ManualCoverageTests.cpp` | `componentBeneath` section |
| `src/Tests/UnitTests/NavigationTests.cpp` | interceptor cases |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md` | updated |

## Shared rules for every chapter

- Create `.h/.cpp` pairs with `python scripts/new_file.py --name <Name> --type cpp --dest src/Manual`.
- Run `python scripts/check_comments.py` before each commit; it must report 0 findings.
- Each new `src/` file gets a mirrored doc and a `docs/structure.md` line in the same commit.
- Every class here is message-thread only; say so once in its header comment.

---

## 1. Config for the tooltip, overlay and toggle

The mode's three visible parts are styled like everything else.

- [x] In `ConfigKeys.h` add `StateColorType` keys `ManualTooltip_Outline`, `ManualOverlay_Outline`, `ManualModeButtonIcon_Background`, `ManualModeButtonIcon_Outline`, `ManualModeButtonIcon_Icon`; `ButtonTextType` `ManualTooltipLinkButton`; `ButtonIconType` `ManualModeButtonIcon` (`// The global header's latching manual-mode toggle`); `EdgeType` `ManualModeButtonIcon_Margin`.
- [x] Append these `ManualConfig` constructor parameters, members, getters and `describeFields()` rows before `paddingKey`, in this order: `int tooltipWidth`, `int tooltipMaxHeight`, `int tooltipGap`, `ConfigKeys::StateColorType tooltipOutlineKey`, `float tooltipOutlineWidth`, `ConfigKeys::ButtonTextType tooltipLinkButtonKey`, `int tooltipLinkRowHeight`, `ConfigKeys::StateColorType overlayOutlineKey`, `float overlayOutlineWidth`, `float overlayHoverOutlineWidth`, `int overlayRefreshHz`.
- [x] Register in `ConfigFactory.cpp`:
  - `ManualTooltip_Outline` → `Foreground_2`; `ManualOverlay_Outline` → base `Color_1` with `{Hover, Color_2}`;
  - the three `ManualModeButtonIcon_*` colours with the same base/hover/select values as the `PresetBrowserButtonIcon_*` three;
  - `edgeConfigs.emplace(ManualModeButtonIcon_Margin, EdgeConfig(3));`
  - `buttonIconConfigs.emplace(ManualModeButtonIcon, ButtonIconConfig(ManualModeButtonIcon_Background, ManualModeButtonIcon_Outline, ManualModeButtonIcon_Icon, FontManager::Icon, 14, 2.0f, 4.0f, 28, 28, ManualModeButtonIcon_Margin, true));`
  - `ManualTooltipLinkButton` as `ManualViewerDetachButton` is (manual-2);
  - the `Manual` config's new values `320, 360, 6, ManualTooltip_Outline, 1.0f, ManualTooltipLinkButton, 24, ManualOverlay_Outline, 1.0f, 2.0f, 10`.
- [x] Commit: `feat(manual): config for the tooltip, overlay and toggle`.

Not testable (style values).

## 2. Tests first

Two parts of the mode have right answers: which component a click lands on, and what navigation does while the mode is armed.

- [x] Add `beginTest("the component beneath a point")` to `ManualCoverageTests.cpp`, building plain `juce::Component` trees by hand and asserting `ManualModeOverlayComponent::componentBeneath()` returns:
  - the deepest visible child containing the point;
  - the child under a `setInterceptsMouseClicks(false, true)` layer when the point is over one, and the layer's parent when it is not;
  - the parent, not the child or its grandchild, when the child is `setInterceptsMouseClicks(false, false)`;
  - the root when the only child under the point is the excluded one;
  - nothing hidden.
- [x] Add to `NavigationTests.cpp` a `beginTest("a manual interceptor replaces activation")` using the file's existing `TestNode` fixtures: with `manualInterceptor` returning true, Return on a leaf calls the interceptor with `alternative == false` and does not call `activate()`; Alt+Return calls it with `true`; with it returning false, Return falls through to `activate()`; Page Down on an adjustable leaf does not enter `Mode::Adjusting`; Page Down on a level still enters it.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage` and `--filter Navigation`; both must fail.
- [x] Commit: `test(manual): what manual mode intercepts`.

## 3. The navigation hook

Keyboard users reach the tooltip through the same keys that would otherwise press or adjust.

- [x] Add to `NavigationController.h`:

```cpp
/**
    While set, Return, Space and Alt+Return on the selection call this instead of activating it, and
    Page Down never begins adjusting; returning false lets that press activate as usual.

    @param target      the selected stop's component.
    @param alternative true for Alt+Return.
*/
std::function<bool(juce::Component& target, bool alternative)> manualInterceptor;

/** Leaves adjust mode now, as Page Up would; does nothing while navigating. */
void cancelAdjust();
```

- [x] In `keyPressed()`, call `manualInterceptor` just before the `ScopedKeyboardActivation` block and return `true` after `notifyChanged()` when it consumes the key; `cancelAdjust()` calls `endAdjust()`.
- [x] In `stepInward()`, skip both branches that set `Mode::Adjusting` while `manualInterceptor` is set, returning false.
- [x] Run `--filter Navigation` until it passes.
- [x] Commit: `feat(navigation): manual mode can intercept activation`.

## 4. The tooltip

One fixed-width popup shows an entry at the current level, scrolls past a capped height, and links to the full manual.

- [x] Create `src/Manual/ManualTooltipComponent.h`:

```cpp
/** One manual entry beside the element it explains: a scrolling document over an "Open in Manual" button. */
class ManualTooltipComponent  : public BaseComponent
{
public:
    /** Builds the document from `blocks`; `library` supplies images and must outlive this. */
    ManualTooltipComponent(ConfigKeys::ManualType key, const ManualLibrary& library, std::vector<ManualBlock> blocks);

    /** The height that shows everything, capped at the config's tooltipMaxHeight. */
    [[nodiscard]] int getPreferredHeight();

    /** Fired when the "Open in Manual" button is pressed. */
    std::function<void()> onOpenInManual;

    /** Fired with the target when a link inside the entry is clicked. */
    std::function<void(const juce::String& anchor)> onLinkClicked;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /**
        Where a `size` tooltip goes beside `anchorArea` inside `container`: right of it, else left,
        else below, else above, `gap` away, then shifted to fit inside `container`.
    */
    [[nodiscard]] static juce::Rectangle<int> placeBeside(juce::Rectangle<int> anchorArea, juce::Rectangle<int> size,
                                                          juce::Rectangle<int> container, int gap);

private:
    const ManualConfig& config;
    std::unique_ptr<ViewportVerticalComponent> viewport;
    std::unique_ptr<ManualDocumentComponent> document;
    std::unique_ptr<ButtonTextComponent> openButton;
};
```

- [x] The width is always `tooltipWidth`; `getPreferredHeight()` is `min(tooltipMaxHeight, document->getHeightForWidth(tooltipWidth - 2 * outline) + tooltipLinkRowHeight + 2 * outline)`.
- [x] `resized()` takes `tooltipLinkRowHeight` off the bottom for `openButton` (label `"Open in Manual"`) and lays the viewport over the rest with `layOutContent(document height)`; `paint()` draws the `tooltipOutlineKey` outline at `tooltipOutlineWidth` over the document's own background.
- [x] Commit: `feat(manual): the manual tooltip`.

Not testable (layout, rule 2).

## 5. The overlay and the controller

One overlay above every panel and floating window intercepts what manual mode intercepts, and one controller owns the mode.

- [x] Create `src/Manual/ManualModeOverlayComponent.h`:

```cpp
class ManualModeController;

/** Covers the editor while manual mode is armed: outlines documented elements, and turns clicks into tooltips. */
class ManualModeOverlayComponent  : public juce::Component, private juce::Timer
{
public:
    /** `controller` and `editor` must outlive this. */
    ManualModeOverlayComponent(ManualModeController& controller, juce::Component& editor);

    /** Starts or stops the outline refresh timer at the config's overlayRefreshHz. */
    void setRefreshing(bool shouldRefresh);

    /** Recomputes every outline and repaints when any changed. */
    void refreshOutlines();

    /** False over chrome so its clicks pass through; true everywhere else, the tooltip included. */
    bool hitTest(int x, int y) override;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    /** Either button shows the entry for the component beneath the press. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Hands the wheel to the component beneath, so scrolling and zooming views still work. */
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /**
        The deepest component under `point` (in `root`'s coordinates) that a click would reach,
        honouring each child's visibility, hitTest() and getInterceptsMouseClicks(), and never `excluded`.
    */
    [[nodiscard]] static juce::Component* componentBeneath(juce::Component& root, juce::Point<int> point,
                                                           const juce::Component* excluded);

private:
    void timerCallback() override { refreshOutlines(); }

    /** One outline: the union of every visible component carrying `anchor` under one parent. */
    struct Outline
    {
        juce::String anchor;
        juce::Rectangle<int> area;
        bool operator==(const Outline&) const = default;
    };

    ManualModeController& controller;
    juce::Component& editor;
    std::vector<Outline> outlines;
    juce::String hoveredAnchor;
};
```

- [x] `componentBeneath()` walks children front to back (reverse child order), skipping `excluded` and invisible children, descends into the first whose local bounds contain the point and whose `hitTest()` is true (which applies `getInterceptsMouseClicks` as JUCE's own routing does), and returns the parent when no child qualifies; run the chapter-2 filter until it passes.
- [x] `refreshOutlines()` walks every descendant of `editor` except this overlay; it keeps a component that is visible through its parents (`FloatingLayerComponent::isVisibleThroughParents`), not within chrome, and whose `ManualAnchor::of()` names a non-chapter entry documented at the controller's level; its area is its bounds in editor coordinates clipped by every ancestor's bounds; areas with the same anchor and the same parent are unioned.
- [x] `paint()` strokes every outline in `overlayOutlineKey`'s base colour at `overlayOutlineWidth`, and the hovered anchor's outlines in its Hover colour at `overlayHoverOutlineWidth`.
- [x] `mouseMove` stores `controller.resolveAnchor(*componentBeneath(...))` as `hoveredAnchor` and repaints when it changed; `mouseExit` clears it.
- [x] `mouseWheelMove` calls the beneath component's `mouseWheelMove(e.getEventRelativeTo(target), wheel)`.
- [x] Create `src/Manual/ManualModeController.h`:

```cpp
/** Owns manual mode: whether it is armed, the level it shows, the overlay and the open tooltip. */
class ManualModeController  : private juce::ChangeListener
{
public:
    /** Adds the hidden overlay to `editor`; `library` must outlive this; `openInViewer` opens the full manual at an anchor. */
    ManualModeController(juce::Component& editor, ManualLibrary& library,
                         std::function<void(const juce::String& anchor)> openInViewer);

    /** Stops listening to the library and removes the overlay from the editor. */
    ~ManualModeController() override;

    /** Arms or disarms; disarming closes the tooltip; fires onArmedChanged only on a change. */
    void setArmed(bool shouldBeArmed);
    [[nodiscard]] bool isArmed() const noexcept { return armed; }
    void toggle() { setArmed(! armed); }

    /** Fired with the new state after every arm or disarm. */
    std::function<void(bool armed)> onArmedChanged;

    /** Changes the level the overlay outlines and the tooltip renders, refreshing both. */
    void setLevel(ManualLevel newLevel);
    [[nodiscard]] ManualLevel getLevel() const noexcept { return level; }

    /** The first anchor at or above `component`, up to the editor, documented at the current level; empty when none. */
    [[nodiscard]] juce::String resolveAnchor(juce::Component& component) const;

    /** Shows the tooltip for `component`'s resolved anchor beside it; closes any tooltip and returns false when nothing resolves. */
    bool showEntryFor(juce::Component& component);

    /** The keyboard route: false for plain Return or Space on chrome, else shows the entry, or opens it in the viewer when its tooltip already shows. */
    bool activateFromKeyboard(juce::Component& component, bool alternative);

    /** Closes the tooltip; returns whether one was open. */
    bool closeTooltip();

    [[nodiscard]] ManualModeOverlayComponent& getOverlay() noexcept { return *overlay; }

private:
    /** Re-shows the open tooltip's anchor after a reload, or closes it when the anchor is gone. */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    juce::Component& editor;
    ManualLibrary& library;
    std::function<void(const juce::String&)> openInViewer;

    ManualLevel level;
    bool armed = false;

    std::unique_ptr<ManualModeOverlayComponent> overlay;
    std::unique_ptr<ManualTooltipComponent> tooltip;
    juce::String tooltipAnchor;
    juce::Component::SafePointer<juce::Component> tooltipTarget;
};
```

- [x] The constructor reads `level` from `UserSettingsManager`, builds the overlay with `setInterceptsMouseClicks(true, true)` and adds it to `editor` hidden; `setArmed` shows or hides it and starts or stops its refresh.
- [x] `showEntryFor()` renders `ManualLibrary::render(*library.find(anchor), level)` into a new `ManualTooltipComponent`, sized `tooltipWidth` x `getPreferredHeight()`, placed with `placeBeside(editor.getLocalArea(&component, component.getLocalBounds()), size, editor.getLocalBounds(), tooltipGap)`, added to the overlay; its `onOpenInManual` calls `openInViewer(tooltipAnchor)` and its `onLinkClicked` calls `openInViewer(anchor)`.
- [x] Commit: `feat(manual): the manual-mode overlay and controller`.

## 6. The editor

The toggle sits right of the main menu, F1 toggles anywhere, and Escape steps back out.

- [x] In `PluginEditor.h` add `std::unique_ptr<ButtonIconComponent> manualModeButton;`, `std::unique_ptr<ManualModeController> manualMode;` (declared after `manualViewer`, before `navigation`), and:

```cpp
/** The key that arms and disarms manual mode; F1 is the platform-conventional help key. */
[[nodiscard]] static juce::KeyPress manualModeKey() { return juce::KeyPress(juce::KeyPress::F1Key); }
```

- [x] Build `manualModeButton` with `ConfigKeys::ManualModeButtonIcon` and the Phosphor `question` glyph `0xE3E8` (verified against `@phosphor-icons/web` 2.1.1, whose `list` `0xE2F0` and `caret-left` `0xE138` match the codepoints already used here); title `"Manual Mode"`, anchor `ManualAnchors::headerManualMode`, `ManualAnchor::markChrome`; add it to `mainPanel` and to `headerRegion`'s list after `presetBrowser`.
- [x] In `resized()`, take the button's fixed width off the right of `tabrow` before the preset browser takes its slot, so the button sits right of the browser's menu button.
- [x] Build `manualMode` after `manualViewer` and before `navigationOverlay`, with `ManualLibrary::getInstance()` and `[this](const juce::String& anchor) { manualViewer->open(anchor); }`.
- [x] `manualModeButton->onToggle` calls `manualMode->setArmed(on)`; `manualMode->onArmedChanged` sets the button's state silently, disarms any armed modulator, calls `navigation->cancelAdjust()`, and sets `navigation->manualInterceptor` to `[this](juce::Component& c, bool alt) { return manualMode->activateFromKeyboard(c, alt); }` when armed and to `nullptr` when not.
- [x] `onManualLevelChosen` also calls `manualMode->setLevel(level)`.
- [x] In `resized()`, after raising `floatingLayer`, give the overlay `getLocalBounds()` and raise it, before the navigation overlay is raised.
- [x] In `keyPressed()`, after the console key: `manualModeKey()` toggles the mode; after the navigation call: Escape while armed closes the tooltip, or disarms when none was open, and returns true.
- [x] In `mouseDown()`, first: while armed, a popup-menu press whose `originalComponent` is within chrome and not inside the overlay (`! manualMode->getOverlay().isParentOf(...)`) calls `manualMode->showEntryFor(*event.originalComponent)` and returns.
- [x] Update the `keyPressed()` and `mouseDown()` header comments to name the manual-mode behaviour.
- [x] Run `python scripts/run_unit_tests.py` (the whole suite).
- [x] Commit: `feat(manual): manual mode in the editor`.

## 7. Documentation

- [x] `docs/conventions.md` "Manual & preset system": add "Manual mode is one overlay above the floating layer and below the navigation ring; chrome is marked with `ManualAnchor::markChrome` and passes clicks through."
- [x] `docs/glossary.md` **Manual mode**: name the overlay and the tooltip.
- [x] `docs/structure.md`: the three new `src/Manual/` pairs.
- [x] Tick every box, set Status to finished, set manual-5's Status to active and remove its ⛔ banner.
- [x] Commit: `docs(manual): record manual mode`.
