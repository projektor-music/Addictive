# Round 14 — Manual lag, Detach in the title bar, right-click only closes

⛔ **Do not start this plan until `2026-10-05_round-13-manual-buttons.md` is finished.** Order: `round-10` → `round-11` → `round-12` → `round-13` → `round-14` → `round-15`.

Design: `docs/plugin-vision.md` §9 "Implementation design", the two "Revised 2026-10-05" bullets (Detach in the floating title bar, right-click only closes the tooltip).

## Status

- **Finished** 2026-10-05.
- Last completed: chapter 3.
- Next: nothing; `round-15` is active.
- Drift: none.

## Files to be touched

| File | Change |
|---|---|
| `src/Manual/ManualDocumentComponent.cpp` | opaque, no layout at width 0, paint culls to the clip |
| `src/Manual/ManualModeOverlayComponent.h/.cpp` | hover repaints only the outlines that changed; right-click only closes |
| `src/Graphics/Components/General/FloatingWindowComponent.h/.cpp` | `setTitleBarAccessories()` |
| `src/Manual/ManualViewerComponent.h/.cpp` | strip only when detached, `getDetachButton()` |
| `src/Manual/ManualViewerController.cpp` | puts Detach in the floating title bar |
| `src/Graphics/Configs/ConfigFactory.cpp` | `ManualViewerDetachButton` style, detach width |
| `src/PluginEditor.h/.cpp` | right-click on chrome only closes the tooltip |
| `res/manual/header.md` | the manual-mode entry no longer promises right-click |
| `docs/human-documentation/src/Manual/ManualDocumentComponent.md`, `ManualModeOverlayComponent.md`, `ManualViewerComponent.md`, `ManualViewerController.md`, `.../General/FloatingWindowComponent.md`, `src/PluginEditor.md` | updated |
| `docs/lessons.md` | the width-0 layout discovery, via `scripts/manage_lessons.py` |

## Shared rules for every chapter

- Run `python scripts/check_comments.py` before each commit; it must report 0 findings (comments avoid the words "chapter", "plan" and ".md").
- No unit test is added; every change here is rendering, layout or mouse routing (rule 2).

---

## 1. The manual stops lagging

`ManualDocumentComponent::paint()` draws every piece of the whole manual on every repaint, the viewer's constructor lays the whole manual out once at width 0 (one word per line) before its real layout, and the overlay repaints itself — the whole editor beneath it — on every hover change.

- [x] In the `ManualDocumentComponent` constructor add `setOpaque(true);` with the comment `// paint() fills every pixel, so nothing behind it repaints while scrolling.`
- [x] In `layOut()`, after `pieces.clear(); links.clear(); anchorYs.clear();`, add:
  ```cpp
  // Before its first layout the component has no width, and laying out at one pixel wraps every word.
  if (width <= 0)
  {
      laidOutHeight = 0;
      return;
  }
  ```
- [x] In `paint()`, take `const auto clip = g.getClipBounds().toFloat();` after the fill and skip any piece whose `area` does not intersect it (`if (! piece.area.intersects(clip)) continue;`), with the comment `// Only what the viewport shows; the whole manual is thousands of pieces.`
- [x] In `ManualModeOverlayComponent.h`, add a private helper after `editorComponentAt()`:
  ```cpp
  /** Repaints the outlines carrying `anchor`, grown by the hover stroke, and nothing else. */
  void repaintOutlinesFor(const juce::String& anchor);
  ```
  implemented as a loop over `outlines` calling `repaint(outline.area.expanded(juce::roundToInt(std::ceil(config.getOverlayHoverOutlineWidth())) + 1))` for each match, `config` being `manualConfig()`.
- [x] In `mouseMove()`, the changed-anchor branch becomes `const auto previous = hoveredAnchor; hoveredAnchor = anchor; repaintOutlinesFor(previous); repaintOutlinesFor(hoveredAnchor);`, and in `mouseExit()` it becomes `const auto previous = hoveredAnchor; hoveredAnchor.clear(); repaintOutlinesFor(previous);`.
- [x] Add a lesson: `python scripts/manage_lessons.py --action add --tags manual,performance --files src/Manual/ManualDocumentComponent.cpp --desc "A component laid out in its constructor runs at width 0 first; text wrapped to one pixel lays out one word per line, so skip layout until it has a width."`
- [x] Update the mirrored docs of `ManualDocumentComponent` and `ManualModeOverlayComponent` (one sentence each: why it culls, why hover repaints only two outlines).
- [x] Commit: `perf(manual): the viewer and manual mode stop repainting what they do not show`.

## 2. Detach moves into the floating window's title bar

The viewer draws its own 26px strip with a text Detach button under the floating window's 22px title bar; the title bar already places owner components through `HeaderComponent::setAccessories()`, which `FloatingWindowComponent` keeps protected behind `getHeader()`.

