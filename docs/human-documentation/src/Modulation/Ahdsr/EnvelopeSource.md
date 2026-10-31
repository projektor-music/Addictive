# EnvelopeSource

## Related docs
- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrBinding.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrBinding.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AmpEnvelopeSource.md`](docs/human-documentation/src/Modulation/Ahdsr/AmpEnvelopeSource.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md)

## Role
One added AHDSR modulator: an `AhdsrEnvelope` per voice, read through the router so its stages can be modulated.

## Design reasoning
- It reuses `AhdsrEnvelope` so the drawn and heard curves stay one thing.
- It runs its own envelopes where `AmpEnvelopeSource` only holds levels the engine publishes, because no engine owns an added envelope.
- It is built in the processor's constructor body because its reads need a finished router.

## History & evolution
- 2026-10-31: added, because users should not rely on the amp envelope for everything (`docs/plugin-vision.md` §4.5 "Dynamic modulators").

## Reference
- `EnvelopeSource(router, instance)`: resolves the eight reads.
- `prepare()`, `reset()`: return every voice to Idle.
- `noteOn()`, `noteOnContinuing()`, `noteOff()`: per-voice triggers; the second copies a voice's envelope.
- `advance()`: runs every active voice, building one `Settings` per voice.
- `valueFor()`, `isPerVoice()`: the voice's level; always per voice.
- `reads`, `envelopes`, `levels`: the modulated reads, one envelope per voice, and the last level per voice.

## Source files
- `src/Modulation/Ahdsr/EnvelopeSource.h`
- `src/Modulation/Ahdsr/EnvelopeSource.cpp`
