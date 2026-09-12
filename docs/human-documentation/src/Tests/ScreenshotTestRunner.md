# ScreenshotTestRunner

## Related docs
- Module doc: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md) — the four systems, and why screenshot tests are the least TDD-amenable of them.
- Dispatched from: [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md). Sibling regression system: [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md).
- The three surviving entries: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md), [`docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md), [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §14 "Command System" — the unbuilt system that hover/select coverage waits on.

## Role
Renders three top-level screens off-screen, pixel-diffs each render against a stored baseline PNG, and reports pass/fail/new per key.

## Design reasoning

**Three keys, one per top-level screen (settled 2026-09-12).** The suite was 74 entries, one per config
key plus posed variants, and it was cut to `HarmonicEditor`, `EffectsStripComponent` and
`OvertoneComponent`. **What a per-widget baseline asserts is what the eye verifies anyway** — a button's
own `paint()`, a label's own inset — and the developer looks at every one of those while working. What no
amount of looking catches is a composition drifting: two panels overlapping by 26px with every block inside
them correct. So the suite now photographs only compositions, which is where its two real catches came
from. **Rejected: keeping one key per component**, which reads as free coverage and is not — every entry is
a baseline to re-approve on any palette or spacing change, and the mass re-approval is what teaches a
developer to approve without looking.

**The suite is no longer generated from the config system.** Enumerating `ConfigKeys` used to enumerate the
suite, which is what made 74 entries cheap to write and is exactly why they accumulated. Entries are now
chosen, and a fourth needs the developer's explicit approval — see `docs/conventions.md` → "Testing".

**No window is ever created.** `setBounds()` plus `createComponentSnapshot()` yields a `juce::Image` without
`addToDesktop()`, which is what makes this runnable headlessly and in CI. A `ScopedJuceInitialiser_GUI` must
still be alive for a graphics context to exist — [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md) provides it.

**Idle state only — and the reason is architectural, not budgetary.** Hover and select rendering were
specified and deliberately dropped during implementation. Driving those states would require test-only
setters for `hovering`/`pressed` on the components, and **config and component implementation stay separated
by design** — punching a test-only hole through that separation to enable a test would damage the thing
being tested. So hover/select waits for the console/command system, which can drive component state through
real config changes. This is a case of a test system declining to distort the architecture to widen its own
coverage.

**The entries need a real processor, and it exists only for them.** `EffectsStripComponent` and
`OvertoneComponent` take a `ParameterRegistry&`, so the runner owns an `AddictiveAudioProcessor` — used for
nothing audio-related, and whose editor is **never** created. Same approach as
[`NullTestRunner`](docs/human-documentation/src/Tests/NullTestRunner.md), which also constructs a processor and never touches the GUI.

**One processor and one registry are shared by every entry, so an entry poses what it renders.** A value
left behind by an earlier entry is inherited by a later one, including when the value wanted IS the default
— which is why the generator entry calls `poseDomainStateDefaults()` and `poseParameter()` before building
anything. **The failure mode is quiet in the worst way:** a leaked value renders, the baseline is approved
in that wrong state, and the suite then passes forever against it.

**Sizes are hand-picked per entry, not derived.** Each `Entry` carries an explicit width and height chosen
as representative for that screen. There is no automatic sizing because a component's "natural" size is
exactly what the config system does not define for flexible widgets — and a wrong-but-stable size still
regresses correctly, which is all a baseline needs.

**Three outcomes, and `New` is not a pass.** `Pass`, `Fail`, `New` — a first-ever capture has nothing to
compare against, so it reports `New` and [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md) counts it as a failure. This forces a human
through `--approve` before any baseline enters the suite, which is the property that makes the whole system
trustworthy.

**A size mismatch is a total mismatch.** `percentPixelsDiffering()` returns `-1.0` when the two images differ
in dimensions, treated as 100% different. Comparing differently-sized renders pixel-by-pixel would produce a
meaningless small percentage for what is usually a serious layout change.

**That tolerance is what made the overlay dangerous, and the fix is a guard plus a printed size (2026-08-20).**
`buildDiffOverlay()` sized its loop from the baseline and indexed straight into both bitmaps, and JUCE's
`Image::BitmapData` pixel accessors do **no bounds checking** — so a smaller render was an out-of-bounds
*read*, not a garbled picture. The path was ordinary rather than exotic: a mismatch scores 100%, 100% fails,
and a failing entry under `--details` is exactly what asks for an overlay. So changing an entry's `width` or
`height` and re-running with `--details` — precisely when a developer *would* pass `--details` — walked into
it. The guard returns a **null image**, and no `.diff.png` is written at all. **Two alternatives were
rejected**: returning the baseline unchanged would write an overlay with no red in it, which contradicts the
100% the same run just reported; and returning null *silently* leaves a developer with "100% differing", no
overlay, and no reason — indistinguishable from a broken harness. So `Result` carries both sizes and the run
prints `size mismatch: baseline 140x100, rendered 140x88`. **A percentage says something changed; only the
sizes say the entry changed shape rather than colour.**

**A key name is a namespace, and the runner enforces that rather than trusting it (2026-08-20).** `--key`
and `--approve` used to compare `entry.keyName` and act on the first match. Two entries sharing a name were
therefore indistinguishable to both: an `--approve` silently approved whichever came first and left the
other `New`. **Baseline *files* survive the collision** — they sit in per-component-type folders — which is
precisely what made it invisible: nothing goes wrong until an approval quietly does nothing. And **the
naming instinct causes it**: a `keyName` usually mirrors the [`ConfigKeys`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md)
enumerator it is built from, and two component types sharing one config key is normal under co-location.
**The validation outlived the collision risk it was written for** — three entries cannot collide by
accident — and it stays because what it guards is the *next* entry someone adds.

The fix has three parts, and each rules out a different silent outcome:
- **Registration is validated.** `duplicateKeyNameError()` fails the whole run and names every colliding
  entry. Deliberately **not a `jassert`** — that compiles out of Release and reads as a developer trap,
  where a duplicate is an error a run should report. It fails the *run*, not just the matching entry:
  while two entries share a name, every result reported for either is attributed to a name that cannot
  identify which one produced it.
- **Qualified names resolve.** `ComponentType::keyName` is unambiguous by construction, and it is the exact
  form the runner already prints, so it is copy-pasteable straight out of a failure line. The `reproduce:`
  hint now emits it.
- **An ambiguous bare name is an error listing the candidates**, never a first match. Bare names keep
  working while they are unique, which keeps the common case short.

**Resolution is a pure function over a list of names** (`resolveKey()`), not a method walking `entries`.
That is what lets the unit suite drive every branch — unique bare, qualified, ambiguous, unknown — against
three synthetic names instead of against the real suite, where a case would be invalidated by any entry
someone adds later. The real suite is asserted on separately, and only for the property that actually
matters to it: that it contains no duplicates today.

**`percentPixelsDiffering()` and `buildDiffOverlay()` are public, unlike the rest of the machinery.** Both are
pure functions of their two images — they cannot observe or disturb a runner's state — so exposing them costs
nothing and lets `ScreenshotTestRunnerTests` drive the guard directly. The alternative, a `friend`
declaration, would have introduced a pattern the codebase does not otherwise use anywhere.

**Artifacts are written only with `--details`.** A normal run produces verdicts and percentages; `--details`
additionally writes the new render and, when a baseline existed, a **diff overlay**. The overlay is the
important one: it exists because the agent-integration layer instructs Claude to `Read` the image paths
directly rather than judge from a percentage — a number cannot distinguish "a 2px shift" from "the wrong
colour everywhere," and both can be 3% differing.

## History & evolution

**Created 2026-07-05**, from the testing-system design session. Nothing in
[`docs/plugin-vision.md`](docs/plugin-vision.md) covers screenshot testing — it came from `TODO.txt`'s
"rendering UI screenshots" ask.

**Scoped down during implementation, with the developer, on the same day it was built.** The original design
was idle/hover/select across all keys; it shipped idle-only for the architectural reason above. All 24
component/unit keys were registered at that point — every [`ConfigKeys`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md) enum except `StateColorType`, which is
a colour role rather than a component.

**It caught a regression the reasoning missed.** During `dbd5f0a`, the `height == 0` guard in
`TuningPanelComponent::getFixedWidth()` was found by a screenshot-baseline failure, not by analysis — a fresh
instance's first layout pass floored its scale step, corrupting its first real size. Recorded in
`lessons.md` as caught "via a screenshot-baseline regression during implementation, not by reasoning alone."

**And it confirmed a refactor was behaviour-preserving.** When `62b413a` removed the local starvation
system entirely, the repurposed `TuningComponent_Starved` baseline reproduced **byte-for-byte identical** to
the already-approved image — evidence a pure-reasoning review could not have produced.

**`runAll()` and `approve()` changed shape in the same 2026-08-20 pass**, because a refusal had nowhere to
live. `runAll()` returned a bare `std::vector<Result>` whose emptiness meant "no match", and `approve()`
returned a bare `bool` — neither could distinguish "unknown name" from "ambiguous name" from "the suite
itself is invalid", so [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md)
printed one flat `No such key` for all of them. They now return a `Report` carrying an error string, and an
error string, respectively. **The refusal explains itself**, which is what separates a name a developer can
fix from a harness they assume is broken.

**The harness got its own unit coverage on 2026-08-20**, which it had never had:
`ScreenshotTestRunnerTests` drives the two comparison helpers directly. It exists because of the
out-of-bounds read described above, and its mismatch case runs all four directions (smaller in both axes,
smaller in each axis alone, larger in both) — the original defect only read out of bounds when the render was
the *smaller* of the two, so a single case could have passed while the guard was wrong in the direction that
mattered. Verified by disabling the guard and watching the case go red, rather than by trusting a green run.

**The suite peaked at 74 entries and was cut to three on 2026-09-12.** What went: every per-widget key, the
widest-value pairs, the open-menu and floating-window harnesses, the posed insert-slot faces and the
measured-view traces. What went with them is the machinery only they used — `OpenMenuHarness`,
`EditorHolder`, `FixedSizeHarness`, the slot-width arithmetic, `poseTuningDefaults()`,
`poseSparseHarmonicPatch()` and the runner's `popupEditables`. The `afterSize` hook stayed, because it is
the harness's own mechanism rather than an entry's: a state a constructor cannot reach still needs it.

## Open questions / friction with Plugin-vision

- **Hover/select coverage is blocked** on the console/command system
  ([`docs/plugin-vision.md`](docs/plugin-vision.md) §14). Until then every interactive widget is tested
  in exactly one of its three visual states — and the [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) base/hover/select triple that
  defines the other two is verified only by a unit test on the config, never by rendering.
- **Three screens are not the whole UI.** The modulation dock, the preset browser and the floating windows
  have no baseline at all, by choice — they are verified by eye. A regression in one of them reaches the
  developer when they next look at it, not when the suite runs.
- **Entry sizes are magic numbers** chosen when the entries were written, so a baseline that looks wrong is
  hard to distinguish from a size that was always unrepresentative.
- **A skin change invalidates every baseline at once.** Baselines encode the current palette, so editing
  [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)'s defaults or loading a different skin fails every entry simultaneously — three
  re-approvals now rather than seventy, which is most of why the cut happened.
- **No tolerance threshold beyond the per-channel one.** Any difference above 0.1% of pixels is a failure.
  Fine while rendering is deterministic; a font-rasterisation or driver difference across machines would
  make the suite machine-specific.

## Reference

Every member of `ScreenshotTestRunner`, one line each, grouped by role.

**Public types**
- `enum class Outcome { Pass, Fail, New }`
- `struct Result` — `componentType`, `keyName`, `outcome`, `percentDifferent` (meaningful only for
  `Pass`/`Fail`), `newRenderFile` and `diffOverlayFile` (populated only when details were requested), plus
  `baselineSize`/`renderedSize`, which are what say an entry changed shape rather than colour.
- `struct Report` — the run's `results`, or an `error` explaining why it never started. Exactly one is populated.
- `struct KeyResolution` — the `indices` a `--key`/`--approve` argument selected, or the `error` saying why none.

**Public interface**
- `ScreenshotTestRunner()` / `~ScreenshotTestRunner()` — the constructor builds the processor and registers
  all entries.
- `Report runAll(const juce::String& onlyKeyName = {}, bool writeDetails = false)` — runs every registered
  entry, or only the one `onlyKeyName` resolves to; optionally writes the new render and diff overlay.
- `juce::String approve(const juce::String& keyName)` — re-renders one key and overwrites its baseline PNG,
  creating the folder on a first capture. Returns the reason on failure, an empty string on success.
- `juce::StringArray registeredKeyNames() const` — every entry as `ComponentType::keyName`, in registration order.
- `static juce::String duplicateKeyNameError(const juce::StringArray&)` — empty while every bare key name is unique.
- `static KeyResolution resolveKey(const juce::StringArray&, const juce::String& query)` — one argument against those names.

**Private entry registry**
- `struct Entry` — `componentType`, `keyName`, `width`, `height`, a `std::function` factory that builds the
  component, and an optional `afterSize` hook for a state a constructor cannot reach.
- `void registerEntries()` — the three entries, their sizes and their build lambdas.
- `std::vector<Entry> entries`
- `std::unique_ptr<AddictiveAudioProcessor> processor` — backs every entry needing a real
  `ParameterRegistry&`. Never used for audio; its editor is never created. **One processor is shared by
  every entry**, which is why an entry poses what it renders.
- `std::unique_ptr<DomainStateWatcher> domainStateWatcher` — stands in for the one the editor owns. It
  never ticks, which is what a headless idle-state render wants.
- `void poseParameter(APVTS&, const juce::String& id, float value)` *(file-local)* — sets a parameter in its
  own units, clamped into range, so an entry can pose the state it wants to capture.
- `void poseDomainStateDefaults(DomainStateRegistry&)` *(file-local)* — the domain-state counterpart, called
  rather than assumed for the same reason.

**Private rendering and paths**
- `static juce::Image renderEntry(const Entry&)` — resets the global scale step, builds,
  force-`setSize()`s, runs `afterSize`, then `createComponentSnapshot()`s.
- `static juce::File screenshotDir/baselineFile/newRenderFile/diffOverlayFile(const Entry&)` — path
  construction under `tests/screenshots/<ComponentType>/`.

**Private comparison**
- `static double percentPixelsDiffering(const juce::Image&, const juce::Image&)` — **returns `-1.0` on a
  size mismatch**, treated as a full 100% mismatch.
- `static juce::Image buildDiffOverlay(const juce::Image& baseline, const juce::Image& rendered)`
- `Result diffEntry(const Entry&, bool writeDetails) const` — renders, compares, and assembles one `Result`.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Tests/ScreenshotTestRunner.h`](src/Tests/ScreenshotTestRunner.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Generate/Overtone/Units/EffectsStripComponent.h`](src/Generate/Overtone/Units/EffectsStripComponent.h)
- [`src/Generate/Overtone/Units/EffectsStripComponent.cpp`](src/Generate/Overtone/Units/EffectsStripComponent.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Tests/NullTestRunner.h`](src/Tests/NullTestRunner.h)
- [`src/Tests/NullTestRunner.cpp`](src/Tests/NullTestRunner.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
