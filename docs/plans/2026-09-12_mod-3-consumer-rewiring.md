# Modulation set, plan 3 — Consumer rewiring, the chunk grid and the transport

The engine stops reading parameters directly and starts reading them through the router, on the chunk
grid, so a value that is modulated is per-voice wherever it is used.

---

## Status

- **Position in the set:** plan 3 of 6, and this one is **FINISHED**.
- **Last completed:** Chapter 6, the last.
- **Next:** plan 4, the drawable LFO.
- **Drift:** plan 2 landed with three shapes worth knowing. The insert target helpers are static members
  of `ModulationTargets` rather than free functions. A `ModulatedRead` for a target with no binding --
  every `Lfo1_*` until plan 4 -- reads as zero rather than faulting. And `ModulationRouter`'s tables are
  allocated in its constructor, so a consumer may call `readFor()` before the first `prepare()`.
  Re-validate the rest against `src/` before starting.
- **Chapter 1 note:** `isPlaying` is a plain bool in JUCE's `PositionInfo`, not an optional, so it
  follows the host down rather than holding its last value the way the tempo and position do.
- **Chapter 2 notes:** the processor gained `getModulationRouter()`, since every `OvertoneEngine`
  construction site in the tests needs one -- so chapter 5's first checkbox landed here. A
  `Modulation` init needed no routing of its own: `resetScopeToDefault()` bumps each entry's
  version, which is exactly what `beginBlock()` already gates its re-read on.
- **Chapter 4 deviations:** `refreshOutputSettings()` was deleted rather than trimmed -- with volume
  per voice and mute/polarity read voicelessly in `readSample()`, nothing was left in it, and the two
  toggles became chunk-granular instead of block-granular. `DomainStateRegistry` gained
  `getRawPointer()`, a const read pointer, replacing plan 2's per-block mirror of a domain-state
  base -- the mirror was stale for any consumer that never called `beginBlock()`. The output level's
  decibel conversion goes through a one-entry cache per voice, since the plan's own snippet read the
  parameter as a gain when it is in decibels.
- **Chapter 5 finding:** no baseline needed re-approving. `overtone_tests.json` renders bit-identically
  -- every case plays ONE note, and for a single voice `(noteOut*env)*gain*sign` is the same sequence
  of multiplies whichever side of the sum the gain is applied on. `overtone_aliasing_tests.json`
  fails, as it did before this plan: its own title says it requires a hand-flipped
  `frequencyOffsetAliasingEnabled`, which is `false`.
- **Note carried from plan 2's design:** the anchor AHDSR keeps its hardwired multiply in `readSample()`; the VCA seam stays open and is not this set's work.

---

## Files to be touched

| File | What happens |
|---|---|
| `src/Core/Timing/TempoSource.h/.cpp` | Gains transport position and play state, and a test injector. |
| `src/PluginProcessor.h/.cpp` | Owns the router; builds the block context. |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | Cached pointers become `ModulatedRead`; the chunk grid drives the loop; the output multiply moves. |
| `src/Tests/UnitTests/TempoSourceTests.cpp` | Transport cases added. |
| `src/Tests/UnitTests/OvertoneEngine*Tests.cpp` | Construction sites updated; per-voice cases added. |
| `tests/audio/baselines/**` | Re-approved. |
| `docs/human-documentation/src/**` | Three docs updated. |
| `docs/conventions.md`, `docs/lessons.md` | Updated. |

---

## Chapter 1 — `TempoSource` learns the transport

Host-sync phase needs a bar position, which the cache does not currently hold.

- [x] Add to `TempoSource`, beside the existing BPM cache:

```cpp
    /**
        The last cached transport position, in quarter notes from the timeline's origin.

        Zero when no host has ever reported one, which is also a legitimate real position -- use
        isTransportPlaying() to tell a stopped transport from one sitting at the start.
    */
    [[nodiscard]] double getPpqPosition() const noexcept;

    /** Whether the host reported the transport running at the last cached position. */
    [[nodiscard]] bool isTransportPlaying() const noexcept;

    /**
        Overrides the cached transport, for a harness with no host.

        Exists because a transport-locked modulator cannot be null-tested otherwise: the render needs
        a bar position and an offline runner has no playhead to read one from. Message thread, before
        the render starts.

        @param bpm         the tempo to report.
        @param ppqPosition the position to report, in quarter notes.
        @param playing     what isTransportPlaying() should answer.
    */
    void setFixedTransport(double bpm, double ppqPosition, bool playing) noexcept;
```

- [x] Extend `setFromPlayHead()` to cache `ppqPosition` and `isPlaying` from the same `PositionInfo`, leaving each untouched when the host reports it absent — the rule the BPM cache already follows.
- [x] Make `setFromPlayHead()` a no-op once `setFixedTransport()` has been called, so a harness cannot be overwritten by a stray playhead.
- [x] Add `TempoSourceTests` cases: a host reporting no position leaves all three values alone, and a fixed transport survives a `setFromPlayHead()` call.
- [x] Run `python scripts/run_unit_tests.py --filter TempoSourceTests`.
- [x] Commit.

---

## Chapter 2 — The processor owns the router

One router, constructed after both registries and before the engine that reads it.

- [x] Add `ModulationRouter modulationRouter;` to `AddictiveAudioProcessor`, declared after `registry` and `domainState` and before `overtoneEngine`.
- [x] Pass it into `OvertoneEngine`'s constructor by reference, alongside the two registries it already takes.
- [x] Call `modulationRouter.prepare(sampleRate)` from `prepareToPlay()`, before the engine's own prepare.
- [x] Build the block context in `processBlock()`, immediately after the existing tempo cache:

