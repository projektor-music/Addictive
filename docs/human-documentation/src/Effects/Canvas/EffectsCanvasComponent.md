# EffectsCanvasComponent

## Related docs

- [`EffectFaceComponent`](docs/human-documentation/src/Effects/Canvas/EffectFaceComponent.md)
- [`CableLayerComponent`](docs/human-documentation/src/Effects/Canvas/CableLayerComponent.md)
- [`NodePopupComponent`](docs/human-documentation/src/Effects/Canvas/NodePopupComponent.md)
- [`EffectsPatch`](docs/human-documentation/src/Effects/Patch/EffectsPatch.md)

## Role

The Effects tab's free-routing canvas.

## Design reasoning

- Faces are placed by transform, so pan and zoom move every face without a layout pass.
- Multi-select is Ctrl+click and Alt-drag marquee, and Delete removes the selection (developer's decision, 2026-10-16).
- Copy, paste, grid snap, auto-tidy and zoom-to-fit on load are not built (developer's decision, 2026-10-16).
- Every pan, zoom and move writes the patch, so the view and positions are saved with it.
- The node popup is a child of the canvas rather than of a face, so it is never scaled.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `canvasToScreen()`, `screenToCanvas()`, `zoomToFit()`, `resetZoom()`, `openWindow()`: the view and windows.
- `getSelection()`, `setSelection()`, `faceFor()`, `getZoom()`, `getMarquee()`, `getToastText()`, `getToastPoint()`, `getToastAlpha()`: what the cable layer and callers read.
- Private: the drag state machine, face sync, the add menu, toasts and the node popup's hover timer.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/EffectsCanvasComponent.h`](src/Effects/Canvas/EffectsCanvasComponent.h)
- [`src/Effects/Canvas/EffectsCanvasComponent.cpp`](src/Effects/Canvas/EffectsCanvasComponent.cpp)
- [`src/Effects/Canvas/EffectsCanvasConfig.h`](src/Effects/Canvas/EffectsCanvasConfig.h)

A node opens its popup only when it carries a cable, since an empty popup said nothing the node itself did not.

Alt+left-click on a cable deletes it, highlighting the target while Alt is held, because conventions give Alt the alternative action.

Fit is the only view button, in the amp envelope's Fit style, and the 100% button is gone.

- 2026-10-23: `openWindow()` wraps the editor in an `EffectWindowContentComponent`, so every effect window carries its instance's preset browser.

The hover-close skips a pinned node popup, because the developer wanted a gain drag that leaves the popup to keep it open and only a click outside to close it.
