# ManualViewerController

Source: [`ManualViewerController.h`](src/Manual/ManualViewerController.h), [`ManualViewerController.cpp`](src/Manual/ManualViewerController.cpp)

## Why it mirrors the console's controller

The full manual opens in a floating window with the console's Detach/Attach into an OS window, so it reuses the console controller's host-swapping shape.

## Scope (2026-10-05)

- `open()` takes a scope and a swap keeps it, so a segment's manual shows only that segment while the global menu and a tooltip open the whole manual.

## Detach in the title bar (2026-10-05)

- Detach sits in the floating title bar because the developer wanted it in the header, and the OS window keeps a strip because its native title bar takes no custom buttons.

Since 2026-10-18 the viewer detaches through the layer's window menu, and the controller remembers the host through the layer's detached-changed callback instead of swapping hosts itself.
