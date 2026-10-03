# Round 5 — Legato with more than one voice

Legato stops being mono-only: with several voices, a new note played while others are held takes over
the newest held voice's running amp envelope and modulators, so notes triggered at different moments
move in sync.

## Status

- Last completed: chapter 2 (the plan is finished; the voice test sets a 500 ms attack so a restarted envelope reads below a climbing one).
- Next: round-6, `2026-10-03_round-6-lfo-envelope-trigger.md`.
- Drift: none known.

## Decisions

- The developer's reason: modulations between notes played at the same time stay in sync even when the notes were triggered at different moments.
- The amp envelope carries over too (the developer's call): a continued voice enters at the held voice's stage and level, with no new attack.
- The state is taken from the most recently started voice that is still held; with no key held a note starts fresh.
- Mono legato is unchanged: the one voice still moves rather than a second starting.
- The Legato button is enabled at every voice count.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationSource.h` | `noteOnContinuing()` |
| `src/Modulation/ModulationRouter.h` / `.cpp` | Forwards it |
| `src/Modulation/Lfo/LfoOscillator.h` / `.cpp` | Copies a phase |
| `src/Modulation/ModWheel/ModWheelSource.h` / `.cpp` | No-op |
| `src/Modulation/Ahdsr/AmpEnvelopeSource.h` / `.cpp` | No-op |
| `src/Tests/FixedModulationSource.h`, `src/Tests/UnitTests/ModulationRouterTests.cpp` | No-ops for the test sources |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Poly legato start |
| `src/Keyboard/VoiceSectionComponent.h` / `.cpp` | Legato always enabled |
| `src/Core/Parameters/DomainStateConfigs.h` | `legatoID`'s doc line |
| `src/Tests/UnitTests/LfoOscillatorTests.cpp`, `OvertoneEngineVoiceTests.cpp` | One case each |
| `docs/plugin-vision.md`, `docs/glossary.md`, `docs/human-documentation/` | Legato's meaning |

## 1. Sources can continue another voice

- [x] Add to `ModulationSource`, after `noteOn()`:

```cpp
    /**
        `voice` was triggered in legato: it takes over `fromVoice`'s running state instead of restarting.

        A shared source may ignore it. `voice` and `fromVoice` may be equal, which changes nothing.
    */
    virtual void noteOnContinuing(int voice, int fromVoice) = 0;
```

- [x] Add to `ModulationRouter`, audio thread, after `noteOn()`: `/** Forwards to every source and records `voice` as the last triggered, like noteOn(). */ void noteOnContinuing(int voice, int fromVoice);`, implemented like `noteOn()` but calling `source->noteOnContinuing(voice, fromVoice)`.
- [x] Override it in `LfoOscillator` (`/** Copies `fromVoice`'s phase to `voice`, so the two read the same point of the cycle. */`), guarding both indices with `juce::isPositiveAndBelow(..., Constants::maxVoices)`.
- [x] Override it as a documented no-op in `ModWheelSource` ("a wheel has no notes"), `AmpEnvelopeSource` ("the engine copies the envelope itself"), `FixedModulationSource` and `ModulationRouterTests`' `ContextRecordingSource`.
- [x] Write the test first in `LfoOscillatorTests.cpp` (rule 1: a state-machine transition): in Note mode, `noteOn(0)`, advance 4410 samples, `noteOnContinuing(1, 0)`, then `expectEquals(lfo.getPhase(1), lfo.getPhase(0))` before and after another advance.
- [x] Run the unit tests; commit `feat(modulation): a source can continue another voice's state`; tick; update Status.

## 2. The engine starts a continued voice

- [x] Add to `OvertoneEngine.h`, private:

```cpp
    /** Whether the Legato switch is on, at any voice count. */
    [[nodiscard]] bool legatoOn() const noexcept;

    /** The held, sounding voice started most recently, or -1 when no key is held. */
    [[nodiscard]] int mostRecentHeldVoice() const noexcept;
```

- [x] Rewrite `monoLegato()` as `voiceLimit() == 1 && legatoOn()`.
- [x] Change `startNote()` to `void startNote(int noteNumber, float velocity, int continueFromVoice = -1);` documented as "`continueFromVoice`, when not -1, is the voice whose envelope and modulators this note takes over".
- [x] In `startNote()`, copy `activeNotes[continueFromVoice].envelope` into a local `std::optional<AhdsrEnvelope>` before `allocateNote()`, since the slot taken may be that voice.
- [x] Where `startNote()` now calls `router.noteOn(voice)` and starts the envelope, call `router.noteOnContinuing(voice, continueFromVoice)` and assign the copied envelope instead when one was copied.
- [x] In `noteOn()`, after the mono-legato branch, pass `voiceLimit() > 1 && legatoOn() ? mostRecentHeldVoice() : -1` as the third argument; compute it before `startNote()` takes a slot.
- [x] Write the test first in `OvertoneEngineVoiceTests.cpp` (rule 1: a state-machine transition): an `OvertoneEngine` built over an `AddictiveAudioProcessor`'s registries and router as the file's other cases build one, voice count 8, legato on, note 60 at block 0, four 512-sample blocks, note 64 at the next block's sample 0; after that block `engine.getAmpEnvelopeSource().valueFor(1)` equals `valueFor(0)`, and with legato off it does not.
- [x] In `VoiceSectionComponent::refreshFromState()`, delete the two lines that disable and dim Legato, and the `mono` local; update the class comment and `refreshFromState()`'s doc line.
- [x] Change `legatoID`'s doc line in `DomainStateConfigs.h` to "Whether a new note continues the running envelope and modulations instead of retriggering them."
- [x] Update `docs/plugin-vision.md` §4.7's Legato bullet and §7's mono bullet, and `docs/glossary.md`'s **Legato** entry, to the poly meaning and the developer's reason.
- [x] Run the unit tests and the null tests; commit `feat(engine): legato with more than one voice`; tick; update Status.
- [x] Update every `docs/human-documentation/` file mirroring a source file this plan changed.
