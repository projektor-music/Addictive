# ModMatrixAnalyzerComponent

## Design reasoning

- Reads the same published value as the on-control arc, the developer's choice over per-voice ticks or a min–max band.
- Maximum at the top, so modulation reads as up and down (§4.4).

## Source files

**Documents this file:**
- [`src/Modulation/Matrix/ModMatrixAnalyzerComponent.h`](src/Modulation/Matrix/ModMatrixAnalyzerComponent.h)
- [`src/Modulation/Matrix/ModMatrixAnalyzerComponent.cpp`](src/Modulation/Matrix/ModMatrixAnalyzerComponent.cpp)

**The highlight is a source, not a value (2026-10-29).** `setHighlightSource()` takes a function the analyzer re-reads on every tick, because a range handed over once on hover-enter went stale when polarity or depth changed while hovering.
