# ModMatrixComponent

## Design reasoning

- Strips are grouped by their earliest modulator in bar order, the developer's choice over signal-chain order.
- One sideways-scrolling row of full-height strips, chosen over wrapping and fit-to-width so each analyzer stays tall.

## Source files

**Documents this file:**
- [`src/Modulation/Matrix/ModMatrixComponent.h`](src/Modulation/Matrix/ModMatrixComponent.h)
- [`src/Modulation/Matrix/ModMatrixComponent.cpp`](src/Modulation/Matrix/ModMatrixComponent.cpp)

**Live cables and the empty placeholder (2026-10-29).** The tab takes the patch's live cables through its constructor, so even the first cards built name a cable target correctly, and the add-parameter menu ignores the inert "Nothing to Modulate Yet" entry.
