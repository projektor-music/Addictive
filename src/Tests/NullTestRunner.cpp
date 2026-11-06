/*
  ==============================================================================

    NullTestRunner.cpp
    Created: 5 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include "NullTestRunner.h"

#include <algorithm>
#include <cmath>

#include "Effects/Dsp/FilterResponse.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"
#include "PluginProcessor.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/MixConfigs.h"
#include "Core/Parameters/DelayTimeMapping.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Serialization/PresetSerializer.h"
#include "Modulation/Lfo/LfoTiming.h"
#include "Modulation/ModulatorRoster.h"
#include "Modulation/ModulationTargets.h"
#include "RenderFixture.h"

namespace
{
    // Placeholder threshold, never calibrated: picked before this harness had any real
    // regressions to measure against, so it is a guess at what "audibly identical" costs in RMS.
    // Revisit once a genuine regression has been caught (or missed) by it.
    constexpr double failThresholdRms = 0.0001;
}

//==============================================================================

namespace
{
    /**
        The depth every LFO fixture assigns onto coarse pitch.

        Small enough that the render stays one recognisable note and large enough that a baseline
        diff is unmistakable when the modulation path moves -- a fixture whose modulation is inaudible
        proves nothing a flat render would not.
    */
    constexpr float lfoFixtureDepth = 0.1f;
}

//==============================================================================

std::vector<NullTestRunner::TestCase> NullTestRunner::loadTestCases(const juce::File& file)
{
    std::vector<TestCase> cases;

    const auto json = juce::JSON::parse(file);
    const auto* testsArray = json.getProperty("tests", {}).getArray();
    if (testsArray == nullptr)
        return cases;

    // Paths in the test-case JSON (e.g. "tests/presets/init_overtone.xml") are resolved against
    // the current working directory, matching the project-root-relative convention
    // scripts/run_screenshot_tests.py already establishes for Addictive_Tests.exe invocations --
    // not relative to the JSON file's own folder.
    const auto root = juce::File::getCurrentWorkingDirectory();

    for (const auto& entry : *testsArray)
    {
        TestCase testCase;
        testCase.name = entry.getProperty("name", "").toString();
        testCase.preset = root.getChildFile(entry.getProperty("preset", "").toString());
        testCase.settings = root.getChildFile(entry.getProperty("settings", "").toString());
        testCase.note = (int) entry.getProperty("note", 60);

        // An array when a case names one, and left empty otherwise -- the renderer is what decides
        // that empty means "just `note`", so the two spellings cannot disagree here.
        if (const auto* noteArray = entry.getProperty("notes", {}).getArray())
            for (const auto& value : *noteArray)
                testCase.notes.push_back((int) value);

        testCase.noteIntervalMs = (double) entry.getProperty("noteIntervalMs", 0.0);
        testCase.noteLengthMs = (double) entry.getProperty("noteLengthMs", 0.0);
        testCase.bpm = (double) entry.getProperty("bpm", 120.0);
        testCase.ppqPosition = (double) entry.getProperty("ppqPosition", 0.0);
        testCase.playing = (bool) entry.getProperty("playing", true);
        testCase.duration = (double) entry.getProperty("duration", 1.0);
        testCase.sampleRate = (double) entry.getProperty("sampleRate", 44100.0);

        const auto diffWindow = entry.getProperty("diffWindowSize", "auto");
        testCase.diffWindowSize = diffWindow.isString() ? 0 : (int) diffWindow;

        testCase.baseline = root.getChildFile(entry.getProperty("baseline", "").toString());

        cases.push_back(testCase);
    }

    return cases;
}

//==============================================================================

