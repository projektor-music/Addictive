# WaveformMeasuredViewConfig.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The component it configures: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md).
- Its sibling, and the contrast worth reading: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md).
- Where the hysteresis fraction is consumed: [`docs/human-documentation/src/Core/Analysis/WaveformTrigger.md`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md).
- The config that owns the time-option LIST: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md).
- [`docs/conventions.md`](docs/conventions.md) — the config/key/factory triple and the key-naming rules.

## Role
Style and behaviour data for a `WaveformMeasuredViewComponent`: how its trace is stroked, how often it refreshes, how much hysteresis its trigger uses, and how long a window it opens on. Five fields.

## Design reasoning

**It carries behaviour as well as style, which its sibling does not, and that is the honest split rather than an inconsistency.** [`WaveformComputedViewConfig`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md) has two fields because the computed view is driven by domain state and has nothing to tune. This view has a refresh rate and a trigger, and both are authored numbers with no other home — a refresh rate is not a constant, since another view may reasonably want a different one.

**The hysteresis fraction is here and not in `WaveformTrigger`, deliberately.** How much hysteresis a signal wants is a tuning decision about *this view's content*; the algorithm is a fact. Putting the number in `Core/` would have made a view's judgement call look like arithmetic. **0.5** is what rejects a half-amplitude 15th harmonic re-arming the trigger around the fundamental's own zero crossing — measured, not guessed, and the failure it prevents is a half-cycle flip rather than jitter.

**30 Hz of refresh rather than 60.** This is a picture of audio, not a control being dragged: half the redraws is half the tap reads and half the trigger searches, for a difference the eye does not resolve on a trace this size. It is also twice the ~15 Hz the domain-state watchers poll at, which is the right ordering — those follow a hand on a slider, this follows a waveform.

**The window here is only the one the view OPENS on.** The list of options a user picks between belongs to the block, because the menu does. **Every option must stay at or under `Constants::analysisMaxWindowMilliseconds`**, which is the ceiling the audio tap's ring was sized for — exceeding it does not fail, it silently shortens the history the trigger can search. The view clamps as a backstop; the block's list is where the rule is actually kept. **20 ms** is one cycle of a 50 Hz bass note and a few dozen of anything treble.

**It holds no panel key, no padding key and no fixed size**, because a view is not a panel — the host paints the background and outline, owns the padding band, and hands the view the content box those leave over.

**The trace key is its own rather than shared with the computed view's.** Both resolve to the same accent role today, because the two traces are the same *kind* of line. Rule 7 shares a colour key only between owners co-located by design, and two views the user switches between are not that — restyling one must not silently restyle the other.

**`operator==` is defaulted, field by field**, so a whole config can be compared in one expression. It exists for the round-trip test: comparing getter by getter meant naming every field, and a field added later than the assertion was written went unchecked.

## Testing

**Round-trips through `ConfigFactory` in `ConfigFactoryTests`, flipping the refresh rate.** The rate is the one field whose meaning is unambiguous to perturb — flipping the window length or the hysteresis would read as a claim about what those values should be. It joins the family that carries no fixed size and therefore cannot flip the `fixedWidth` sentinel every other family uses.

## History & evolution

**Created 2026-08-29** alongside the component, in the chapter that built the view but did not yet make it selectable.

**It is the seventeenth entry in `ConfigFactory`'s get/set set.**

## Open questions / friction with Plugin-vision

- **Every number here was chosen against a synthetic signal.** The hysteresis fraction rejects one specific harmonic in one test; the refresh rate was reasoned about rather than watched. All of them are first drafts pending the running plugin.
- **A spectrum view will want a config of this shape and not this content** — a dB range and a frequency axis where this has a window and a trigger — so the two will not share a type.
- **Nothing here describes an axis**, because the view draws none. That is a real gap the day the block gains gridlines or a zero line, and it will land here.

## Reference

- `WaveformMeasuredViewConfig(ConfigKeys::StateColorType traceKey, float traceThickness, int refreshHz, float hysteresisFraction, double defaultWindowMilliseconds)`
- `getTraceKey()` — the measured trace's line colour.
- `getTraceThickness()` — trace stroke width in pixels.
- `getRefreshHz()` — how many times a second the view polls the tap and redraws.
- `getHysteresisFraction()` — the trigger's re-arm band, as a fraction of the searched history's peak.
- `getDefaultWindowMilliseconds()` — the window the view opens on.
- `operator==` — defaulted, field by field.

**Registered as:** `WaveformMeasuredViewConfig(WaveformMeasuredView_Trace, 1.5f, 30, 0.5f, 20.0)` under `ConfigKeys::WaveformMeasuredViewComponent`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h)
- [`src/Core/Analysis/WaveformTrigger.h`](src/Core/Analysis/WaveformTrigger.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
