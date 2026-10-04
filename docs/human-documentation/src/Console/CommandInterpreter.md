# CommandInterpreter

Source: [`CommandInterpreter.h`](src/Console/CommandInterpreter.h) · [`CommandInterpreter.cpp`](src/Console/CommandInterpreter.cpp)

## Why it has no UI

The interpreter turns a typed line into an action and log lines and owns no component, so every command is testable headless; the console window only feeds it lines and shows the log.

## Why writes broadcast

A config write or skin load changes process-global state, so its line goes to every instance's log rather than only the one that typed it.

## `config.list` stops at keys (2026-10-04)

`config.list <Family>` and `config.list <Family>.<partial>` print matching key names on one comma-separated line, a deeper path is a warning naming `config.get`, and the old 200-path limit is gone with the per-field listing.
`config.get <Family>.<Key>` stays the command that prints a key's fields, by the developer's call, so `config.list` never duplicates it.