juce::AudioBuffer<float> NullTestRunner::render(const TestCase& testCase)
{
    AddictiveAudioProcessor processor;
    RenderFixture::prepare(processor, testCase.preset, testCase.settings, testCase.bpm, testCase.ppqPosition,
                           testCase.playing, testCase.sampleRate, renderBlockSize);

    // Advanced per block below, because a real host reports a moving bar position.
    double ppqPosition = testCase.ppqPosition;

    const int totalSamples = (int) std::llround(testCase.duration * testCase.sampleRate);
    juce::AudioBuffer<float> output(2, totalSamples);
    output.clear();

    bool noteStarted = false;
    int written = 0;
    while (written < totalSamples)
    {
        const int thisBlock = std::min(renderBlockSize, totalSamples - written);
        juce::AudioBuffer<float> block(2, thisBlock);
        block.clear();

        juce::MidiBuffer midi;

        if (testCase.noteIntervalMs > 0.0)
        {
            // Spaced notes land on their own samples, wherever the blocks fall.
            const auto samplesOf = [&testCase](const double ms) { return (int) std::llround(ms * testCase.sampleRate / 1000.0); };

            for (size_t index = 0; index < testCase.notes.size(); ++index)
            {
                const int on = samplesOf(testCase.noteIntervalMs * (double) index);
                const int off = on + samplesOf(testCase.noteLengthMs);

                if (on >= written && on < written + thisBlock)
                    midi.addEvent(juce::MidiMessage::noteOn(1, testCase.notes[index], (juce::uint8) 100), on - written);

                if (testCase.noteLengthMs > 0.0 && off >= written && off < written + thisBlock)
                    midi.addEvent(juce::MidiMessage::noteOff(1, testCase.notes[index]), off - written);
            }

            noteStarted = true;
        }

        if (!noteStarted)
        {
            // Every note at sample zero of the first block, so a chord's voices are triggered
            // together -- which is the case a per-voice modulator has to be rendered against, since
            // voices started apart would diverge for a reason the fixture never named.
            if (testCase.notes.empty())
            {
                midi.addEvent(juce::MidiMessage::noteOn(1, testCase.note, (juce::uint8) 100), 0);
            }
            else
            {
                for (const int note : testCase.notes)
                    midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 100), 0);
            }

            noteStarted = true;
        }

        // Re-asserted per block with the position moved on, because a real host reports a MOVING bar
        // position: set once, a transport-locked modulator renders frozen at one phase.
        processor.getTempoSource().setFixedTransport(testCase.bpm, ppqPosition, testCase.playing);

        processor.processBlock(block, midi);

        ppqPosition += (double) thisBlock / testCase.sampleRate * testCase.bpm / 60.0;

        for (int ch = 0; ch < output.getNumChannels(); ++ch)
            output.copyFrom(ch, written, block, ch, 0, thisBlock);

        written += thisBlock;
    }

    return output;
}

//==============================================================================

juce::AudioBuffer<float> NullTestRunner::loadWav(const juce::File& file, double& outSampleRate)
{
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatReader> reader(
        wavFormat.createReaderFor(new juce::FileInputStream(file), true));

    if (reader == nullptr)
    {
        outSampleRate = 0.0;
        return {};
    }

    outSampleRate = reader->sampleRate;
    juce::AudioBuffer<float> buffer((int) reader->numChannels, (int) reader->lengthInSamples);
    reader->read(&buffer, 0, (int) reader->lengthInSamples, 0, true, true);
    return buffer;
}

bool NullTestRunner::writeWav(const juce::AudioBuffer<float>& buffer, double sampleRate, const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();

    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
    if (stream == nullptr)
        return false;

    juce::WavAudioFormat wavFormat;
    // 32-bit float, not 16-bit int: OvertoneEngine's raw summed-harmonic output regularly
    // exceeds +/-1.0 (confirmed while capturing this harness's first baselines -- peaks around
    // 1.23 for the default preset, which is itself a known open question about the engine's
    // output gain, not something this harness should paper over). A 16-bit int WAV would silently hard-clip
    // the baseline to +/-1.0, permanently losing the true magnitude and making every future
    // comparison against a fresh (unclipped) render mismatch by a small but fully deterministic
    // amount. Float storage keeps the baseline lossless regardless of how hot the engine runs.
    const auto options = juce::AudioFormatWriterOptions()
        .withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint)
        .withSampleRate(sampleRate)
        .withNumChannels(buffer.getNumChannels())
        .withBitsPerSample(32);

    // On success, createWriterFor takes ownership of `stream` (sets it to nullptr) and the
    // returned writer owns it instead; on failure `stream` is left untouched for us to clean up.
    std::unique_ptr<juce::AudioFormatWriter> writer(wavFormat.createWriterFor(stream, options));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

//==============================================================================

double NullTestRunner::rmsDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    const int channels = std::min(a.getNumChannels(), b.getNumChannels());
    const int samples = std::min(a.getNumSamples(), b.getNumSamples());

    double sumSquares = 0.0;
    juce::int64 count = 0;

    for (int ch = 0; ch < channels; ++ch)
    {
        const float* pa = a.getReadPointer(ch);
        const float* pb = b.getReadPointer(ch);
        for (int i = 0; i < samples; ++i)
        {
            const double diff = (double) pa[i] - (double) pb[i];
            sumSquares += diff * diff;
            ++count;
        }
    }

    return count == 0 ? 0.0 : std::sqrt(sumSquares / (double) count);
}

