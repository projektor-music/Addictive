# ScreenshotTestRunner

## Related docs
- Module doc: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md) — the four systems, and why screenshot tests are the least TDD-amenable of them.
- Dispatched from: [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md). Sibling regression system: [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md).
- What it enumerates: [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md); the pattern that makes this possible: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §14 "Command System" — the unbuilt system that hover/select coverage waits on.

## Role
Renders every config-keyed component off-screen, pixel-diffs each render against a stored baseline PNG, and reports pass/fail/new per key.

## Design reasoning

**The suite is generated from the config system, not hand-written.** Every widget in `Components/` and
`Units/` is built from exactly one `ConfigKeys::XxxType` key, so enumerating those keys enumerates the UI.
That is why a full visual regression suite exists at all for a one-developer project: the config-driven
architecture made it mechanical rather than per-widget labour. **It also means the suite's completeness is a
property of the config system** — a component built without a key (as [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md)
was) is invisible to this runner, silently.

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

**Some keys need a real processor, and it exists only for them.** `TextLabelDraggableType`, `TuningType`
and (since 2026-08-08) `HarmonicEditorType` require a live `juce::RangedAudioParameter&` or a
`ParameterRegistry&`. The runner therefore owns an `AddictiveAudioProcessor` — used
for nothing audio-related, and whose editor is **never** created. Same approach as
[`NullTestRunner`](docs/human-documentation/src/Tests/NullTestRunner.md), which also constructs a processor and never touches the GUI.

**Composites are worth a key of their own, even when their parts already have one (added 2026-08-08).**
`HarmonicBorderPanel` and `HarmonicContentPanel` were each covered in isolation, and both passed at
0.00% throughout — while `HarmonicEditor`, which assembles them, carried two visible border bugs. **A
per-key baseline tests a component's own `paint()`, never how a parent arranges it**, so a bug that lives
in the assembly is invisible to every key involved. `HarmonicEditor` now has its own entry for exactly
that reason. Treat this as the general rule when adding coverage: enumerate keys to find *widgets*, but
add composites deliberately.

**A deliberately blank baseline is still a real assertion.** `HarmonicContentPanel`'s standalone render is
now empty, because the panel was restyled fully transparent (it is scrollable content, not a bordered
element). The entry was kept rather than deleted: it now asserts *"this panel draws nothing"*, which is
precisely the property that would regress if someone re-pointed its color keys at a visible value.

**An entry can act on its component *after* it is sized (`afterSize`, added 2026-08-08).** Some states a
constructor cannot reach: an opened menu positions its list against the trigger's bounds, which do not
exist until `renderEntry()` has called `setSize()` — and `build()` runs before that. The hook is optional
and every pre-existing entry ignores it.

**Open menus can be captured, which was previously assumed impossible.** Two things had to be true. The
component must have a **parent**, because `MenuListComponent` refuses to float onto its own anchor and a
parentless component is its own top-level — so `OpenMenuHarness` hosts the dropdown. And the opening must
happen after sizing, which is what `afterSize` is for. **This narrows the "hover/select coverage is
blocked" note in [`_module.md`](docs/human-documentation/src/Tests/_module.md)**: that note is about
*input-driven* states, and an opened menu is not one — it needs no simulated click.

**The open-state baselines earned themselves immediately.** The first flyout render showed the submenu
sitting *on top of* its parent rather than beside it: the harness had given the trigger full width, so the
list filled the harness, the submenu had nowhere to go, and the edge-flip clamped it back over the parent.
**No geometry test would have caught it** — the positioning was correct for the bounds it was handed. Only
a picture showed the bounds themselves were wrong.

**Sizes are hand-picked per entry, not derived.** Each `Entry` carries an explicit width and height chosen
as representative for that widget. There is no automatic sizing because a component's "natural" size is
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
three synthetic names instead of against the real 32-entry suite, where a case would be invalidated by any
entry someone adds later. The real suite is asserted on separately, and only for the property that actually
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

**The suite grew with the resizes work**, and one addition is worth knowing because it documents a real
limitation. `a2df52c` added a [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) entry that renders through a **`FixedSizeHarness`** — a
resizable [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) wrapper whose `resized()` runs a real `layoutRow()` pass — because `renderEntry()`
force-`setSize()`s every entry, which would otherwise defeat the very fixed-size behaviour under test. So a
component whose contract *is* "I refuse to be resized" cannot be tested by a harness that resizes everything;
the wrapper restores a real layout context around it. Suite went 24 → 25 entries.

**It has already caught a regression the reasoning missed.** During `dbd5f0a`, the `height == 0` guard in
`TuningPanelComponent::getFixedWidth()` was found by a screenshot-baseline failure, not by analysis — a fresh
instance's first layout pass floored its scale step, corrupting its first real size. Recorded in
`lessons.md` as caught "via a screenshot-baseline regression during implementation, not by reasoning alone."

**And it has confirmed a refactor was behaviour-preserving.** When `62b413a` removed the local starvation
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

