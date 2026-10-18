# ConsoleController

Source: [`ConsoleController.h`](src/Console/ConsoleController.h) · [`ConsoleController.cpp`](src/Console/ConsoleController.cpp)

## Why the console opens in its own OS window by default

The developer settled that the console opens in an OS window, with a button to swap it into an in-editor floating window.

## Why a close from inside the console is deferred

The close and swap buttons belong to the component being destroyed, so acting on them synchronously would destroy a button while its click is still on the stack.

## Why closing the editor does not record the console as closed

The next editor reopens whatever was open when the last one went away, so only a close the user made is remembered.

Since 2026-10-18 the console detaches through the layer's window menu, and the controller remembers the host through the layer's detached-changed callback instead of swapping hosts itself.
