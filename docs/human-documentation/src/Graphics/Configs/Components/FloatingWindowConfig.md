# FloatingWindowConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/FloatingLayerComponent.md`](docs/human-documentation/src/Graphics/Components/General/FloatingLayerComponent.md) — the layer that places windows by these numbers
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key + factory pattern
- [`docs/conventions.md`](docs/conventions.md) — config-vs-state, and the fixed-size rules

## Role
Layout data shared by every floating window: how big one opens, how small it may get, how far each
cascades from the last, and how much of its top must stay reachable.

## Design reasoning

**One config for the whole system, not one per kind of window.** Every floating window is the same
object hosting different content, so a second config would only be a second place for the same
numbers. `ConfigKeys::FloatingWindowType` has one entry and is expected to keep having one.

**`minVisibleTopHeight` is a reachability margin, not the header's height.** It says how much of a
window's top edge has to remain inside the editor after a drag, so the part you grab to move it can
always be grabbed again. Deliberately its own number rather than derived from the window's header
config: the two happen to be similar and mean different things, and tying them would make a restyle
of the header silently change how far a window may be dragged off-screen.

**No value here scales with the global step.** A floating window is a free-floating surface rather
than part of the laid-out interface, so it keeps its size when the editor grows. That is the
opposite of what almost every other config does, which is why it is stated.

**The panel key carries the styling**, so this config holds only what is specific to *floating*: the
border, background, header and padding all come from the `PanelConfig` that key resolves, exactly as
they do for a docked panel.

## History & evolution

**Created 2026-09-05**, alongside the overlay layer. It has no prior form.

**It was written in the layer's chapter rather than the window's**, which is where the plan put it,
because the layer needs the default size and the cascade step to place a window before the window
type exists.

## Open questions / friction with Plugin-vision

- **Every value is an untuned feel value.** 520×300 is roughly 1 px per harmonic across a 512-point
  axis — against the 0.36 px a compact slot gives, which is the whole reason the floating system
  exists — but nothing has been drawn in one yet. The minimum is half that on each axis; the cascade
  step of 28 clears a 22 px title bar so a stacked window's bar is never hidden by the one above it.
- **`resizeGripSize` has no consumer yet**, since the resize grip is built with the window itself.

## Reference

- `FloatingWindowConfig(panelKey, defaultWidth, defaultHeight, minWidth, minHeight, cascadeStep,
  resizeGripSize, minVisibleTopHeight)` — every field; none optional.
- `getPanelKey()` — the PanelConfig a window is drawn as; its header is the title bar.
- `getDefaultWidth()`, `getDefaultHeight()` — the size a window opens at.
- `getMinWidth()`, `getMinHeight()` — the smallest a resize may reach.
- `getCascadeStep()` — pixels each new window is offset from the last, on both axes.
- `getResizeGripSize()` — the side of the bottom-right resize grip.
- `getMinVisibleTopHeight()` — how much of a window's top must stay inside the editor.
- `operator==` — field-by-field, so a whole config compares in one expression.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/FloatingWindowConfig.h`](src/Graphics/Configs/Components/FloatingWindowConfig.h) *(header-only class; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/General/FloatingLayerComponent.cpp`](src/Graphics/Components/General/FloatingLayerComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
