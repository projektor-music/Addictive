# PluginEntry.cpp

## Related docs
- What it constructs: [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md).
- The test binary that shares its compiled core: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md).

## Role
The plugin's actual entry point: the one factory function every JUCE plugin format calls to create an instance.

## Design reasoning

**This is the seam between JUCE's plugin wrappers and this project's code**, and it is deliberately the
smallest possible one. `createPluginFilter()` is what each format wrapper — VST3, Standalone — calls to
obtain the processor. Everything above it is JUCE's; everything below is this plugin's.

**It is a separate file rather than a few lines at the bottom of [`PluginProcessor.cpp`](docs/human-documentation/src/PluginProcessor.md)**, which is the more
common JUCE arrangement. It was split out by `8296f45`, the commit that added the
[`Addictive_Tests`](docs/human-documentation/src/Tests/_module.md) target, as part of making `Addictive` a
shared core that both the plugin formats and the headless test binary link against.

**The split is a requirement, not a preference** (confirmed by the developer, 2026-08-19). It was made
because the test binary would not link otherwise — not to keep the processor file tidy, and not to avoid
carrying a harmless dead symbol. **Merging this function back into `PluginProcessor.cpp` reintroduces that
failure.** The mechanism below explains *how* the separation avoids it; this is the part that says *why it
has to*, and it is the reason the file's `/** */` block opens with "DO NOT move this back".

**The mechanism is translation-unit granularity, not a build-system exclusion** — worth stating precisely,
because `CMakeLists.txt` contains no filter naming this file. `src/*.cpp` is globbed wholesale into
`Addictive` (only `/src/Tests/` is filtered out, and that runs the other direction — keeping test code out
of the shipping plugin). `Addictive_Tests` then links `Addictive` as a static library, and a linker pulls in
only those object files that resolve a symbol something actually references. Nothing in the test binary
calls `createPluginFilter()`, so `PluginEntry.cpp`'s object is never pulled in. Had the function sat at the
bottom of `PluginProcessor.cpp` — a translation unit the tests *do* reference — it would have come along
with it.

> **So its size is the point.** Anything added to this file becomes code that rides into the test binary
> only if something references it, and the file's whole value is that nothing does. Keeping it to one
> function is what keeps that property true.

**No state, no configuration, no logging.** A bare `new` of the processor, returned to a caller that takes
ownership. JUCE's wrappers manage the lifetime.

## History & evolution

**It was created by the entry-point split** (`8296f45`), part of the build-system prerequisite for the
testing system (`docs_old/plans/2026-07-04_testing-system.md` §10). Before that, `Addictive` was built
directly as the plugin rather than as a shared core, and the entry point lived with the processor. Reusing
the same compiled core for a console-app test target is what prompted the separation.

**The plan had called for a separate `AddictiveCore` library target, and that did not survive contact with
JUCE.** `juce_generate_juce_header()` only works on targets created by `juce_add_plugin`,
`juce_add_console_app` or `juce_add_gui_app` — a plain `add_library` can never satisfy it. So
`Addictive_Tests` links the existing `Addictive` target directly, and `Addictive`'s module linkage was
flipped `PRIVATE` → `PUBLIC` so the test target inherits the module list for its own header generation.

**It has not changed since** — and by design should not. A file whose whole purpose is to be a single
excludable symbol has no reason to grow.

## Open questions / friction with Plugin-vision

- **Section separability will multiply it.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §17 (SEP4)
  plans several plugin targets — generate, mix, effects — carved from one shared core via a compile-time
  section manifest. Each derived plugin needs its **own** entry point returning its own processor type, so
  this file becomes the template for a small family rather than a one-off. Worth knowing before anyone
  "simplifies" it back into `PluginProcessor.cpp`.
- ~~**The file carries no comment explaining why it is separate.**~~ **Closed 2026-07-26.** It now carries a
  `/** */` block on `createPluginFilter()` stating all three durable reasons: the linker-granularity mechanism
  (not a build-system exclusion), why the file must stay one function long, and that it is the template for
  the future per-section entry points. It opens with "DO NOT move this back into `PluginProcessor.cpp`",
  since preventing that specific tidy-up is the comment's whole purpose.
- ~~**Still unverified: whether the split was *necessary* or merely tidy.**~~ **Answered 2026-08-19 by the
  developer: necessary.** The test binary really did fail to link; it would not merely have carried a dead
  symbol. `8296f45`'s message frames the split as enabling core reuse rather than as fixing a break, which
  is why this sat open — the commit is not evidence either way, and the answer came from the person who hit
  it. The specific linker error was not recorded at the time and is not reconstructed here; what is durable
  is that **undoing the split reintroduces a link failure**, which is now stated in Design reasoning above
  and in the function's own `/** */` block.

## Reference

- `juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()` — returns `new AddictiveAudioProcessor()`.
  The only symbol in the file; ownership passes to the JUCE format wrapper that calls it.

## Source files

**Documents this file:**
- [`src/PluginEntry.cpp`](src/PluginEntry.cpp) *(no header — six lines, one function)*

**Related — source for files this doc refers to:**
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
