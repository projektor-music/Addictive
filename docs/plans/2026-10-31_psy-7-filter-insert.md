# psy-7: Filter insert

⛔ Do not start until psy-6 is finished; order: psy-1 to psy-8.

Adds the harmonic filter with the effects filter's types and slopes, acting on volume and phase.

## Status

- FINISHED: all three chapters.
- Benchmark recorded: filter swept takes 6.58 % at 1 voice and 38.19 % at 8 voices; existing cases moved -17 % to +10 % on code they do not run.
- Drift: the cases live in `EffectsDspTests.cpp`, because the suite sits at its cap of 61 files.
- Drift: `InsertDescription` gained `effectiveOption` and `manualAnchor`, so the shared editor shows the slope that runs and opens the right manual page.
- Drift: a bench preset `insert_filter_lfo` carries the LFO on cutoff.
- Not covered: no lint or screenshot opens `InsertParamsEditorComponent`, so its layout is verified by eye.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Dsp/FilterResponse.h/.cpp` | New, with statics moved out of `FilterEffect`. |
| `src/Effects/Dsp/SvfCore.h/.cpp`, `OnePoleTpt.h/.cpp` | Prepared response. |
| `src/Effects/Filter/FilterEffect.h/.cpp` | Calls `FilterResponse`. |
| `src/Generate/Overtone/Inserts/FilterInsert.h/.cpp` | New. |
| `src/Generate/Overtone/Inserts/HarmonicInsertType.h/.cpp` | `Filter = 2`, count 2. |
| `src/Tests/NullTestRunner.cpp`, `tests/audio/*.json`, `tests/presets/` | Recipes. |
| `src/Manual/ManualAnchors.h`, `res/manual/harmonic-filter.md`, `contents.md` | Entries. |
| `src/Tests/UnitTests/FilterInsertTests.cpp` | New. |

## Chapter 1: Shared response

The insert must not include `EffectProcessor`, and a `tan` per harmonic per stage is the cost to avoid.

```cpp
// SvfCore, public: Coefficients and coefficientsFor() become public.
/** The response of prepared `c` at `s = j tan(pi f / fs)`. */
[[nodiscard]] static std::complex<double> response(const Coefficients& c, std::complex<double> s) noexcept;

// OnePoleTpt, public
[[nodiscard]] static double gainFor(double cutoffHz, double sampleRate) noexcept;
[[nodiscard]] static std::complex<double> response(bool highPass, double g, std::complex<double> s) noexcept;

// src/Effects/Dsp/FilterResponse.h
/** One filter setting prepared for many frequencies; pure. */
class FilterResponse
{
public:
    /** `resonance` is 0..100, and `peakGainDb` applies to Peak only. */
    FilterResponse(FilterType type, FilterSlope slope, double cutoffHz, float resonance, float peakGainDb, double sampleRate) noexcept;

    /** The exact complex response at `hz`. */
    [[nodiscard]] std::complex<double> at(double hz) const noexcept;

    /** The slopes `type` offers, shallowest first. */
    [[nodiscard]] static std::vector<FilterSlope> slopesFor(FilterType type);
    [[nodiscard]] static FilterSlope effectiveSlope(FilterType type, FilterSlope slope) noexcept;
    [[nodiscard]] static int slopeDb(FilterSlope slope) noexcept;
    [[nodiscard]] static int stageCount(FilterSlope slope) noexcept;
    [[nodiscard]] static bool usesPole(FilterSlope slope) noexcept;
    [[nodiscard]] static std::pair<SvfCore::Response, double> stageSetup(FilterType type, FilterSlope slope, int stage, float resonance);
    [[nodiscard]] static double stageGainDb(FilterSlope slope, float peakGainDb) noexcept;

private:
    std::array<SvfCore::Coefficients, 4> stages {};
    int stageTotal = 0;
    bool hasPole = false, poleHighPass = false;
    double poleGain = 0.0, sampleRate = 44100.0;
};
```

- [x] Test first: `FilterResponse::at` equals the product `displayResponseDb` computes today at 200 frequencies, for every type and slope.
- [x] Move the statics, forward `FilterEffect`'s to them, and build `displayResponseDb` on `FilterResponse`.
- [x] Run the effects unit tests and the filter null case; nothing may move.

## Chapter 2: Insert

Five generic parameters carry the five controls, and options carry type and slope.

```cpp
// src/Generate/Overtone/Inserts/FilterInsert.h
/** The effects filter as a response over each voice's harmonics, on volume and phase. */
class FilterInsert final : public HarmonicInsert
{
public:
    /** Generic parameter rows. */
    enum Parameter { Cutoff, Resonance, KeyTrack, Mix, Output };

