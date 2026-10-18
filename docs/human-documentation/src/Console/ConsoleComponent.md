# ConsoleComponent

Source: [`ConsoleComponent.h`](src/Console/ConsoleComponent.h) · [`ConsoleComponent.cpp`](src/Console/ConsoleComponent.cpp)

## Why it polls the log

The log is fed from any thread and owned by the processor, so the console checks the log's sequence on a timer rather than being called from wherever a line was added.

## Why the level filter never drops lines

The filter only decides what is shown, so lowering it brings back lines that were captured while it was higher.

## Why the log is mirrored incrementally

Rebuilding the terminal on every new line would drop the user's selection and scroll position, so only new and trimmed entries change it.

## Why completion opens above the field

The field sits at the console's bottom edge, so a list hanging below it would have no room.

## Completion list keyboard and caret (2026-10-04)

While the completion list shows, Up and Down move its highlight instead of browsing the history, and Enter on a highlighted row chooses it as a click would; Enter with no highlight still runs the line.
The command field no longer selects all its text on gaining focus, so a clicked candidate leaves the caret at the end of the line.

## Keyboard navigation (2026-10-04)

- The menu and send buttons carry Title Case titles, since they show only icons.

Since 2026-10-18 the menu's Detach entry is gone, because the window menu on every floating window replaces it.
