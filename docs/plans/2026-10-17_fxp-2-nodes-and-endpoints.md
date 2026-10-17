# Effects Polish 2 — Nodes and Endpoints

Moves the nodes outside the faces in two greys with an accent hover, and shrinks Audio In and Audio Out to their title.

## Status

- **Finished 2026-10-17;** fxp-3-visualizers is now active.
- Order: fxp-1-canvas-fixes → **fxp-2-nodes-and-endpoints** → fxp-3-visualizers → fxp-4-editor-windows → fxp-5-standard-header → fxp-6-window-detach → fxp-7-modulation-display.
- Last completed: chapter 4.
- Next: none; unit tests pass except `UserSettingsManager`'s standalone-qwerty default, and the screenshot pass ran the EffectsCanvas key only.
- Drift: the canvas's node press had to move out of the face-body branch, added to chapter 1.

## Settled decisions

- Nodes sit outside the face, `nodeGap` (3 px) between the face edge and the circle (TODO 2026-10-17).
- Inputs draw in `Foreground_2` and outputs in `Text_alt`, two greys, and the hovered node draws in the accent `Color_1` (TODO 2026-10-17).
- The connected-node colour is dropped, since the developer asked for exactly two greys plus hover.
- The keyboard's armed and highlighted rings keep the accent colour.
- Audio In and Audio Out are their header's title block alone: the header's height, and as wide as the title plus its divider (TODO 2026-10-17).
- An endpoint's width is measured from its title, not authored, because it is a consequence of the font.
- An endpoint's node sits at its vertical centre; every other face keeps its nodes spaced over the body.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Canvas/EffectFaceConfig.h` | Node colour keys and `nodeGap`. |
| `src/Effects/Canvas/EffectFaceComponent.h` / `.cpp` | Node geometry outside, painting moved out, endpoint size. |
| `src/Effects/Canvas/CableLayerComponent.h` / `.cpp` | Paints nodes and keyboard rings. |
| `src/Effects/Canvas/EffectsCanvasComponent.h` / `.cpp` | Hover tracking, per-face sizes. |
| `src/Graphics/Components/General/HeaderComponent.h` / `.cpp` | `getTitleBlockWidth()`, bars skipped when there is no room. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Node colour keys. |
| `res/manual/effects.md` | Audio In / Audio Out text. |
| `docs/human-documentation/src/...` | Chapter 4. |

---

## Chapter 1 — Node colours and geometry

The nodes were inset inside the face, where they crowded the knobs and read as part of the body.

Not testable: positions and colours are verified by eye.

### Declaration — `EffectFaceConfig`, replacing `nodeKey` and `nodeConnectedKey`

```cpp
ConfigKeys::StateColorType nodeInputKey;    // getter getNodeInputKey();  "An input node at rest."
ConfigKeys::StateColorType nodeOutputKey;   // getter getNodeOutputKey(); "An output node at rest."
ConfigKeys::StateColorType nodeHoverKey;    // getter getNodeHoverKey();  "The node under the pointer, and the keyboard's rings."
```

### Declaration — `EffectFaceConfig`, added after `nodeRadius`

```cpp
int nodeGap;   // getter getNodeGap(); "Pixels between a face's edge and its node circles, at 100 % zoom."
```

- [x] Constructor order becomes `panelKey, knobKey, knobLabelKey, bypassKey, nodeInputKey, nodeOutputKey, nodeHoverKey, selectionKey, visualizerBackgroundKey, visualizerTraceKey, visualizerGridKey, visualizerTextKey, faceWidth, faceHeight, visualizerHeight, knobLabelHeight, nodeRadius, nodeGap, bypassWidth, selectionWidth`; update getters, `describeFields()` and members to match.
- [x] `ConfigKeys`: replace `EffectFace_Node` and `EffectFace_NodeConnected` with `EffectFace_NodeInput` (`Foreground_2`), `EffectFace_NodeOutput` (`Text_alt`) and `EffectFace_NodeHover` (`Color_1`), and pass them plus `nodeGap` `3` in the `EffectFace` entry.
- [x] `EffectFaceComponent::getNodeCentre()`: x is `getWidth() + gap + radius` for an output and `-(gap + radius)` for an input; y is `getHeight() / 2` for an endpoint and the existing body spacing otherwise. Its doc: "outside the face's edges, `nodeGap` clear of them".
- [x] `EffectsCanvasComponent::mouseDown()` starts a cable drag on any non-popup press over a node, not only one on a face's body, since nodes now sit outside the faces.
- [x] Commit.

