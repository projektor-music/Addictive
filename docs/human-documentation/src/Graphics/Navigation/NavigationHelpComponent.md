# NavigationHelpComponent

The key scheme as a table, built 2026-10-04.

## Design

- The developer chose a "Keyboard Navigation" entry in the preset browser's menu that opens a floating window listing the keys.
- The window is a singleton: a second open brings the existing one to the front.
- The entry appears only on a browser whose owner wired it, which is the editor's own bar, matching "Console".
