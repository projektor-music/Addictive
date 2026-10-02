# CommandHistory

Source: [`CommandHistory.h`](src/Console/CommandHistory.h) · [`CommandHistory.cpp`](src/Console/CommandHistory.cpp)

## Why the lines live in the processor

The history only browses a list the processor owns, because an editor and its console are rebuilt whenever the window reopens, and the run lines must outlive that.
