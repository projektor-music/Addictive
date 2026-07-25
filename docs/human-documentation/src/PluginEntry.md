# PluginEntry.cpp

## Related docs
- What it constructs: [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md).
- Build definition that makes it the entry point: `CMakeLists.txt`.

## Role
The plugin's actual entry point: the one factory function every JUCE plugin format calls to create an instance.

## Design reasoning

**This is the seam between JUCE's plugin wrappers and this project's code**, and it is deliberately the
smallest possible one. `createPluginFilter()` is what each format wrapper — VST3, Standalone — calls to
obtain the processor. Everything above it is JUCE's; everything below is this plugin's.

**It is a separate file rather than a few lines at the bottom of [`PluginProcessor.cpp`](docs/human-documentation/src/PluginProcessor.md)**, which is the more
common JUCE arrangement. The reason is the shared-core build split: `Addictive` is compiled once as a
library that several targets link against — the plugin formats *and*
[`Addictive_Tests`](docs/human-documentation/src/Tests/_module.md). The test binary needs every class in `src/` but must **not** define a
plugin entry point, since it has its own `main()`. Keeping `createPluginFilter()` in a file of its own lets
the build include it for the plugin targets and exclude it for the test target, with no preprocessor
conditionals inside a real source file.

> **So its size is the point.** It exists to be excludable. Anything added here would be code the test binary
> cannot see, which is exactly the property that made the testing system's one-shared-core build possible.

**No state, no configuration, no logging.** A bare `new` of the processor, returned to a caller that takes
ownership. JUCE's wrappers manage the lifetime.

## History & evolution

**It was created by the entry-point split**, part of the build-system prerequisite for the testing system
(`docs_old/plans/2026-07-04_testing-system.md` §10). Before that, `Addictive` was built directly as the
plugin rather than as a shared core, and the entry point lived with the processor. Reusing the same compiled
core for a console-app test target is what forced the separation.

**It has not changed since** — and by design should not. A file whose whole purpose is to be a single
excludable symbol has no reason to grow.

## Open questions / friction with Plugin-vision

- **Section separability will multiply it.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §17 (SEP4)
  plans several plugin targets — generate, mix, effects — carved from one shared core via a compile-time
  section manifest. Each derived plugin needs its **own** entry point returning its own processor type, so
  this file becomes the template for a small family rather than a one-off. Worth knowing before anyone
  "simplifies" it back into `PluginProcessor.cpp`.
- **The file carries no comment explaining why it is separate**, which makes it look like an arbitrary split
  and therefore a candidate for exactly that mistaken tidy-up. A one-line comment would prevent it — a
  Chapter 3 (code comments) candidate.

## Reference

- `juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()` — returns `new AddictiveAudioProcessor()`.
  The only symbol in the file; ownership passes to the JUCE format wrapper that calls it.

## Source files

**Documents this file:**
- [`src/PluginEntry.cpp`](src/PluginEntry.cpp) *(no header — six lines, one function)*

**Related — source for files this doc refers to:**
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
