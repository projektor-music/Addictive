# ConsoleComponent

Source: [`ConsoleComponent.h`](src/Console/ConsoleComponent.h) · [`ConsoleComponent.cpp`](src/Console/ConsoleComponent.cpp)

## Why it polls the log

The log is fed from any thread and owned by the processor, so the console checks the log's sequence on a timer rather than being called from wherever a line was added.

## Why the level filter never drops lines

The filter only decides what is shown, so lowering it brings back lines that were captured while it was higher.