    /** Option lanes. */
    enum Option { Type, Slope };

    /** The note cutoff is authored at, matching the effects filter's pivot. */
    static constexpr int keyTrackPivot = 60;

    /** Peak's fixed boost, since the insert has no Peak Gain control. */
    static constexpr float peakGainDb = 12.0f;

    /** Does nothing: the whole effect is per voice. */
    void apply(CookedArrays&, const InsertDepths&, const InsertParams&) const noexcept override {}

    [[nodiscard]] bool respondsPerVoice() const noexcept override { return true; }

    void applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                      VoiceResponse& response) const noexcept override;

    /** Cutoff in Hz for its `normalised` value and a voice at `note`, clamped to 20 Hz .. 0.45 x the sample rate. */
    [[nodiscard]] static double cutoffHz(float normalised, float keyTrack, double note, double sampleRate) noexcept;

    [[nodiscard]] static juce::String displayName();
    [[nodiscard]] static InsertDescription describe();

    /** The response in dB across log frequency at the pivot note; message thread. */
    static void paintPreview(juce::Graphics& g, juce::Rectangle<int> area, const DomainStateRegistry& state,
                             const InsertParams& params, int block, int generator);
};
```

| Parameter | Unit | Display | Default | Map |
|---|---|---|---|---|
| Cutoff | Hertz | 20..20000 log | 0.667 (2 kHz) | 20 × 1000^p |
| Resonance | Percent | 0..100 | 0 | linear |
| Key Track | Percent | 0..100 | 0 | linear |
| Mix | Percent | 0..100 | 1 | linear |
| Output | Decibels | -24..24 | 0.5 | linear |

- `H = (1 - mix) + mix × FilterResponse.at(hz)`.
- `gain = (1 + volumeDepth × (|H| - 1)) × output`.
- `phase = phaseDepth × arg(H) / 2π`, in cycles.
- Targets are volume and phase, with `hasExpandedEditor` true and `hasPhaseCycles` false.

- [x] Test first: Low Pass at volume 100 % matches `|H|` at 50 harmonics of C2; full mix with both depths reproduces `H`; mix 0 leaves gain 1 and phase 0; 100 % key track moves the cutoff one octave per octave; Peak boosts 12 dB at cutoff.
- [x] Skip `arg` at phase depth 0, and `abs` at volume depth 0, for cost.
- [x] Add `Type::Filter = 2`, set `libraryCount` to 2, rewrite the class comment's "exactly one effect", and add the three switch cases.
- [x] Return `InsertParamsEditorComponent` from `createEditor`.
- [x] Supply `optionChoices` in `FilterInsert.cpp`: the five type names, and `FilterResponse::slopesFor` with `slopeDb` labels for lane 1, clamping a stored slope through `effectiveSlope`.

## Chapter 3: Close

- [x] Add recipes `insert_filter` (Low Pass 24 dB at 800 Hz, C2) and `insert_filter_env` (a decaying envelope on cutoff, key track 100 %, four notes), as NEW cases in `overtone_tests.json`.
- [x] Add bench cases "filter swept, 1 voice" and "filter swept, 8 voices", with an LFO on cutoff.
- [x] Add the `harmonicFilter` anchor and the manual page, and run `ManualCoverageTests`.
- [x] Run `LayoutLintTests`, every unit test and null tests, run the screenshot suite once, check the images against the design standard, and run the benchmark with `--compare --record`.
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py`, and commit `feat(generate): harmonic filter insert`.
