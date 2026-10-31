# gm-8: Mixer strips

⛔ Do not start until gm-7 is finished; order: gm-1 to gm-12.

Adds eight per-voice channel strips under the matrix.

Design: `docs/plugin-vision.md` §4.2 "Mixer strips and the patcher".

## Status

- **Finished** 2026-10-31.
- Last completed: chapter 3.
- Next: nothing in this plan.
- Drift: the processor gained `getGeneratorBank()` to reach `takePeak`; `writeSegment` lost its `const` to publish peaks; the neutral width has its own loop in `finishVoice()`.
- Null tests: every baselined case passes except the aliasing case, which needs its hand flip; cases with no approved baseline report NEW.
- Screenshot: `MixTab` baseline approved.
- Benchmark `--compare`: #0 0.54% (+59.7%), #1 1.68% (+26.1%), #2 7.39% (+27.7%), #3 0.56% (+42.5%), #4 7.15% (+20.9%), #5 11.24% (no baseline).

## Files to be touched

| File | Change |
|---|---|
| `src/Mix/MixerEngine.h/.cpp` | Strip stage, solo, meters. |
| `src/Mix/UI/ChannelStripComponent.h/.cpp` | New. |
| `src/Mix/UI/ChannelStripConfig.h` | New. |
| `src/Mix/UI/MixTabComponent.h/.cpp` | Holds the strips. |
| `src/Graphics/Configs/*` | Keys. |
| `res/manual/` | Channel strip entries. |
| `src/Tests/UnitTests/MixerEngineTests.cpp` | Strip arithmetic. |

## Layout spec

Sizes at 1300 × 700, in the 153 left under the matrix.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Strip row | full width × 141 | 12 above | 4 sides | | |
| Strip | 153 × 141 | 4 between | 4 | | |
| Title | 137 × 16 | | 4 | 11 | "Channel 1" |
| Knob label | 44 × 12 | 2 above | 0 | 10 | "Volume", "Pan", "Width" |
| Knob | 40 × 40, centred in each 44 column at 45 pitch | | | | |
| Readout | 44 × 14 | | 0 | 10 mono | "-60.0", "L100", "200" |
| Mute, Solo | 66 × 20 each | 4 between, 4 above | 4 | 10 | "Mute", "Solo" |
| Meter | 6 wide, full content height, right edge | 2 left | | | |

- Sum across a strip: 4 + 137 content + 2 + 6 + 4 = 153, and the content holds three 44 boxes at 45 pitch (134) or two 66 buttons with their gap (136).
- Sum down: 4 + 16 + 2 + 12 + 40 + 14 + 4 + 20 + 4 = 116 of 141; the 25 left falls under the title.
- Sum across the row: 8 × 153 + 7 × 4 = 1252 of 1288, with the strips flexing to the remainder.
- "-60.0" is 25 wide at 10 px mono and fits its 44 box.

## Chapter 1: DSP

A voice's mono channel becomes stereo through width and pan, per voice.

```cpp
// MixerEngine, public
/** Peak of channel `channel` since the last call; message thread. */
[[nodiscard]] float takePeak(int channel) noexcept;

/** The left and right gains of `pan`, -1..1: a balance law, exactly 1 at the centre. */
[[nodiscard]] static std::pair<float, float> balanceGains(float pan) noexcept
{
    return { juce::jmin(1.0f, 1.0f - pan), juce::jmin(1.0f, 1.0f + pan) };
}

/** Applies `width`, 0..2, to a stereo pair in place, mid and side, exactly unchanged at 1. */
static void applyWidth(double& left, double& right, double width) noexcept;

/** Whether channel `channel` sounds, given its mute, its solo and whether any solo is on. */
[[nodiscard]] static bool channelSounds(bool muted, bool soloed, bool anySolo) noexcept
{
    return ! muted && (soloed || ! anySolo);
}
```

- [x] Write the tests first in `MixerEngineTests`, rule 1 DSP: centre pan is exactly unity; width 1 leaves samples bit-identical; width 0 sums to mono; two solos both sound and others stop; mute beats solo; 0 dB volume is bit-identical.
- [x] Add per-channel `ModulatedRead`s for volume, pan and width, read per voice, and mute and solo read voicelessly, all per segment.
- [x] In `finishVoice()`, apply gain, width, then pan to `channelLeft/Right` before adding to the bus.
- [x] Convert volume through `Decibels::decibelsToGain(db, -60.0f)`, so −60 dB is silence, with a one-entry cache per voice and channel.
- [x] Publish peaks through relaxed atomics per segment.
- [x] Run null tests; nothing may move at defaults.

## Chapter 2: Strip

```cpp
// src/Mix/UI/ChannelStripComponent.h
/** One mixer channel's controls and meter. Message thread. */
class ChannelStripComponent final : public BaseComponent, private juce::Timer
{
public:
    /** `peak` reads this channel's level; every reference must outlive this. */
    ChannelStripComponent(ConfigKeys::ChannelStripType key, int channel, ParameterRegistry& registry,
                          DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                          ModulationUiState* modulation, std::function<float()> peak);

    /** Stops the meter timer. */
    ~ChannelStripComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    /** 30 Hz: decays the meter and repaints it. */
    void timerCallback() override;

    std::function<float()> peak;
    float meterLevel = 0.0f;
};
```

- [x] Build it from `KnobComponent` and `TextLabelDraggableComponent`, as `OutputSectionComponent` builds its level.
- [x] Toggle Mute and Solo through domain state with `Modulatable` wired to `channelTarget()`.
- [x] Add eight strips to `MixTabComponent`, passing `MixerEngine::takePeak` from the processor.

## Chapter 3: Close

Screens are verified by eye: not testable beyond chapter 1.

- [x] Add manual entries with `ManualAnchors`, and run `ManualCoverageTests`.
- [x] Run `LayoutLintTests` and every unit test, run the screenshot suite once, and check the images against the design standard.
- [x] Run the benchmark with `--compare` and record it in Status.
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py`, and commit `feat(mix): eight channel strips`.