std::vector<NullTestRunner::WindowDiff> NullTestRunner::worstWindows(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, const int windowSize)
{
    const int channels = std::min(a.getNumChannels(), b.getNumChannels());
    const int samples = std::min(a.getNumSamples(), b.getNumSamples());
    const int numWindows = windowSize > 0 ? (samples + windowSize - 1) / windowSize : 0;

    std::vector<WindowDiff> windows;
    windows.reserve((size_t) numWindows);

    for (int w = 0; w < numWindows; ++w)
    {
        const int start = w * windowSize;
        const int end = std::min(start + windowSize, samples);
        double peak = 0.0;

        for (int ch = 0; ch < channels; ++ch)
        {
            const float* pa = a.getReadPointer(ch);
            const float* pb = b.getReadPointer(ch);
            for (int i = start; i < end; ++i)
                peak = std::max(peak, std::abs((double) pa[i] - (double) pb[i]));
        }

        windows.push_back({ w, peak });
    }

    std::sort(windows.begin(), windows.end(),
               [](const WindowDiff& x, const WindowDiff& y) { return x.peakDifference > y.peakDifference; });
    if (windows.size() > 10)
        windows.resize(10);

    return windows;
}

//==============================================================================

NullTestRunner::Result NullTestRunner::diffCase(const TestCase& testCase, const int index, const bool writeDetails) const
{
    Result result;
    result.name = testCase.name;
    result.index = index;

    if (!testCase.preset.existsAsFile())
    {
        result.outcome = Outcome::Fail;
        result.error = "Preset not found: " + testCase.preset.getFullPathName();
        return result;
    }
    if (!testCase.settings.existsAsFile())
    {
        result.outcome = Outcome::Fail;
        result.error = "Settings not found: " + testCase.settings.getFullPathName();
        return result;
    }

    const juce::AudioBuffer<float> rendered = render(testCase);

    if (writeDetails)
    {
        const auto newFile = testCase.baseline.getSiblingFile(
            testCase.baseline.getFileNameWithoutExtension() + ".new.wav");
        writeWav(rendered, testCase.sampleRate, newFile);
        result.newRenderFile = newFile;
    }

    if (!testCase.baseline.existsAsFile())
    {
        result.outcome = Outcome::New;
        return result;
    }

    double baselineSampleRate = 0.0;
    const juce::AudioBuffer<float> baseline = loadWav(testCase.baseline, baselineSampleRate);

    result.rms = rmsDifference(baseline, rendered);
    result.outcome = result.rms > failThresholdRms ? Outcome::Fail : Outcome::Pass;

    if (writeDetails)
    {
        const int windowSize = testCase.diffWindowSize > 0 ? testCase.diffWindowSize : renderBlockSize;
        result.worstWindows = worstWindows(baseline, rendered, windowSize);
    }

    return result;
}

//==============================================================================

std::vector<NullTestRunner::Result> NullTestRunner::run(const juce::File& testCaseFile, const int onlyIndex, const bool writeDetails)
{
    std::vector<Result> results;
    const auto cases = loadTestCases(testCaseFile);

    for (int i = 0; i < (int) cases.size(); ++i)
    {
        if (onlyIndex >= 0 && i != onlyIndex)
            continue;
        results.push_back(diffCase(cases[(size_t) i], i, writeDetails));
    }

    return results;
}

bool NullTestRunner::approve(const juce::File& testCaseFile, const int index)
{
    const auto cases = loadTestCases(testCaseFile);
    if (index < 0 || index >= (int) cases.size())
        return false;

    const auto& testCase = cases[(size_t) index];
    if (!testCase.preset.existsAsFile() || !testCase.settings.existsAsFile())
        return false;

    const juce::AudioBuffer<float> rendered = render(testCase);
    return writeWav(rendered, testCase.sampleRate, testCase.baseline);
}

//==============================================================================

bool NullTestRunner::writeDefaultPreset(const juce::File& destination)
{
    AddictiveAudioProcessor processor;
    auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

    destination.getParentDirectory().createDirectory();
    PresetSerializer::saveXmlFile(apvts, destination);
    return destination.existsAsFile();
}