## Chapter 2 — The cable layer paints the nodes

A face cannot paint outside its own bounds, so the layer behind every face paints the nodes and the keyboard's rings.

Not testable: painting is verified by eye.

### Declaration — `EffectsCanvasComponent` (public), added

```cpp
/** The node under the pointer, or under a cable being dragged; nullopt when none. */
[[nodiscard]] const std::optional<EffectFaceComponent::NodeHit>& getHoveredNode() const noexcept { return hoveredNode; }
```

### Declaration — `CableLayerComponent` (private), added

```cpp
/** Every occupied face's nodes, then the keyboard's armed and highlighted rings, over the cables. */
void paintNodes(juce::Graphics& g) const;
```

- [x] Move the node loop and the two keyboard rings from `EffectFaceComponent::paintOverChildren()` into `paintNodes()`, transforming each centre by its face's transform and scaling the radius and ring by `canvas.getZoom()`.
- [x] `paintNodes()` colours a node `getNodeHoverKey()` when it equals `canvas.getHoveredNode()`, else `getNodeOutputKey()` or `getNodeInputKey()`; both rings use `getNodeHoverKey()`.
- [x] `paint()` calls `paintNodes()` after the cables and the pending cable, before the marquee.
- [x] `EffectFaceComponent::paintOverChildren()` keeps only the selection outline; delete the endpoint body text there.
- [x] Canvas: `mouseMove()` repaints the cable layer when `hoveredNode` changes; `mouseDrag()` in `Drag::Cable` sets `hoveredNode` to `nodeAtScreen(point)` and repaints; `mouseUp()` and the timer's reset path repaint too.
- [x] `keyboardChanged()` also repaints the cable layer.
- [x] Commit.

## Chapter 3 — Audio In and Audio Out shrink to their title

The endpoints carried a full face with nothing in it but a line of text.

Not testable: sizes are verified by eye.

### Declaration — `HeaderComponent` (public), added

```cpp
/** The width from the left edge through the divider after the title, at the title's current text and font. */
[[nodiscard]] int getTitleBlockWidth() const;
```

### Declaration — `HeaderComponent` (private), added

```cpp
/** The title font paint() draws with, from the config's italic flag and height ratio. */
[[nodiscard]] juce::Font titleFont() const;

/** The title paint() draws: the override, else the config's name. */
[[nodiscard]] juce::String titleText() const;
```

### Declaration — `EffectFaceComponent` (public), added

```cpp
/** This face's size at 100 % zoom: the config's face size, or the header's title block for Audio In and Audio Out. */
[[nodiscard]] juce::Point<int> getFaceSize() const;
```

- [x] Factor `titleFont()` and `titleText()` out of `HeaderComponent::paint()`; `getTitleBlockWidth()` returns `textWidth + textOffset + 5 + 1`, the divider's x plus its right half.
- [x] `HeaderComponent::paint()` skips `drawHeaderBars()` and `drawHeaderBarsFloating()` when the bar width is 1 px or less.
- [x] `getFaceSize()`: for an endpoint `{ header->getTitleBlockWidth(), header->getHeaderHeight() }`, else `{ config.getFaceWidth(), config.getFaceHeight() }`.
- [x] Canvas: `applyTransforms()`, `zoomToFit()` and `revealFace()` read `face->getFaceSize()` instead of the config's face size; `showAddMenu()` keeps the config size, since only effects are added.
- [x] Commit.

## Chapter 4 — Manual, docs and verification

- [x] `res/manual/effects.md`: the Audio In and Audio Out sections describe a title-only block with one node, and the Effect Face section says nodes sit just outside the face, inputs darker than outputs, lighting up under the pointer.
- [x] Append one sentence per decision above to the mirrored docs of `EffectFaceComponent`, `CableLayerComponent` and `HeaderComponent` under `docs/human-documentation/src/`, without reading them.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes.
- [x] `python scripts/run_screenshot_tests.py` once; approve `EffectsCanvas` if only the nodes and endpoints changed.
- [x] Commit, tick, and set Status to finished with fxp-3 active.
