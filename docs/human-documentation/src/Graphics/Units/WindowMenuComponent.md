# WindowMenuComponent

Source: [WindowMenuComponent.h](src/Graphics/Units/WindowMenuComponent.h)

A menu button opening a one-level list of window actions: Detach on a floating window's title bar, Attach on a detached window's strip.

- A menu rather than a lone Detach button, because it matches the menus the component headers already use (2026-10-17 question round).
- It replaces the manual viewer's title-bar Detach button and the console menu's Detach entry, since both windows now get the shared menu (2026-10-17 question round).
- A chosen entry is reported after the list hides, because Detach and Attach destroy the window that hosts this menu.
