# Views — module doc

## Related docs
- The host that owns everything in here: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → "Host and view" — the rule this folder is the first instance of.

## Role
**The interchangeable pictures the waveform display block can show.** One class per view, plus the abstract base the host holds whichever is current as.

## Design reasoning

**Each component does one thing; a host switches between them.** Settled 2026-08-29, in the developer's own words, and this folder is that decision made physical. The waveform display was about to acquire a trigger search, a time base, a 4096-point FFT, a window function, per-bin asymmetric smoothing, a log frequency axis and a dB axis — on top of the inverse-FFT reconstruction and two scale modes it already carried. Three unrelated jobs in one class.

*Rejected:* **one component with a `View` enum and a branching `paint()`.** It is the simplest thing to reach, and the options menu already talks to that one class — but it buries the trigger search and the smoothing inside a class that needs a parented, painted, timer-driven instance to exercise. The design record says only the computed view is screenshot-testable, so the measured views' correctness has to come from unit tests or from nowhere; burying them makes it nowhere.

*Also rejected:* **extracting only the logic and keeping one component.** It would buy the same testability without splitting the config key block three ways, and it is what this block already did once with [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md). The developer chose the fuller split anyway.

**A view is not a `PanelComponent`, and that is the one rule this folder cannot bend.** The host already paints the panel; a second panel inside it would resolve and paint a second background and outline over the first. This is the same argument the block's own config records for carrying no background, outline or fixed size: **one place decides an appearance, or the loser loses silently.** Every view therefore derives [`WaveformViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md), which derives plain `BaseComponent`.

**A view fills the bounds it is handed, edge to edge, and owns no inset.** The padding band that keeps a full-amplitude peak off the frame belongs to the host, which hands the view the content box that padding leaves over. A view applying its own inset would take it twice.

**The base declares no tick, and that omission is the design.** The views do not share a refresh mechanism: the computed view is driven by domain-state watches it registers itself, and the measured ones will run their own timers off the audio→UI tap. A base-class `update()` would be a contract two of the three could not honour, and a host calling it would be driving something that already drives itself. **The host switches views; it does not run them.** Anything a view needs to be *told* is declared on the concrete view and reached through the concrete type.

**Each view owns its own trace colour key rather than sharing one.** All three resolve to the same accent role today, and sharing would be one key instead of three. Rule 7 shares a colour key only between owners **co-located by design**, and three independently swappable views are not that — restyling the computed trace must not silently restyle a measured one.

## Testing

**No view carries a screenshot baseline of its own.** The four waveform baselines construct the *host* and photograph what its child draws, which is deliberate: it is the composition — the padding, the frame, the button over the picture — that a pixel diff is worth running against. See [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) → Testing.

**Only the computed view can be photographed at all.** It is a pure function of two arrays and is correct before a note has ever been played. A measured view has nothing to render until audio has run, so its correctness has to come from unit tests over its own arithmetic instead — which is the whole reason those views are separate classes rather than branches inside one.

## History & evolution

**Created 2026-08-29**, by splitting `WaveformDisplayComponent` in two. Nothing new was written: the reconstruction, the absolute-mode reference, both scale modes, the two watches and the trace drawing moved across unchanged, and all four screenshot baselines came back **pixel-identical** (0.00% differing) with `ScreenshotTestRunner` untouched. That identity was the point of doing the split as its own step — folded into the first measured view, a shifted baseline could have been either the refactor or the new view, and separating them would have meant bisecting.

**The folder was created holding one view and no way to switch.** Building a selector against a single option is the bet the design record already declined to make; the switching mechanism arrives with the second view.

## Open questions / friction with Plugin-vision

- **Two of the three views do not exist yet**, and both are blocked on the lock-free audio→UI tap that has not been built.
- **How the host picks a view is undesigned.** The options menu's `Scale` folder was shaped to sit beside a future view group without moving, but nothing about that group is settled.
- **What the scale-mode menu should show while a measured view is up is unanswered.** The host currently reports `Normalised` whenever the current view is not the computed one — a placeholder for that answer, not the answer.

## Reference

- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md) — the abstract base; a virtual destructor and deliberately nothing else.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md) — one cycle reconstructed from the harmonic arrays, at one of two vertical scales.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md) — that view's trace colour and thickness, and nothing else.

## Source files

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)
