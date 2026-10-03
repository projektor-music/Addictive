# Round 1 — The amp envelope as a modulation source

The amp envelope's chip can be armed and assigned, but nothing it drives moves, because
`ModulationSourceId::AmpEnv` is never registered with the router (`PluginProcessor.cpp` registers only
`Lfo1` and `ModWheel`).

## Status

- **Active plan** of the seven-plan set `2026-10-03_round-1` … `round-7`; run them in order.
- Last completed: chapter 1 (the plan is finished).
- Next: round-2, `2026-10-03_round-2-small-fixes.md`.
- Drift: none known.

## Decisions

- The engine owns the source because it owns the per-voice envelopes; the processor registers it.
- The engine publishes each voice's envelope level once per modulation chunk, just before
  `router.advanceChunk()`, so a read is one chunk (32 samples) stale, the same latency the LFO accepts.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Ahdsr/AmpEnvelopeSource.h` / `.cpp` | New: the source |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Owns and publishes into the source |
| `src/PluginProcessor.cpp` | Registers it as `AmpEnv` |
| `src/Tests/UnitTests/ModulationRouterTests.cpp` | Reported-bug case |
| `docs/structure.md`, `docs/human-documentation/` | New file entries |

## 1. The source and its registration

One commit: the source, the engine publishing into it, the registration, and its test.

- [x] Create the pair with `python scripts/new_file.py --name AmpEnvelopeSource --type cpp --dest src/Modulation/Ahdsr`.
- [x] Declare it exactly as below in `AmpEnvelopeSource.h`.

```cpp
#pragma once

#include <JuceHeader.h>

#include <array>

#include "Core/Util/Constants.h"
#include "Modulation/ModulationSource.h"

/**
    The anchor amplitude envelope as a modulation source: each voice's current envelope level.

    The engine runs the envelopes and pushes their levels in with publish(); this class only holds them
    for the router, so it restarts nothing on a note-on.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.
*/
class AmpEnvelopeSource  : public ModulationSource
{
public:
    /** Sets every voice's level to zero. */
    void prepare(double sampleRate) override;

    /** Sets every voice's level to zero. */
    void reset() override;

    /** Does nothing: the engine restarts the envelope itself. */
    void noteOn(int voice) override;

    /** Does nothing: the engine releases the envelope itself. */
    void noteOff(int voice) override;

    /** Does nothing: the levels arrive through publish(). */
    void advance(int samples, const ModulationContext& context) override;

    /** `voice`'s last published level, 0..1; zero for a voice out of range. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** Always true: every voice has its own envelope. */
    [[nodiscard]] bool isPerVoice() const noexcept override { return true; }

    /** Records `voice`'s current envelope level; ignored for a voice out of range. */
    void publish(int voice, float level) noexcept;

private:
    std::array<float, Constants::maxVoices> levels {};
};
```

- [x] Implement it in `AmpEnvelopeSource.cpp`: `prepare()` calls `reset()`, `reset()` fills `levels` with 0, the three no-ops are `juce::ignoreUnused`, and `valueFor()`/`publish()` guard with `juce::isPositiveAndBelow(voice, Constants::maxVoices)`.
- [x] In `OvertoneEngine.h` add `#include "Modulation/Ahdsr/AmpEnvelopeSource.h"`, a private member `AmpEnvelopeSource ampEnvelopeSource;`, and this public accessor:

```cpp
    /** The source the anchor envelope's levels are published to, for the processor to register. */
    [[nodiscard]] AmpEnvelopeSource& getAmpEnvelopeSource() noexcept { return ampEnvelopeSource; }
```

- [x] In `OvertoneEngine::processBlock()`, immediately before `router.advanceChunk(chunkLength);`, publish every slot's level:

```cpp
            // Before the router reads its sources, so this chunk's rows see the envelopes as they stand.
            for (const auto& note : activeNotes)
                ampEnvelopeSource.publish(note.voiceIndex, note.isActive ? note.envelope.getLevel() : 0.0f);
```

- [x] In the `AddictiveAudioProcessor` constructor body add `modulationRouter.addSource(ModulationSourceId::AmpEnv, overtoneEngine.getAmpEnvelopeSource());` beside the other two registrations.
- [x] Write the test first, in `ModulationRouterTests.cpp` (rule 1: a reported bug), as `beginTest("the amp envelope drives an assignment")`: build an `AddictiveAudioProcessor`, `prepareToPlay(44100.0, 512)`, `getModulationRouter().assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 0.5f, false)`, run `processBlock` with a 512-sample stereo buffer and a MIDI buffer holding a note-on for 60 at sample 0, then two more empty blocks, and `expect(router.publishedValue(ModTarget::Osc1_Cent) > 0.0f)`.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_null_tests.py`; both pass unchanged.
- [x] Add `AmpEnvelopeSource.h/.cpp` under `Modulation/Ahdsr/` in `docs/structure.md`, and write its mirrored doc in `docs/human-documentation/`.
- [x] Commit `fix(modulation): register the amp envelope as a modulation source`, tick, update Status.
