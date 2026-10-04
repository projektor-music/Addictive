# NavigationHost

## Why it exists (2026-10-04)

A popup raised inside the editor finds the editor through this interface, asks whether keyboard navigation mode is on, and is added behind the ring, because a host window or plugin wrapper above the editor never passes keys down to it.
