# CommandInterpreter

Source: [`CommandInterpreter.h`](src/Console/CommandInterpreter.h) · [`CommandInterpreter.cpp`](src/Console/CommandInterpreter.cpp)

## Why it has no UI

The interpreter turns a typed line into an action and log lines and owns no component, so every command is testable headless; the console window only feeds it lines and shows the log.

## Why writes broadcast

A config write or skin load changes process-global state, so its line goes to every instance's log rather than only the one that typed it.
