# WaveformComputedViewConfig.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The component it configures: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md).
- The host's config, which names this one as a child key: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md).
- The registry it is stored in: [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md).
- [`docs/conventions.md`](docs/conventions.md) — the config/key/factory triple and the key-naming rules.

## Role
Style data for a `WaveformComputedViewComponent`: how the reconstructed cycle's trace is stroked. Two fields, and it is the smallest config in the plugin.

## Design reasoning

**Two fields is the whole point, and the emptiness is the design.** A view is not a panel — the host it lives inside paints the background and outline, owns the padding band, and hands the view the content box those leave over as its bounds. So there is no panel key here, no padding key, and no fixed size. A copy of any of them would be a second place the same appearance could be decided from, and the one that lost would lose silently because nothing would read it. That is the identical argument [`WaveformDisplayConfig`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md) makes about `PanelConfig`, applied one level further down.

**It carries no options-button or menu key either.** The block's one control belongs to the host, which switches views rather than being switched by one. A view that configured the chrome around it would be reaching upward.

**The trace key is this view's own rather than shared with the measured views.** All three will resolve to the same accent role, so one shared key would be the smaller thing to write. Rule 7 shares a colour key only between owners **co-located by design**, and three independently swappable views are not that — restyling the computed trace must not silently restyle a measured one. This is the same call the block already made against the preset browser's menu colours.

**The trace is 1.5px rather than the envelope curve's 2.** The line is 2048 points wide and can double back on itself within a single pixel column, where a thicker stroke fills in as a solid band instead of reading as a waveform. The envelope curve has no such crowding — it is monotone within each stage — so the two numbers differ for a reason rather than by drift.

**Co-located with its component rather than living in `Graphics/Configs/`.** `Graphics/Configs/Components` holds configs for *reusable* widgets; this one configures a view only the overtone generator's waveform display builds. Same rule `OutputSectionConfig`, `HarmonicEditorConfig` and `WaveformDisplayConfig` follow.

**`operator==` is defaulted, field by field**, so a whole config can be compared in one expression. It exists for the round-trip test: comparing getter by getter meant naming every field, and a field added later than the assertion was written went unchecked.

## Testing

**Round-trips through `ConfigFactory` in `ConfigFactoryTests`, flipping the trace thickness.** It joins `AhdsrGraphConfig`, `EdgeConfig`, `HarmonicEditorConfig`, `OvertoneConfig`, `WaveformDisplayConfig` and `StateColorConfig` as a family that carries no fixed size and therefore cannot flip the `fixedWidth` sentinel every other family uses.

## History & evolution

**Created 2026-08-29**, in the split that turned `WaveformDisplayComponent` into a host. Both fields moved here from `WaveformDisplayConfig` unchanged, including the 1.5px thickness and its reasoning; the colour key was renamed `WaveformDisplay_Trace` → `WaveformComputedView_Trace` in the same step, because a measured view will want its own.

**It is the sixteenth entry in `ConfigFactory`'s get/set set.**

## Open questions / friction with Plugin-vision

- **The measured views will each want a config of this shape**, and it is an open question whether they end up identical enough to share a type. They almost certainly will not: a spectrum view has a dB axis and a frequency axis to describe, where this one has neither.
- **Nothing here describes the axes**, because this view draws none. That is a real gap the day the block gains gridlines or labels, and it will land here rather than on the host.

## Reference

- `WaveformComputedViewConfig(ConfigKeys::StateColorType traceKey, float traceThickness)`
- `getTraceKey()` — the reconstructed cycle's line colour.
- `getTraceThickness()` — trace stroke width in pixels.
- `operator==` — defaulted, field by field.

**Registered as:** `WaveformComputedViewConfig(WaveformComputedView_Trace, 1.5f)` under `ConfigKeys::WaveformComputedViewComponent`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayConfig.h`](src/Generate/Overtone/Units/WaveformDisplayConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
