# KeyboardInput

Source: [`KeyboardInput.h`](src/Keyboard/KeyboardInput.h) · [`KeyboardInput.cpp`](src/Keyboard/KeyboardInput.cpp)

## Why a collector and a keyboard state

The collector carries the strip's own messages including aftertouch, which `MidiKeyboardState` cannot queue, and the state tracks every source so the keys can light for host notes too.
