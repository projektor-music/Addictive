# Visual fixes from the testing round

The set runs console polish 1 → console polish 2 → default skin file → **visual fixes** (the chip assignment menu was done first, at the developer's call).

Four small look-and-feel corrections the developer found while testing.

## Status

- **Finished**, the last of the set; the developer's manual pass over the whole set is next.
- **Last completed:** chapter 2.
- **Next:** nothing.
- **Drift:** `juce::Viewport` already inherits `ScrollBar::Listener` privately, so the overlay bar is listened to by a nested `OverlayBarListener` member instead; `ViewportVerticalTests`' visible-width case now asserts the full width.
- **Decisions already taken, so nothing below is open:** the generate tab's vertical scrollbar becomes an overlay so the generator no longer jumps when it appears; the envelope graph's bottom padding is 0, so its background and sustain drop-lines reach the scrollbar and zero-level handles show as half circles; the remap insert's preview gets the curve editor's outline; the LFO card's outline becomes `Foreground_3`, matching the anchor envelope card, while its header accent line and chip stay blue.
- **Reversal recorded:** the LFO card's outline was its type accent by an earlier decision; the developer reversed it, choosing to match the anchor card over also neutralising the header accent.
- **Tests:** none; every change here is layout and colour, verified by eye.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Graphics/Components/Viewport/ViewportVerticalComponent.h` / `.cpp` | 1 | Overlay scrollbar. |
| `src/Graphics/Configs/ConfigFactory.cpp` | 2 | Envelope padding, LFO outline. |
| `src/Graphics/Configs/ConfigKeys.h` | 2 | `LfoPanel_OutlineMain`; `AhdsrGraph_Padding` comment. |
| `src/Modulation/Ahdsr/AhdsrGraphComponent.cpp` | 2 | The padding comment in `paint()`. |
| `src/Generate/Overtone/Inserts/RemapInsert.cpp` | 2 | Preview outline. |
| `docs/glossary.md`, `docs/human-documentation/…` | 1, 2 | See the checkboxes. |

## 1. Overlay scrollbar

The viewport hides JUCE's own bar and draws its own over the content, so the content keeps the viewport's full width.

### `ViewportVerticalComponent.h`

```cpp
class ViewportVerticalComponent  : public BaseViewportComponent,
                                   private juce::ScrollBar::Listener
{
public:
    explicit ViewportVerticalComponent(ConfigKeys::ViewportVerticalType key);

    ~ViewportVerticalComponent() override;

    // layOutContent()'s doc keeps every paragraph except its first sentence, which becomes:
    // "Sets the viewed component's width to this viewport's full width, and its height to the larger
    // of the visible height and `minimumContentHeight`."
    void layOutContent(int minimumContentHeight);

    /** Lays the viewport out, then places the overlay bar along the right edge. */
    void resized() override;

    /** Keeps the overlay bar's range and position in step with the view. */
    void visibleAreaChanged(const juce::Rectangle<int>& newVisibleArea) override;

    // contentHeightFor() and the private config reference are unchanged.

private:
    /** Scrolls the view to where the overlay bar was dragged. */
    void scrollBarMoved(juce::ScrollBar* bar, double newRangeStart) override;

    /** Sizes, ranges and shows or hides the overlay bar, and keeps it above the content. */
    void syncOverlayBar();

    // Drawn over the content's right edge rather than beside it, so the content never loses width
    // when the bar appears.
    juce::ScrollBar overlayBar { true };
};
```

- Constructor: `setScrollBarsShown(false, false, true, false)` replaces `setScrollBarsShown(true, false)`; then `addChildComponent(overlayBar)` and `overlayBar.addListener(this)`.
- Destructor: `overlayBar.removeListener(this)`.
- `layOutContent()`: one `content->setSize(getWidth(), height)` with `height = contentHeightFor(getHeight(), minimumContentHeight)`; the two-step comment goes, since nothing takes width any more.
- `resized()`: `juce::Viewport::resized()` then `syncOverlayBar()`.
- `syncOverlayBar()`: with no viewed component, hide the bar and return; otherwise `setRangeLimits(0.0, contentHeight, juce::dontSendNotification)`, `setCurrentRange(getViewPositionY(), getViewHeight(), juce::dontSendNotification)`, bounds `{ getWidth() - getScrollBarThickness(), 0, getScrollBarThickness(), getHeight() }`, visible only when the content is taller than the view, and `toFront(false)`.
- `scrollBarMoved()`: `setViewPosition(getViewPositionX(), juce::roundToInt(newRangeStart))`.
- The class doc's "It uses juce::Viewport's own scrollbar" paragraph becomes: "Its scrollbar is its own juce::ScrollBar drawn over the content's right edge, because JUCE's built-in bar takes width from the content and made the generator jump when it appeared." The ScrollBarHorizontalComponent sentence stays.

### Checkboxes

- [x] Implement the overlay bar.
- [x] Run the unit suite until green.
- [x] Append to `docs/human-documentation/src/Graphics/Components/Viewport/ViewportVerticalComponent.md` "## Why the scrollbar is an overlay" — "The developer saw the generator jump sideways when JUCE's bar appeared and took width, so the bar now floats over the content's right edge."
- [x] Commit `fix(ui): overlay the tab area's scrollbar so the generator keeps its width`.

## 2. Envelope floor, remap outline and LFO outline

### Envelope graph

- `ConfigFactory.cpp`: `edgeConfigs.emplace(AhdsrGraph_Padding, EdgeConfig(8, 8, 0, 8));`, and its comment becomes: "Padding rather than margin, so a handle at time zero or full level is drawn whole; none at the bottom, so the graph's floor meets the scrollbar and a zero-level handle shows as a half circle, as the developer chose."
- `ConfigKeys.h`: `AhdsrGraph_Padding`'s comment becomes "Inset between the graph's border and its plotting area on three sides; none at the bottom, so the floor meets the scrollbar".
- `AhdsrGraphComponent::paint()`'s first comment becomes: "getContentBounds() rather than getLocalBounds(): the padding keeps a handle at time zero or full level whole, and the bottom has none, so the floor meets the scrollbar."

### Remap preview

At the end of `RemapInsert::paintPreview()`:

```cpp
    // The curve editor's own outline, so the preview reads as the same graph the expanded editor shows.
    const auto& outline = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    g.setColour(ColorManager::getInstance().get(outline.getBase()));
    g.drawRect(area, (int) config.getOutlineWidth());
```

### LFO card outline

- `ConfigKeys.h` `StateColorType` gains `LfoPanel_OutlineMain` ("The LFO card's border color") in the `LfoPanel_` group.
- `ConfigFactory.cpp`: `stateColorConfigs.emplace(LfoPanel_OutlineMain, StateColorConfig(ColorManager::Foreground_3));` beside the other `LfoPanel_` colours, and the `LfoPanel` entry's outline key `ModulatorAccent_Lfo` becomes `LfoPanel_OutlineMain`.
- The comment before `ModulatorAccent_AmpEnv` changes "on its own card's outline today" to "on its card's header accent line and on an assignment's chip".
- The comment before `LfoPanel_Background` drops its last sentence about the outline and gains: "Its outline matches the anchor card's, as the developer chose; the header's accent line carries the type."
- The comment before the `LfoPanel` entry drops "Its OUTLINE key is the LFO's type accent, which is the whole of how the card announces what it is."

### Checkboxes

- [x] Apply the envelope padding and its three comments.
- [x] Add the remap preview outline.
- [x] Add `LfoPanel_OutlineMain` and repoint the LFO card's outline, with the three comment edits.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Append to `docs/glossary.md`'s *Modulator type-color identity* entry: "Since 2026-10-02 a modulator card marks its type with its header's accent line rather than its outline, which matches the anchor card."
- [x] Append to `docs/human-documentation/src/Modulation/Lfo/LfoComponent.md` "## Why the card's outline is neutral" — "The developer reversed the accent-coloured outline, choosing to match the anchor card over also neutralising the header accent."
- [x] Commit `fix(ui): envelope floor meets its scrollbar, remap preview outline, neutral LFO outline`.
- [x] Tick this plan's boxes, set Status to finished, and note the developer's manual pass over the whole set is next.
