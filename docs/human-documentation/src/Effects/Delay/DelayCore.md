# DelayCore

## Related docs

- [`DelayEffect`](docs/human-documentation/src/Effects/Delay/DelayEffect.md)
- [`DelayVisualizerComponent`](docs/human-documentation/src/Effects/Delay/DelayVisualizerComponent.md)

## Role

The delay's DSP, free of any processor.

## Design reasoning

- One Delay carries four time modes rather than a timed and a sample delay, because it is one engine and Frequency turns it into a tuned resonator (2026-10-16 grilling).
- Wide is Stereo with the right echo's polarity inverted, after EchoBoy Jr, and Tape stays post-V1 (2026-10-16 grilling).
- Low Cut, High Cut and Drive sit inside the feedback loop, so each repeat is shaped again (2026-10-16 grilling).
- The time glides through a 50 ms one-pole, so a time change bends pitch rather than clicking.
- It lives outside the processor so its timing is testable without a graph.

## History & evolution

- Created 2026-10-17 by the effects set's Delay plan.

## Reference

- `Settings`, `prepare()`, `reset()`, `process()`, `repeatLevels()`, `repeatTimes()`.
- Private: `feedbackPath()`, the two lines, the diffusers, the loop filters, the glide, wow and duck state.

## Source files

**Documents this file:**
- [`src/Effects/Delay/DelayCore.h`](src/Effects/Delay/DelayCore.h)
- [`src/Effects/Delay/DelayCore.cpp`](src/Effects/Delay/DelayCore.cpp)

`repeatSmearSeconds()` gives the Visualizer each Diffuse repeat's smear: diffusion times the repeat number times the four diffusers' summed delays.
