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

#include "PluginProcessor.h"
#include "Core/Serialization/PresetSerializer.h"
#include "Core/Managers/UserSettingsManager.h"

namespace
{
    // Placeholder threshold, never calibrated: picked before this harness had any real
    // regressions to measure against, so it is a guess at what "audibly identical" costs in RMS.
    // Revisit once a genuine regression has been caught (or missed) by it.
    constexpr double failThresholdRms = 0.0001;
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
    auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

    // Both halves of the preset, not just the parameters. loadXmlFile() applies only the APVTS
    // state, which silently discarded whatever a fixture said about domain state -- so a fixture
    // could set a scale, a harmonic array or the output mute and be rendered as though it had not.
    // Domain state first and parameters second, mirroring the processor's own load order:
    // replaceState() sends the parameter changes onward immediately, so anything listening would
    // otherwise see the new parameters against the old domain state for the length of that call.
    //
    // A preset with no domain-state node resets every entry to its default, which is exactly what
    // the fixtures written before this carried implicitly.
    const auto state = PresetSerializer::parseXmlFile(testCase.preset);

    if (state.isValid())
    {
        processor.getDomainStateRegistry().readFrom(state);
        apvts.replaceState(state);
    }

    UserSettingsManager::getInstance().load(testCase.settings);

    processor.prepareToPlay(testCase.sampleRate, renderBlockSize);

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
        if (!noteStarted)
        {
            midi.addEvent(juce::MidiMessage::noteOn(1, testCase.note, (juce::uint8) 100), 0);
            noteStarted = true;
        }

        processor.processBlock(block, midi);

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
