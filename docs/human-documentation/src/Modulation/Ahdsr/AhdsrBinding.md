# AhdsrBinding

## Related docs
- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/EnvelopeSource.md`](docs/human-documentation/src/Modulation/Ahdsr/EnvelopeSource.md)

## Role
Which envelope an `AhdsrComponent` and its graph draw.

## Design reasoning
- The amp card and an added card differ only in what they bind, so they stay one class with one value type naming the difference.
- Sustain's two units live here so the graph stays in linear amplitude for both.

## History & evolution
- 2026-10-31: added when the added envelopes arrived; the card and graph had named the amp envelope's parameters directly until then.

## Reference
- `parameterIds`, `stageTargets`, `title`, `manualAnchor`, `sustainInDecibels`: what differs between two envelopes.
- `sustainToLevel()`, `levelToSustain()`: the stored sustain to and from linear level.
- `ampEnvelope()`, `envelope(instance)`: the two factories.

## Source files
- `src/Modulation/Ahdsr/AhdsrBinding.h`
- `src/Modulation/Ahdsr/AhdsrBinding.cpp`
