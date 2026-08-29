# SpectrumMeasuredViewConfig.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The component it configures: [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md).
- Where the smoothing constants are consumed: [`docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md`](docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md).
- Its two siblings: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md), [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md).
- [`docs/conventions.md`](docs/conventions.md) — the config/key/factory triple and the key-naming rules.

## Role
Style and behaviour data for a `SpectrumMeasuredViewComponent`: how its trace and grid are drawn, what its axes span, and how its smoothing behaves. Fourteen fields — the largest of the three view configs, and the one whose content is most behaviour.

## Design reasoning

**The three view configs sit on a spectrum of their own, and the sizes are the point.** The computed view's has two fields, because it is driven by domain state and has nothing to tune. The measured waveform's has five. This one has fourteen. **A view that measures needs numbers; a view that reflects settings does not**, and reading the three side by side is the fastest way to see which is which.

**Both smoothing time constants are here from the start, deliberately.** The developer's stated intent is to decide later, once there is something to play with, whether they become menu-selectable options — *"maybe multiple smoothing options in the menu, we will decide that later once I have a design to play with."* Authoring them on the config now means promoting them is a **config change rather than a refactor**.

**They are milliseconds, not per-frame fractions.** A fraction that looks right at 30 Hz is twice as fast at 60, so a refresh-rate change would silently alter the feel. The analyser converts them against the frame interval, so the two numbers keep meaning the same thing whatever the rate becomes. **20 ms of attack against 400 ms of decay** is the asymmetry itself: fast enough that a kick's spectrum is legible as it happens, slow enough that a steady tone stops flickering.

**The frequency range is authored and FIXED, and that is the view's whole argument.** 20 Hz to 22.5 kHz is a standard full-range axis, chosen so the spectrum can be read against another scope later in the signal chain. **An axis that changed width with the host's sample rate would not be comparable**, so below a 45 kHz rate the top is simply unreachable and reads empty — a consequence of the decision rather than a defect.

**It carries no scale-mode field and no time-base field**, because the view has neither: its vertical axis is dB against a fixed floor, and its window is the transform's own length. Those two absences are what the view reports through its capability queries, so the host offers it neither menu folder.

**It holds no panel key, no padding key and no fixed size**, because a view is not a panel — the host paints the background and outline, owns the padding band, and hands the view the content box those leave over.

**Three colour keys rather than one.** The curve takes the same accent both waveform traces do — it is still "the line this view exists to show" — while the grid and its labels take the panel's foreground and alt-text roles, so they read as ruled paper rather than as content competing with the curve. **All three are this view's own** rather than shared with the waveform views': rule 7 shares a colour key only between owners co-located by design, and three views the user switches between are not that.

**`operator==` is defaulted, field by field**, so a whole config can be compared in one expression. It exists for the round-trip test: comparing getter by getter meant naming every field, and a field added later than the assertion was written went unchecked. With fourteen fields that matters more here than anywhere else in the family.

## Testing

**Round-trips through `ConfigFactory` in `ConfigFactoryTests`, flipping the refresh rate** — the same field its measured sibling flips, and for the same reason: it is the one value whose meaning is unambiguous to perturb, where flipping a smoothing constant or an axis bound would read as a claim about what it should be. It joins the family that carries no fixed size and therefore cannot flip the `fixedWidth` sentinel every other family uses.

## History & evolution

**Created 2026-08-29** alongside the component, in the last chapter of the last plan of the measured-views set.

**It is the eighteenth entry in `ConfigFactory`'s get/set set**, and the third view config.

## Open questions / friction with Plugin-vision

- **Fourteen fields is a lot, and no field here is unused.** If it grows again — a peak-hold colour, a hold time, an overlap factor — that is the point to ask whether the behaviour half wants separating from the style half.
- **Every number was chosen by reasoning rather than by listening**: 20/400 ms, −100 dB, a 20 dB grid interval, 30 Hz. All are first drafts pending the running plugin.
- **The dB grid interval is authored but its labels are not drawn**, so a reader learns the interval from the header rather than the picture. That was the trade for a narrow block.

## Reference

- `SpectrumMeasuredViewConfig(ConfigKeys::StateColorType traceKey, float traceThickness, ConfigKeys::StateColorType gridKey, float gridThickness, ConfigKeys::StateColorType axisTextKey, FontManager::Type axisFont, int axisTextHeight, int refreshHz, double attackMilliseconds, double decayMilliseconds, float floorDb, double minFrequencyHz, double maxFrequencyHz, float decibelGridInterval)`
- `getTraceKey()` / `getTraceThickness()` — the magnitude curve's colour and stroke width.
- `getGridKey()` / `getGridThickness()` — the frequency and decibel gridlines.
- `getAxisTextKey()` / `getAxisFont()` / `getAxisTextHeight()` — the decade frequency labels.
- `getRefreshHz()` — poll and redraw rate, and what the smoothing constants are converted against.
- `getAttackMilliseconds()` / `getDecayMilliseconds()` — the asymmetric smoothing's two time constants.
- `getFloorDb()` — the bottom of the vertical axis, and the analyser's clamp.
- `getMinFrequencyHz()` / `getMaxFrequencyHz()` — the fixed axis bounds.
- `getDecibelGridInterval()` — spacing between horizontal gridlines, in dB.
- `operator==` — defaulted, field by field.

**Registered as:** `SpectrumMeasuredViewConfig(SpectrumMeasuredView_Trace, 1.5f, SpectrumMeasuredView_Grid, 1.0f, SpectrumMeasuredView_AxisText, FontManager::Small, 10, 30, 20.0, 400.0, -100.0f, 20.0, 22500.0, 20.0f)` under `ConfigKeys::SpectrumMeasuredViewComponent`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h)
- [`src/Core/Analysis/SpectrumAnalyser.h`](src/Core/Analysis/SpectrumAnalyser.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
