# OsWindowComponent

Source: [`OsWindowComponent.h`](src/Graphics/Components/Window/OsWindowComponent.h) · [`OsWindowComponent.cpp`](src/Graphics/Components/Window/OsWindowComponent.cpp)

## Why the close button only requests a close

The owner decides what closing means and when destroying the window is safe, the same rule a floating window follows.

## Why it is not always on top

The host application must be able to cover it, since the console is a tool the user returns to rather than a dialog demanding an answer.

Since 2026-10-18 it hosts content under a strip carrying the window menu with Attach, and the floating layer builds it, because every floating window detaches through one shared menu.

- 2026-10-23: the detached strip hosts the content's title-bar accessory too, so an effect window's browser follows it out and back.

## One menu per effect window (2026-10-24)

- 2026-10-24: Attach is offered to the content's accessory first and the strip drops its own menu when it is adopted, because the developer wanted an effect window to show one menu rather than two.
