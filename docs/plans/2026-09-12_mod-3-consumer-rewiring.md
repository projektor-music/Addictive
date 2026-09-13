# Modulation set, plan 3 — Consumer rewiring, the chunk grid and the transport

The engine stops reading parameters directly and starts reading them through the router, on the chunk
grid, so a value that is modulated is per-voice wherever it is used.

---

## Status

- **Position in the set:** plan 3 of 6, next up; plans 1 and 2 are finished.
- **Last completed:** nothing.
- **Next:** Chapter 1.
- **Drift:** plan 2 landed with three shapes worth knowing. The insert target helpers are static members
  of `ModulationTargets` rather than free functions. A `ModulatedRead` for a target with no binding --
  every `Lfo1_*` until plan 4 -- reads as zero rather than faulting. And `ModulationRouter`'s tables are
  allocated in its constructor, so a consumer may call `readFor()` before the first `prepare()`.
  Re-validate the rest against `src/` before starting.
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

- [ ] Add to `TempoSource`, beside the existing BPM cache:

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

- [ ] Extend `setFromPlayHead()` to cache `ppqPosition` and `isPlaying` from the same `PositionInfo`, leaving each untouched when the host reports it absent — the rule the BPM cache already follows.
- [ ] Make `setFromPlayHead()` a no-op once `setFixedTransport()` has been called, so a harness cannot be overwritten by a stray playhead.
- [ ] Add `TempoSourceTests` cases: a host reporting no position leaves all three values alone, and a fixed transport survives a `setFromPlayHead()` call.
- [ ] Run `python scripts/run_unit_tests.py --filter TempoSourceTests`.
- [ ] Commit.

---

## Chapter 2 — The processor owns the router

One router, constructed after both registries and before the engine that reads it.

- [ ] Add `ModulationRouter modulationRouter;` to `AddictiveAudioProcessor`, declared after `registry` and `domainState` and before `overtoneEngine`.
- [ ] Pass it into `OvertoneEngine`'s constructor by reference, alongside the two registries it already takes.
- [ ] Call `modulationRouter.prepare(sampleRate)` from `prepareToPlay()`, before the engine's own prepare.
- [ ] Build the block context in `processBlock()`, immediately after the existing tempo cache:

```cpp
    tempoSource.setFromPlayHead(getPlayHead());

    ModulationContext context;
    context.bpm = tempoSource.getBpmOrFallback();
    context.ppqPosition = tempoSource.getPpqPosition();
    context.isPlaying = tempoSource.isTransportPlaying();
    context.samplesElapsed = samplesRendered;

    modulationRouter.beginBlock(context);
```

- [ ] Add `juce::int64 samplesRendered = 0;` to the processor, reset in `prepareToPlay()` and advanced by the block length at the end of `processBlock()`.
- [ ] Route `resetScopeToDefaultState()` so a `Modulation` reset also drops the router's cached assignments on its next `beginBlock()`, which the entry's version counter already reports.
- [ ] Commit.

---

## Chapter 3 — The chunk grid drives the engine's loop

The engine already walks samples and dispatches MIDI, so it is what advances the router.

- [ ] Add `int samplesUntilNextChunk = 0;` to `OvertoneEngine`, reset in `prepareToPlay()`.
- [ ] Document at the member why the engine drives the grid rather than the processor: slicing the MIDI buffer per chunk would allocate and would be unworkable at a chunk size of one, and the engine is the only renderer today — the call moves above the engine when a second one exists.
- [ ] Advance the router at the top of the sample loop, before the MIDI dispatch, so a note-on lands on a chunk whose values are current:

```cpp
        if (samplesUntilNextChunk <= 0)
        {
            const int remaining = buffer.getNumSamples() - sample;
            modulationRouter.advanceChunk(juce::jmin(Constants::modulationChunkSamples, remaining));
            samplesUntilNextChunk = Constants::modulationChunkSamples;
        }

        --samplesUntilNextChunk;
```

