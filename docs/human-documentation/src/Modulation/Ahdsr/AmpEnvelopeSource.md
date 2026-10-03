# AmpEnvelopeSource

## Related docs

- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md)
- [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md)

## Role

The anchor amplitude envelope as a per-voice modulation source, holding each voice's level for the router.

## Design reasoning

- The engine owns the source because it owns the per-voice envelopes; the processor only registers it.
- It holds levels rather than running envelopes, so its note calls and `advance()` are no-ops.
- The engine publishes each voice's level once per modulation chunk, just before the router advances, so a read is one chunk stale, the latency the LFO already accepts.

## History & evolution

- 2026-10-03: created because the amp envelope's chip could be assigned but drove nothing, since `ModulationSourceId::AmpEnv` was never registered with the router.

## Reference

- `prepare(double)` — calls `reset()`.
- `reset()` — sets every voice's level to zero.
- `noteOn(int)` / `noteOff(int)` — no-ops; the engine restarts and releases the envelope itself.
- `advance(int, const ModulationContext&)` — no-op; levels arrive through `publish()`.
- `valueFor(int)` — the voice's last published level, zero out of range.
- `isPerVoice()` — always true.
- `publish(int, float)` — records a voice's level, ignored out of range.
- `levels` — one level per voice, `Constants::maxVoices` long.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AmpEnvelopeSource.h`](src/Modulation/Ahdsr/AmpEnvelopeSource.h)
- [`src/Modulation/Ahdsr/AmpEnvelopeSource.cpp`](src/Modulation/Ahdsr/AmpEnvelopeSource.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/ModulationSource.h`](src/Modulation/ModulationSource.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)

## noteOnContinuing() (2026-10-03)

A no-op, because the engine copies the envelope itself.