namespace
{
    /** Builds an effects fixture's patch and parameter values; a recipe it does not know leaves the default patch. */
    void applyEffectRecipe(AddictiveAudioProcessor& processor, const juce::String& recipe)
    {
        auto& patch = processor.getEffectsPatch();
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

        const auto setParameter = [&apvts](const juce::String& id, const float plainValue)
        {
            if (auto* parameter = apvts.getParameter(id))
                parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));
        };

        if (recipe == "fx_filter")
        {
            // Audio In -> Filter -> Audio Out, with the direct cable removed so only the filtered path sounds.
            patch.disconnect(0);
            const int filter = patch.add(EffectType::Filter, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { filter, 0 });
            patch.connect({ filter, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            setParameter("filter1_cutoff", 800.0f);
            setParameter("filter1_resonance", 60.0f);
            setParameter("filter1_drive", 6.0f);
        }
        else if (recipe == "fx_eq")
        {
            // Audio In -> EQ -> Audio Out: a steep low cut, a mid-only bell and a gentle high cut.
            patch.disconnect(0);
            const int eq = patch.add(EffectType::Eq, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { eq, 0 });
            patch.connect({ eq, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            patch.setEqBand(eq, 0, EffectConfigs::eqBandTypeLane, (int) EqBandType::LowCut);
            patch.setEqBand(eq, 0, EffectConfigs::eqBandSlopeLane, (int) EqSlope::Slope24);
            patch.setEqBand(eq, 0, EffectConfigs::eqBandEnabledLane, 1);
            setParameter("eq1_b1Freq", 120.0f);

            patch.setEqBand(eq, 3, EffectConfigs::eqBandTypeLane, (int) EqBandType::Bell);
            patch.setEqBand(eq, 3, EffectConfigs::eqBandPlacementLane, (int) EqPlacement::Mid);
            patch.setEqBand(eq, 3, EffectConfigs::eqBandEnabledLane, 1);
            setParameter("eq1_b4Freq", 1500.0f);
            setParameter("eq1_b4Gain", 6.0f);
            setParameter("eq1_b4Q", 2.0f);

            patch.setEqBand(eq, 7, EffectConfigs::eqBandTypeLane, (int) EqBandType::HighCut);
            patch.setEqBand(eq, 7, EffectConfigs::eqBandSlopeLane, (int) EqSlope::Slope12);
            patch.setEqBand(eq, 7, EffectConfigs::eqBandEnabledLane, 1);
            setParameter("eq1_b8Freq", 8000.0f);
        }
        else if (recipe == "fx_comp")
        {
            // Audio In -> Compressor -> Audio Out, Glue with both downward and upward compression.
            patch.disconnect(0);
            const int comp = patch.add(EffectType::Compressor, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { comp, 0 });
            patch.connect({ comp, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(comp, (int) CompressorMode::Glue);

            setParameter("comp1_threshold", -30.0f);
            setParameter("comp1_ratio", 6.0f);
            setParameter("comp1_attack", 5.0f);
            setParameter("comp1_release", 80.0f);
            setParameter("comp1_makeup", 6.0f);
            setParameter("comp1_upThreshold", -50.0f);
            setParameter("comp1_upRatio", 2.0f);
        }
        else if (recipe == "fx_comp_sidechain")
        {
            // Audio In feeds the Compressor directly and, low-passed, its sidechain, so the bass drives the detector.
            patch.disconnect(0);
            const int comp = patch.add(EffectType::Compressor, {});
            const int filter = patch.add(EffectType::Filter, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { comp, 0 });
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { filter, 0 });
            patch.connect({ filter, 0 }, { comp, 1 });
            patch.connect({ comp, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(comp, (int) CompressorMode::Clean);
            patch.setOption(comp, (int) DetectorSource::Sidechain);

            setParameter("filter1_cutoff", 300.0f);
            setParameter("comp1_threshold", -24.0f);
            setParameter("comp1_ratio", 8.0f);
        }
        else if (recipe == "fx_dist_tube" || recipe == "fx_dist_fold")
        {
            // Audio In -> Distortion -> Audio Out, one recipe per family the two cases cover.
            const bool tube = recipe == "fx_dist_tube";
            patch.disconnect(0);
            const int dist = patch.add(EffectType::Distortion, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { dist, 0 });
            patch.connect({ dist, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(dist, (int) (tube ? DistortionMode::Tube : DistortionMode::Wavefold));

            setParameter("dist1_drive", tube ? 18.0f : 12.0f);
            setParameter("dist1_character", tube ? 60.0f : 30.0f);

            if (tube)
                setParameter("dist1_postHighCut", 9000.0f);
        }
        else if (recipe == "psy_bass")
        {
            patch.disconnect(0);
            const int dist = patch.add(EffectType::Distortion, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { dist, 0 });
            patch.connect({ dist, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(dist, (int) DistortionMode::Tube);
            patch.setPreFilterOn(dist, false);
            patch.setPostFilterOn(dist, false);

            setParameter("dist1_drive", 12.0f);
        }
        else if (recipe == "fx_chorus" || recipe == "fx_chorus_multi")
        {
            // Audio In -> Chorus -> Audio Out, Classic or a six-voice Multi.
            const bool multi = recipe == "fx_chorus_multi";
            patch.disconnect(0);
            const int chorus = patch.add(EffectType::Chorus, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { chorus, 0 });
            patch.connect({ chorus, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(chorus, (int) (multi ? ChorusMode::Multi : ChorusMode::Classic));

            setParameter("chorus1_rate", 0.8f);
            setParameter("chorus1_depth", 60.0f);
            setParameter("chorus1_mix", 50.0f);

            if (multi)
            {
                patch.setOption(chorus, 6);
                setParameter("chorus1_character", 70.0f);
                setParameter("chorus1_spread", 100.0f);
            }
        }
        else if (recipe == "fx_delay_pingpong" || recipe == "fx_delay_comb")
        {
            // Audio In -> Delay -> Audio Out: synced ping-pong eighths, or a 220 Hz comb from Frequency time.
            const bool comb = recipe == "fx_delay_comb";
            patch.disconnect(0);
            const int delay = patch.add(EffectType::Delay, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { delay, 0 });
            patch.connect({ delay, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            if (comb)
            {
                patch.setMode(delay, (int) DelayMode::Stereo);
                patch.setOption(delay, (int) DelayTimeMode::Frequency);
                setParameter("delay1_time", DelayTimeMapping::parse(DelayTimeMode::Frequency, "220").value_or(0.5f));
                setParameter("delay1_feedback", 85.0f);
                setParameter("delay1_mix", 50.0f);
            }
            else
            {
                patch.setMode(delay, (int) DelayMode::PingPong);
                patch.setOption(delay, (int) DelayTimeMode::Synced);
                setParameter("delay1_time", 0.5f);
                setParameter("delay1_feedback", 45.0f);
                setParameter("delay1_mix", 40.0f);
                setParameter("delay1_highCut", 6000.0f);
            }
        }
        else if (recipe == "fx_reverb_hall" || recipe == "fx_reverb_plate")
        {
            // Audio In -> Reverb -> Audio Out: Hall / Concert, or Plate / Bright.
            const bool plate = recipe == "fx_reverb_plate";
            patch.disconnect(0);
            const int reverb = patch.add(EffectType::Reverb, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { reverb, 0 });
            patch.connect({ reverb, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(reverb, (int) (plate ? ReverbMode::Plate : ReverbMode::Hall));
            patch.setOption(reverb, plate ? 2 : 0);

            setParameter("reverb1_mix", plate ? 40.0f : 35.0f);
            setParameter("reverb1_decay", plate ? 1500.0f : 2500.0f);
        }
        else if (recipe == "fx_reverb_shimmer" || recipe == "fx_reverb_reverse")
        {
            // Audio In -> Reverb -> Audio Out: Shimmer / Octave, or Reverse / Swell.
            const bool shimmer = recipe == "fx_reverb_shimmer";
            patch.disconnect(0);
            const int reverb = patch.add(EffectType::Reverb, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { reverb, 0 });
            patch.connect({ reverb, 0 }, { EffectConfigs::audioOutSlot(), 0 });
            patch.setMode(reverb, (int) (shimmer ? ReverbMode::Shimmer : ReverbMode::Reverse));
            patch.setOption(reverb, 0);

            setParameter("reverb1_decay", shimmer ? 4000.0f : 600.0f);
            setParameter("reverb1_mix", shimmer ? 40.0f : 50.0f);

            if (shimmer)
                setParameter("reverb1_shimmer", 60.0f);
        }
    }
}

namespace
{
    /** A second generator an octave up on M2, heard only through its cells, or M1 to channel 1 at a count; `mix_rm`, `mix_am_feedback`, `mix_pm`, `mix_fm`, `mix_phase_bench`, `mix_feedback_pm` or `mix_unison_N`. */
    void applyMixRecipe(AddictiveAudioProcessor& processor, const juce::String& recipe)
    {
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
        auto& domainState = processor.getDomainStateRegistry();

        if (recipe.startsWith("mix_unison_"))
        {
            domainState.set(domainState.resolve(MixConfigs::unisonID), 0, (float) recipe.getTrailingIntValue(), MixConfigs::unisonCountLane);
            return;
        }

        const auto setParameter = [&apvts](const juce::String& id, const float plainValue)
        {
            if (auto* parameter = apvts.getParameter(id))
                parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));
        };

        const auto setCell = [&](const int source, const int destination, const ModulationMode mode, const float percent)
        {
            domainState.set(domainState.resolve(MixConfigs::cellModeID), source * Constants::matrixSlotCount + destination, (float) (int) mode);
            setParameter(MixConfigs::modAmountID(source, destination), percent);
        };

        if (recipe == "mix_feedback_pm")
        {
            setCell(0, 0, ModulationMode::PM, 20.0f);
            return;
        }

        processor.getGeneratorRoster().add(GeneratorRoster::Type::Overtone);

        if (recipe == "mix_phase_bench")
        {
            processor.getGeneratorRoster().add(GeneratorRoster::Type::Overtone);
            processor.getGeneratorRoster().add(GeneratorRoster::Type::Overtone);

            setParameter(MixConfigs::sendLevelID(1, 0), 0.0f);
            setParameter(MixConfigs::sendLevelID(3, 0), 0.0f);
            setCell(1, 0, ModulationMode::PM, 50.0f);
            setCell(3, 2, ModulationMode::FM, 50.0f);
            return;
        }

        setParameter(ParameterConfigs::generatorID(1, ParameterConfigs::octaveID), 1.0f);
        setParameter(MixConfigs::sendLevelID(1, 0), 0.0f);

        if (recipe == "mix_rm")
        {
            setCell(1, 0, ModulationMode::RM, 100.0f);
        }
        else if (recipe == "mix_pm" || recipe == "mix_fm")
        {
            setCell(1, 0, recipe == "mix_pm" ? ModulationMode::PM : ModulationMode::FM, 50.0f);
        }
        else
        {
            setCell(1, 0, ModulationMode::AM, 80.0f);
            setCell(0, 1, ModulationMode::AM, 50.0f);
        }
    }
}

bool NullTestRunner::writeFixturePreset(const juce::File& destination, const juce::String& recipe)
{
    AddictiveAudioProcessor processor;
    auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
    auto& domainState = processor.getDomainStateRegistry();
    auto& router = processor.getModulationRouter();

    const auto set = [&domainState](const juce::String& id, const float value)
    {
        domainState.set(domainState.resolve(id), 0, value);
    };

    if (recipe == "lfo_free" || recipe == "lfo_transport")
    {
        // Coarse pitch rather than a level: a pitch wobble is audible at a glance in a spectrogram
        // and at a depth small enough that the render stays one recognisable note, which is what
        // makes a baseline diff readable when it does move.
        router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_CoarsePitch, lfoFixtureDepth, false);

        if (recipe == "lfo_free")
        {
            set(DomainStateConfigs::lfo1TimebaseID, (float) (int) LfoTimebase::Hertz);
            set(DomainStateConfigs::lfo1TriggerID, (float) (int) LfoTrigger::Free);
        }
        else
        {
            set(DomainStateConfigs::lfo1TimebaseID, (float) (int) LfoTimebase::Beat);
            set(DomainStateConfigs::lfo1TriggerID, (float) (int) LfoTrigger::Transport);
            set(DomainStateConfigs::lfo1DivisionID, (float) DomainStateConfigs::lfo1DivisionDefault);
        }
    }

    const auto pose = [&apvts](const juce::String& id, const float plainValue)
    {
        if (auto* parameter = apvts.getParameter(id))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));
    };

    if (recipe.startsWith("insert_filter"))
    {
        // Low Pass 24 dB in block 0, reaching volume and phase in full.
        HarmonicChainState chain(domainState, processor.getParameterRegistry());
        const auto description = FilterInsert::describe();

        chain.place(0, (int) HarmonicInsertTypeInfo::Type::Filter, description);
        chain.setOption(0, FilterInsert::Type, (int) FilterType::LowPass);
        chain.setOption(0, FilterInsert::Slope, (int) FilterSlope::Slope24);

        const auto cutoffTarget = ModulationTargets::generatorTarget(0, ModulationTargets::insertParamTarget(0, FilterInsert::Cutoff));

        pose(ParameterConfigs::insertDepthVolumeID(0), 100.0f);
        pose(ParameterConfigs::insertDepthPhaseID(0), 100.0f);

        // 20 x 1000^p = 800 Hz.
        pose(ParameterConfigs::insertParamID(0, FilterInsert::Cutoff), 0.534f);

        if (recipe == "insert_filter_env")
        {
            pose(ParameterConfigs::insertParamID(0, FilterInsert::Cutoff), 0.3f);
            pose(ParameterConfigs::insertParamID(0, FilterInsert::KeyTrack), 1.0f);
            router.assign(ModulationSourceId::AmpEnv, cutoffTarget, 0.5f, false);
        }
        else if (recipe == "insert_filter_lfo")
        {
            router.assign(ModulationSourceId::Lfo1, cutoffTarget, 0.5f, false);
        }
    }

    if (recipe == "insert_disperser")
    {
        HarmonicChainState chain(domainState, processor.getParameterRegistry());

        chain.place(0, (int) HarmonicInsertTypeInfo::Type::Disperser, DisperserInsert::describe());
        chain.setPhaseCyclesOn(0, true);
        pose(ParameterConfigs::insertDepthPhaseID(0), 100.0f);
    }

    if (recipe == "psy_bass")
    {
        set(DomainStateConfigs::voiceCountID, 1.0f);

        HarmonicChainState chain(domainState, processor.getParameterRegistry());

        // 20 x 1000^p: 300 Hz, with the envelope's reach landing on 1500 Hz.
        const auto normalisedFor = [](const double hz) { return (float) (std::log(hz / 20.0) / std::log(1000.0)); };

        chain.place(0, (int) HarmonicInsertTypeInfo::Type::Filter, FilterInsert::describe());
        chain.setOption(0, FilterInsert::Type, (int) FilterType::LowPass);
        chain.setOption(0, FilterInsert::Slope, (int) FilterSlope::Slope24);

        pose(ParameterConfigs::insertDepthVolumeID(0), 100.0f);
        pose(ParameterConfigs::insertDepthPhaseID(0), 100.0f);
        pose(ParameterConfigs::insertParamID(0, FilterInsert::Cutoff), normalisedFor(300.0));
        pose(ParameterConfigs::insertParamID(0, FilterInsert::KeyTrack), 1.0f);

        chain.place(1, (int) HarmonicInsertTypeInfo::Type::Disperser, DisperserInsert::describe());
        pose(ParameterConfigs::insertDepthPhaseID(1), 50.0f);
        pose(ParameterConfigs::insertParamID(1, DisperserInsert::Frequency), normalisedFor(800.0));

        ModulatorRoster roster(router, processor.getParameterRegistry(), domainState);
        const auto envelope = roster.add(ModulatorRoster::Type::Envelope);

        pose(ParameterConfigs::envDecayID(0), 90.0f);
        pose(ParameterConfigs::envSustainID(0), 0.0f);

        router.assign(envelope, ModulationTargets::generatorTarget(0, ModulationTargets::insertParamTarget(0, FilterInsert::Cutoff)),
                      normalisedFor(1500.0) - normalisedFor(300.0), false);

        pose(ParameterConfigs::ampEnvAttackID, 2.0f);
        pose(ParameterConfigs::ampEnvDecayID, 110.0f);
        pose(ParameterConfigs::ampEnvSustainID, -60.0f);
        pose(ParameterConfigs::ampEnvReleaseID, 20.0f);
    }

    if (recipe.startsWith("fx_") || recipe == "psy_bass")
        applyEffectRecipe(processor, recipe);

    if (recipe.startsWith("mix_"))
        applyMixRecipe(processor, recipe);

    // Both halves, unlike writeDefaultPreset() above: a recipe's whole point is the domain state it
    // writes, and a fixture carrying only the parameters would render as though none of it happened.
    auto state = apvts.copyState();
    domainState.writeInto(state);

    destination.getParentDirectory().createDirectory();
    PresetSerializer::saveXmlFile(state, destination);

    return destination.existsAsFile();
}