```cpp
    tempoSource.setFromPlayHead(getPlayHead());

    ModulationContext context;
    context.bpm = tempoSource.getBpmOrFallback();
    context.ppqPosition = tempoSource.getPpqPosition();
    context.isPlaying = tempoSource.isTransportPlaying();
    context.samplesElapsed = samplesRendered;

    modulationRouter.beginBlock(context);
```

- [x] Add `juce::int64 samplesRendered = 0;` to the processor, reset in `prepareToPlay()` and advanced by the block length at the end of `processBlock()`.
- [x] Route `resetScopeToDefaultState()` so a `Modulation` reset also drops the router's cached assignments on its next `beginBlock()`, which the entry's version counter already reports.
- [x] Commit.

---

## Chapter 3 — The chunk grid drives the engine's loop

The engine already walks samples and dispatches MIDI, so it is what advances the router.

- [x] Add `int samplesUntilNextChunk = 0;` to `OvertoneEngine`, reset in `prepareToPlay()`.
- [x] Document at the member why the engine drives the grid rather than the processor: slicing the MIDI buffer per chunk would allocate and would be unworkable at a chunk size of one, and the engine is the only renderer today — the call moves above the engine when a second one exists.
- [x] Advance the router at the top of the sample loop, before the MIDI dispatch, so a note-on lands on a chunk whose values are current:

```cpp
        if (samplesUntilNextChunk <= 0)
        {
            const int remaining = buffer.getNumSamples() - sample;
            modulationRouter.advanceChunk(juce::jmin(Constants::modulationChunkSamples, remaining));
            samplesUntilNextChunk = Constants::modulationChunkSamples;
        }

        --samplesUntilNextChunk;
```

- [x] Keep `samplesUntilNextChunk` across blocks rather than resetting it per block, which is what anchors the grid to the render rather than to the host's buffer.
- [x] Forward `noteOn()` and `noteOff()` to the router with the voice's own index, so a per-voice source restarts the right voice.
- [x] Add the voice index to `ActiveNote` if it is not already derivable from the pool position, so a note can name itself to the router.
- [x] Commit.

---

## Chapter 4 — The engine reads through the router

Every cached parameter pointer that names a modulation target becomes a modulated read.

- [x] Replace the five tuning pointers, the output volume pointer, the three harmonic-basics pointers and the insert blocks' pointers with `ModulatedRead` members, resolved once in the constructor via `router.readFor(...)`.
- [x] Leave the eight amplitude-envelope pointers as plain `std::atomic<float>*`, because the anchor envelope's own parameters are read once per block into `Settings` and its VCA role is unchanged in this set.
- [x] Move the tuning read inside the per-voice retune path, since a modulated pitch is per-voice:

```cpp
    // Read per voice rather than once per block: a per-voice modulator makes each note's tuning its
    // own, and a value read outside the loop would apply one voice's pitch to every voice.
    const float octave = tuning.octave.valueFor(note.voiceIndex);
```

- [x] Replace the global `tuningParametersChanged()` check with a per-voice comparison of each note's freshly computed tuned frequency against the one it cached at its last retune.
- [x] Keep `ParameterConfigs::pitchUpdateStrategy` governing the cadence exactly as it does now, so `Periodic` still skips the apply side.
- [x] Move the output-volume multiply inside the voice loop and read it per voice:

```cpp
        const double voiceVolume = (double) outputVolume.valueFor(note.voiceIndex);
        output += noteOut * (double) envelopeGain * voiceVolume;
```

- [x] Delete the summed-output multiply and the comment naming its expiry, since the expiry has arrived.
- [x] Keep mute and polarity on the summed output and read them at `ModulationRouter::voicelessIndex`, stating at the site that both are oscillator-level rather than per-voice — rhythmically gating the whole oscillator is the wanted gesture, not gating one note of a chord.
- [x] Keep the mute check after the voice loop, so every envelope still advances and unmuting resumes what is actually playing.
- [x] Update `refreshOutputSettings()` so it no longer caches a block-constant volume.
- [x] Commit.

---

## Chapter 5 — Tests and baselines

Moving a multiply changes float rounding, so the baselines are re-approved rather than assumed intact.

- [x] Update every `OvertoneEngine*Tests` construction site for the new constructor parameter.
- [x] Add an `OvertoneEngineVoiceTests` case: with a per-voice modulator on `Osc1_OutputVolume`, two simultaneous notes render at different levels.
- [x] Add an `OvertoneEnginePitchTests` case: a per-voice modulator on `Osc1_CoarsePitch` detunes one note without moving the other.
- [x] Re-run `python scripts/run_unit_tests.py` in full.
- [x] Run `python scripts/run_null_tests.py --details` and read the differences before approving anything.
- [x] Confirm each difference is the expected rounding change from the moved multiply and nothing else, then run `python scripts/run_null_tests.py --approve`.
- [x] Commit the re-approved baselines separately from the code, so the diff that changed the audio is readable on its own.

---

## Chapter 6 — Documentation

- [x] Update `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`: the per-oscillator scalar shortcut has expired for output volume, and the tuning read is per-voice now.
- [x] Update `docs/human-documentation/src/Core/Timing/TempoSource.md` with the transport fields and why the fixed-transport injector exists.
- [x] Update `docs/human-documentation/src/Modulation/ModulationRouter.md` with the engine-drives-the-grid arrangement and the condition that moves it.
- [x] Amend the conventions entry "A per-oscillator scalar may be applied to the summed output — only while it is unmodulated": record that output volume has now left the shortcut, and that mute and polarity remain in it as oscillator-level values read voicelessly.
- [x] Add a `docs/lessons.md` entry via `python scripts/manage_lessons.py` recording that the chunk grid must be anchored to a render counter rather than reset per block, or renders stop being buffer-size independent.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`.
- [x] Commit.
