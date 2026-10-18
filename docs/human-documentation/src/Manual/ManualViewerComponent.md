# ManualViewerComponent

Source: [`ManualViewerComponent.h`](src/Manual/ManualViewerComponent.h), [`ManualViewerComponent.cpp`](src/Manual/ManualViewerComponent.cpp)

## Why there is no level selector here

The expertise level is chosen once from the global menu's Manual Level folder, so the viewer carries no second selector.

## Scope (2026-10-05)

- A viewer shows only its scope's files, and a link out of the scope widens it to the whole manual rather than doing nothing.

## Detach in the title bar (2026-10-05)

- Detach sits in the floating title bar because the developer wanted it in the header, and the OS window keeps a strip because its native title bar takes no custom buttons.

Since 2026-10-18 the title-bar Detach button and the detached strip are gone, because the window menu on every floating window replaces them.