**Two entries exist to catch text overflowing its box, and they are shaped differently from the rest** (added 2026-08-24). `Ahdsr_WidestValues` and `TuningComponent_WidestValues` pose every readout at the widest string its parameter can produce — `16000.00 ms`, `-60.00 dB`, `-10000 Hz`, `-100 ct`. They exist because a field's text is constrained by height alone: text too wide for its box is clipped with an ellipsis, silently, and the fields flex so there is no fixed width to inspect either. The existing entries pose *comfortable* values by design — the envelope card's baseline was chosen to give every stage something to show — so none of them would ever have revealed this. **They earned their place on the first render:** `-100 ct` did not fit the cent field, and [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md)'s descriptor/field split was rebalanced because of it.

**Adding the first parameter-posing tuning entry exposed a latent ordering fragility, and that is the more useful finding.** All entries share one processor, so the extremes leaked forward into `TuningComponent_Starved` and `TuningPanelComponent`, which had been relying on the defaults still being in place. That reliance was always a bug — `poseParameter`'s own contract already required an entry to state what it renders, *including when the value it wants is the default* — it had simply never been disturbed, because nothing before this touched the tuning parameters. `poseTuningDefaults()` is the fix. **The failure mode is quiet in the worst way:** a leaked value renders, the baseline is approved in that wrong state, and the suite then passes forever against it.

**Per the module doc's classification, this system's entries are almost entirely regression-shaped**, and
that is expected rather than a shortfall: interface design is iterative and driven by visual feedback, so
specifying a screenshot suite in advance is genuinely hard. See [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md).

## Open questions / friction with Plugin-vision

- **Hover/select coverage is blocked** on the console/command system
  ([`docs/plugin-vision.md`](docs/plugin-vision.md) §14). Until then every interactive widget is tested
  in exactly one of its three visual states — and the [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) base/hover/select triple that
  defines the other two is verified only by a unit test on the config, never by rendering.
- **Coverage silently tracks the config system.** A component with no config key is not in the suite and
  nothing reports its absence. [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) —
  the densest Unit in the codebase — has no key and therefore **no screenshot coverage at all**. A
  coverage-vs-`ConfigKeys` audit would surface this; nothing does today.
- **Entry sizes are magic numbers** with no recorded rationale per entry, so a baseline that looks wrong is
  hard to distinguish from a size that was always unrepresentative.
- **A skin change invalidates every baseline at once.** Baselines encode the current palette, so editing
  [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)'s defaults or loading a different skin fails every entry in the suite simultaneously — correct, but it
  makes deliberate palette work (Chapter 6.3's header/preset-browser colour alignment) a mass re-approval.
- **No tolerance threshold.** Any non-zero difference is a failure. Fine while rendering is deterministic;
  a font-rasterisation or driver difference across machines would make the suite machine-specific.

## Reference

Every member of `ScreenshotTestRunner`, one line each, grouped by role.

**Public types**
- `enum class Outcome { Pass, Fail, New }`
- `struct Result` — `componentType`, `keyName`, `outcome`, `percentDifferent` (meaningful only for
  `Pass`/`Fail`), plus `newRenderFile` and `diffOverlayFile`, populated only when details were requested.

**Public interface**
- `ScreenshotTestRunner()` / `~ScreenshotTestRunner()` — the constructor builds the processor and registers
  all entries.
- `std::vector<Result> runAll(const juce::String& onlyKeyName = {}, bool writeDetails = false)` — runs every
  registered entry, or only those whose `keyName` matches; optionally writes the new render and diff overlay.
- `bool approve(const juce::String& keyName)` — re-renders one key and overwrites its baseline PNG, creating
  folder and file on a first capture. Returns `false` if no registered key matches.

**Private entry registry**
- `struct Entry` — `componentType`, `keyName`, `width`, `height`, and a `std::function` factory that builds
  the component.
- `void registerEntries()` — the hand-maintained list of every key, its representative size, and its build
  lambda.
- `std::vector<Entry> entries`
- `std::vector<std::unique_ptr<ApvtsEditableParameter>> popupEditables` *(2026-08-28)* — the editables
  handed to entries that build a [`ParameterPopupComponent`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md).
  Held by the runner rather than by the entry's lambda for a lifetime reason: the popup keeps a reference
  to its editable, and the lambda has returned long before the render happens.
- `std::unique_ptr<AddictiveAudioProcessor> processor` — backs every entry needing a real
  `RangedAudioParameter&`. Never used for audio; its editor is never created. **One processor is shared by
  every entry**, which is why an entry posing a parameter changes what later entries render — see below.
- `void poseParameter(APVTS&, const juce::String& id, float value)` *(file-local)* — sets a parameter in its
  own units, clamped into range, so an entry can pose the state it wants to capture.
- `void poseTuningDefaults(APVTS&)` *(file-local, 2026-08-24)* — poses all five tuning parameters at their
  registered defaults. Every tuning entry calls it, **including the ones that want nothing but the
  defaults**, because `TuningComponent_WidestValues` leaves all five at their extremes.

**Private rendering and paths**
- `static juce::Image renderEntry(const Entry&)` — builds, force-`setSize()`s, then
  `createComponentSnapshot()`s.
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
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Tests/NullTestRunner.h`](src/Tests/NullTestRunner.h)
- [`src/Tests/NullTestRunner.cpp`](src/Tests/NullTestRunner.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