- [x] Add to `FloatingWindowComponent.h`, public, after `getConstrainer()`:
  ```cpp
  /** Places `components` in the title bar left of close, each `width` wide; they must outlive this window, whose destructor releases them first. */
  void setTitleBarAccessories(const std::vector<juce::Component*>& components, int width);
  ```
  implemented as `if (auto* strip = getHeader()) strip->setAccessories(components, width);`.
- [x] First line of `~FloatingWindowComponent()`'s body: `if (auto* strip = getHeader()) strip->setAccessories({}, 0);` with the comment `// Accessories usually belong to the content, which is destroyed after this body runs.`
- [x] In `ManualViewerComponent.h`:
  - class comment becomes `The full manual: a contents sidebar beside the document scrolled to a requested anchor, with a strip carrying Attach only when detached into an OS window.`
  - `setDetached()` comment becomes `/** Shows the strip with "Attach" when detached; otherwise labels the button "Detach" for a host to place in its own title bar. */`
  - add, public: `/** The Detach/Attach button, so a floating host can put it in its title bar. */ [[nodiscard]] ButtonTextComponent& getDetachButton() noexcept { return *detachButton; }`
  - add the private member `bool detached = false;` and helper `/** The strip's height: the config's when detached, 0 otherwise. */ [[nodiscard]] int stripHeight() const;`
- [x] In `ManualViewerComponent.cpp`:
  - the constructor adds `ManualAnchor::markChrome(*detachButton);` because the button leaves this component when hosted in a title bar;
  - `setDetached()` sets `detached`, the label, then calls `resized()` and `repaint()`;
  - `paint()` and `resized()` use `stripHeight()` in place of `config.getViewerHeaderHeight()`, and `resized()` only sets the detach button's bounds when `detached`.
- [x] In `ManualViewerController::openInFloatingLayer()`:
  ```cpp
  auto content = buildContent(false);
  auto& detachButton = content->getDetachButton();

  floatingWindowId = floatingLayer.open(std::move(content), viewerTitle, nullptr, [this]
  {
      floatingWindowId = FloatingLayerComponent::invalidWindowId;
  });

  if (auto* window = floatingLayer.getWindow(floatingWindowId))
      window->setTitleBarAccessories({ &detachButton },
                                     ConfigFactory::getInstance().getManualConfig(ConfigKeys::Manual).getViewerDetachButtonWidth());
  ```
- [x] In `ConfigFactory.cpp`, `ManualViewerDetachButton` takes the floating title bar's button style, `ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text, FontManager::Small, 12, 2.0f, 4.0f)`, and the `Manual` config's `viewerDetachButtonWidth` argument changes from `80` to `64`.
- [x] Update the mirrored docs of `FloatingWindowComponent`, `ManualViewerComponent` and `ManualViewerController` (one sentence each: Detach sits in the title bar because the developer wanted it in the header, and the OS window keeps a strip because its native title bar takes no custom buttons).
- [x] Commit: `feat(manual): Detach sits in the floating window's title bar`.

## 3. A right-click in manual mode only closes the tooltip

Today `ManualModeOverlayComponent::mouseDown()` shows an entry for either button and `AddictiveAudioProcessorEditor::mouseDown()` shows chrome's entry on a right-click.

- [x] In `ManualModeOverlayComponent::mouseDown()`, first:
  ```cpp
  // A right-click never opens an entry; it only closes the one showing.
  if (e.mods.isPopupMenu())
  {
      controller.closeTooltip();
      return;
  }
  ```
  and its header comment becomes `/** A left press shows the entry for the component beneath it; a right press only closes the tooltip. */`.
- [x] In `AddictiveAudioProcessorEditor::mouseDown()`, the manual branch keeps its condition but its body becomes `manualMode->closeTooltip(); return;`, with the comment `// In manual mode a right-click on chrome only closes the tooltip, as it does everywhere else.`
- [x] In `PluginEditor.h`, the `mouseDown()` comment's last sentence becomes `While manual mode is armed, a right-click on chrome closes the open tooltip and goes no further.`
- [x] In `res/manual/header.md`, the Manual Mode entry's Expert band drops `, and right-clicking it shows this entry`.
- [x] Update the mirrored docs of `ManualModeOverlayComponent` and `PluginEditor` (one sentence: the developer wanted right-click to only close, so chrome's own entries are reached by Alt+Enter).
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverageTests`; it must pass.
- [x] Commit: `fix(manual): a right-click in manual mode only closes the tooltip`.
- [x] Tick this plan's boxes, set Status to finished, and set `2026-10-05_round-15-expert-content.md`'s Status to active, in the same commit.

Not testable (rendering and mouse routing, rule 2).
