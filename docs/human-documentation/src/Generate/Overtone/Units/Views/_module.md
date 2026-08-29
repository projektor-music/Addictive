# Views — module doc

## Related docs
- The host that owns everything in here: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → "Host and view" — the rule this folder is the first instance of.

## Role
**The interchangeable pictures the waveform display block can show** — computed waveform, measured waveform, measured spectrum. One class per view, plus the abstract base the host holds whichever is current as and asks what each one can do.

**All three exist as of 2026-08-29**, which is what the folder was created for.

## Design reasoning

**Each component does one thing; a host switches between them.** Settled 2026-08-29, in the developer's own words, and this folder is that decision made physical. The waveform display was about to acquire a trigger search, a time base, a 4096-point FFT, a window function, per-bin asymmetric smoothing, a log frequency axis and a dB axis — on top of the inverse-FFT reconstruction and two scale modes it already carried. Three unrelated jobs in one class.

*Rejected:* **one component with a `View` enum and a branching `paint()`.** It is the simplest thing to reach, and the options menu already talks to that one class — but it buries the trigger search and the smoothing inside a class that needs a parented, painted, timer-driven instance to exercise. The design record says only the computed view is screenshot-testable, so the measured views' correctness has to come from unit tests or from nowhere; burying them makes it nowhere.

*Also rejected:* **extracting only the logic and keeping one component.** It would buy the same testability without splitting the config key block three ways, and it is what this block already did once with [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md). The developer chose the fuller split anyway.

**A view is not a `PanelComponent`, and that is the one rule this folder cannot bend.** The host already paints the panel; a second panel inside it would resolve and paint a second background and outline over the first. This is the same argument the block's own config records for carrying no background, outline or fixed size: **one place decides an appearance, or the loser loses silently.** Every view therefore derives [`WaveformViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md), which derives plain `BaseComponent`.

**A view fills the bounds it is handed, edge to edge, and owns no inset.** The padding band that keeps a full-amplitude peak off the frame belongs to the host, which hands the view the content box that padding leaves over. A view applying its own inset would take it twice.

**The base declares no tick, and that omission is the design.** The views do not share a refresh mechanism: the computed view is driven by domain-state watches it registers itself, and the measured one runs its own timer off the audio→UI tap. A base-class `update()` would be a contract two of the three could not honour, and a host calling it would be driving something that already drives itself. **The host switches views; it does not run them.**

**What the base DOES declare is a set of capability queries, added 2026-08-29 once a second view existed.** `supportsScaleModes()` and `supportsTimeBase()` are what the host builds its menu from, so a view arrives answering for itself and a folder that does not apply is not offered. That is deliberately not the same thing as a tick: **a tick is a promise every view must keep, a query is a question every view can answer.** `getDisplayName()` is pure, so a view cannot be added without a name.

*Rejected:* `dynamic_cast` chains at each call site — the idiom the host already used, but it answers "does this support X" by enumerating types. *Also rejected:* a `ViewType` enum on the host, which reintroduces the parallel-state invariant the host had already avoided. Put to the developer as a fork; they chose the queries.

**Each view owns its own trace colour key rather than sharing one.** All three resolve to the same accent role today, and sharing would be one key instead of three. Rule 7 shares a colour key only between owners **co-located by design**, and three independently swappable views are not that — restyling the computed trace must not silently restyle a measured one.

## Testing

**No view carries a screenshot baseline of its own.** The six waveform baselines construct the *host* and photograph what its child draws, which is deliberate: it is the composition — the padding, the frame, the label and the button over the picture — that a pixel diff is worth running against. See [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) → Testing.

**"Only the computed view can be photographed" was believed and is false.** The design record says the measured views cannot be baselined without live audio — but its own wording left the hatch open ("without a fixed synthetic state"), and **a posed tap is exactly that state**. Two measured baselines now exist, one over posed silence and one over a posed 200 Hz sine. The correction is recorded against W5 in the design record.

**A measured view's arithmetic is still tested headlessly**, in `WaveformTriggerTests`, which is why the trigger was extracted before its consumer existed. The baseline and the unit test cover different things: the unit test cannot see the drawing, and the baseline cannot report a phase.

## History & evolution

**Created 2026-08-29**, by splitting `WaveformDisplayComponent` in two. Nothing new was written: the reconstruction, the absolute-mode reference, both scale modes, the two watches and the trace drawing moved across unchanged, and all four screenshot baselines came back **pixel-identical** (0.00% differing) with `ScreenshotTestRunner` untouched. That identity was the point of doing the split as its own step — folded into the first measured view, a shifted baseline could have been either the refactor or the new view, and separating them would have meant bisecting.

**The folder was created holding one view and no way to switch.** Building a selector against a single option is the bet the design record already declined to make.

**The second view and the switch both arrived the same day.** `WaveformMeasuredViewComponent` landed built-but-unreachable, so the four computed baselines stayed pixel-identical through the chapter that added it — and the `View` menu, the label and the capability queries followed in the next chapter, where the baselines were expected to move and did, by exactly one label.

**The third arrived the day after the folder was created, and cost the host almost nothing.** `SpectrumMeasuredViewComponent` needed a child key, a `ViewType` entry and a menu leaf; the menu's shape, the label and the scale forwarding all came for free from the capability queries. That is the return the split was made for, collected in full.

## Open questions / friction with Plugin-vision

- **All three views exist, so the folder's central claim is now testable rather than aspirational.** The capability queries did what they were shaped for: the spectrum answers *false* to both and the host was not edited to teach it that. What the folder has never been asked to do is hold a view added by someone who did not design the base.
- **Nothing forces a view to be registered.** The host still names the views it can build in its own config and its own `ViewType`, so adding one means editing the host once — the queries removed the *menu* coupling, not the construction one.
- **A third capability would be a smell.** Scale and time base are genuinely independent; if the spectrum wants a third boolean, that is the point to ask for a general mechanism instead of a growing list.

## Reference

- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md) — the abstract base: a virtual destructor, the shared `ScaleMode`, and the capability queries the host builds its menu from.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md) — one cycle reconstructed from the harmonic arrays, at one of two vertical scales.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md) — that view's trace colour and thickness, and nothing else.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md) — a triggered oscilloscope over the generator's output, on a time axis.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md) — that view's trace, refresh rate, trigger hysteresis and opening window.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md) — a fixed 20 Hz – 22.5 kHz analyser over that same output, on a log axis.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.md) — its trace, grid, axis bounds and both smoothing constants.

## Source files

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.cpp`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.cpp)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.cpp)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)