- [ ] Keep `samplesUntilNextChunk` across blocks rather than resetting it per block, which is what anchors the grid to the render rather than to the host's buffer.
- [ ] Forward `noteOn()` and `noteOff()` to the router with the voice's own index, so a per-voice source restarts the right voice.
- [ ] Add the voice index to `ActiveNote` if it is not already derivable from the pool position, so a note can name itself to the router.
- [ ] Commit.

---

## Chapter 4 — The engine reads through the router

Every cached parameter pointer that names a modulation target becomes a modulated read.

- [ ] Replace the five tuning pointers, the output volume pointer, the three harmonic-basics pointers and the insert blocks' pointers with `ModulatedRead` members, resolved once in the constructor via `router.readFor(...)`.
- [ ] Leave the eight amplitude-envelope pointers as plain `std::atomic<float>*`, because the anchor envelope's own parameters are read once per block into `Settings` and its VCA role is unchanged in this set.
- [ ] Move the tuning read inside the per-voice retune path, since a modulated pitch is per-voice:

```cpp
    // Read per voice rather than once per block: a per-voice modulator makes each note's tuning its
    // own, and a value read outside the loop would apply one voice's pitch to every voice.
    const float octave = tuning.octave.valueFor(note.voiceIndex);
```

- [ ] Replace the global `tuningParametersChanged()` check with a per-voice comparison of each note's freshly computed tuned frequency against the one it cached at its last retune.
- [ ] Keep `ParameterConfigs::pitchUpdateStrategy` governing the cadence exactly as it does now, so `Periodic` still skips the apply side.
- [ ] Move the output-volume multiply inside the voice loop and read it per voice:

```cpp
        const double voiceVolume = (double) outputVolume.valueFor(note.voiceIndex);
        output += noteOut * (double) envelopeGain * voiceVolume;
```

- [ ] Delete the summed-output multiply and the comment naming its expiry, since the expiry has arrived.
- [ ] Keep mute and polarity on the summed output and read them at `ModulationRouter::voicelessIndex`, stating at the site that both are oscillator-level rather than per-voice — rhythmically gating the whole oscillator is the wanted gesture, not gating one note of a chord.
- [ ] Keep the mute check after the voice loop, so every envelope still advances and unmuting resumes what is actually playing.
- [ ] Update `refreshOutputSettings()` so it no longer caches a block-constant volume.
- [ ] Commit.

---

## Chapter 5 — Tests and baselines

Moving a multiply changes float rounding, so the baselines are re-approved rather than assumed intact.

- [ ] Update every `OvertoneEngine*Tests` construction site for the new constructor parameter.
- [ ] Add an `OvertoneEngineVoiceTests` case: with a per-voice modulator on `Osc1_OutputVolume`, two simultaneous notes render at different levels.
- [ ] Add an `OvertoneEnginePitchTests` case: a per-voice modulator on `Osc1_CoarsePitch` detunes one note without moving the other.
- [ ] Re-run `python scripts/run_unit_tests.py` in full.
- [ ] Run `python scripts/run_null_tests.py --details` and read the differences before approving anything.
- [ ] Confirm each difference is the expected rounding change from the moved multiply and nothing else, then run `python scripts/run_null_tests.py --approve`.
- [ ] Commit the re-approved baselines separately from the code, so the diff that changed the audio is readable on its own.

---

## Chapter 6 — Documentation

- [ ] Update `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`: the per-oscillator scalar shortcut has expired for output volume, and the tuning read is per-voice now.
- [ ] Update `docs/human-documentation/src/Core/Timing/TempoSource.md` with the transport fields and why the fixed-transport injector exists.
- [ ] Update `docs/human-documentation/src/Modulation/ModulationRouter.md` with the engine-drives-the-grid arrangement and the condition that moves it.
- [ ] Amend the conventions entry "A per-oscillator scalar may be applied to the summed output — only while it is unmodulated": record that output volume has now left the shortcut, and that mute and polarity remain in it as oscillator-level values read voicelessly.
- [ ] Add a `docs/lessons.md` entry via `python scripts/manage_lessons.py` recording that the chunk grid must be anchored to a render counter rather than reset per block, or renders stop being buffer-size independent.
- [ ] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`.
- [ ] Commit.
