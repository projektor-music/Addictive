/*
  ==============================================================================

    BenchmarkRunner.cpp
    Created: 6 Oct 2026 8:40:17pm
    Author:  Projektor

  ==============================================================================
*/

#include "BenchmarkRunner.h"

#include <algorithm>
#include <cmath>

#include "PluginProcessor.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "RenderFixture.h"

//==============================================================================

std::vector<BenchmarkRunner::BenchCase> BenchmarkRunner::loadCases(const juce::File& file)
{
    std::vector<BenchCase> cases;

    const auto json = juce::JSON::parse(file);
    const auto* testsArray = json.getProperty("tests", {}).getArray();
    if (testsArray == nullptr)
        return cases;

    // Project-root-relative, like every null-test case file.
    const auto root = juce::File::getCurrentWorkingDirectory();

    for (const auto& entry : *testsArray)
    {
        BenchCase benchCase;
        benchCase.name = entry.getProperty("name", "").toString();
        benchCase.preset = root.getChildFile(entry.getProperty("preset", "").toString());
        benchCase.settings = root.getChildFile(entry.getProperty("settings", "").toString());

        if (const auto* noteArray = entry.getProperty("notes", {}).getArray())
            for (const auto& value : *noteArray)
                benchCase.notes.push_back((int) value);

        benchCase.noteIntervalMs = (double) entry.getProperty("noteIntervalMs", 0.0);
        benchCase.noteLengthMs = (double) entry.getProperty("noteLengthMs", 0.0);
        benchCase.duration = (double) entry.getProperty("duration", 4.0);
        benchCase.sampleRate = (double) entry.getProperty("sampleRate", 44100.0);

        cases.push_back(benchCase);
    }

    return cases;
}

//==============================================================================

std::vector<BenchmarkRunner::ScheduledEvent> BenchmarkRunner::schedule(const BenchCase& benchCase)
{
    const int totalSamples = (int) std::llround(benchCase.duration * benchCase.sampleRate);
    const auto msToSamples = [&](const double ms) { return (int) std::llround(ms / 1000.0 * benchCase.sampleRate); };

    std::vector<ScheduledEvent> events;

    for (int i = 0; i < (int) benchCase.notes.size(); ++i)
    {
        const int onSample = msToSamples(benchCase.noteIntervalMs * i);
        if (onSample >= totalSamples)
            break;

        events.push_back({ onSample, benchCase.notes[(size_t) i], true });

        if (benchCase.noteLengthMs > 0.0)
        {
            const int offSample = onSample + msToSamples(benchCase.noteLengthMs);
            if (offSample < totalSamples)
                events.push_back({ offSample, benchCase.notes[(size_t) i], false });
        }
    }

    // Offs first at a shared sample, so a retriggered note ends its old voice before starting the new one.
    std::stable_sort(events.begin(), events.end(), [](const ScheduledEvent& a, const ScheduledEvent& b)
    {
        if (a.sample != b.sample)
            return a.sample < b.sample;
        return !a.isNoteOn && b.isNoteOn;
    });

    return events;
}

//==============================================================================

BenchmarkRunner::Timing BenchmarkRunner::timeRender(const BenchCase& benchCase)
{
    constexpr double bpm = 120.0;

    AddictiveAudioProcessor processor;
    RenderFixture::prepare(processor, benchCase.preset, benchCase.settings, bpm, 0.0, true,
                           benchCase.sampleRate, renderBlockSize);

    auto& registry = processor.getDomainStateRegistry();

    Timing timing;
    timing.voiceLimit = (int) registry.get(registry.resolve(DomainStateConfigs::voiceCountID), 0);

    const auto events = schedule(benchCase);
    const int totalSamples = (int) std::llround(benchCase.duration * benchCase.sampleRate);

    juce::AudioBuffer<float> block(2, renderBlockSize);
    juce::MidiBuffer midi;

    double ppqPosition = 0.0;
    double totalSeconds = 0.0;
    double worst = 0.0;
    size_t nextEvent = 0;
    int written = 0;

    while (written < totalSamples)
    {
        const int thisBlock = std::min(renderBlockSize, totalSamples - written);
        block.setSize(2, thisBlock, false, false, true);
        block.clear();
        midi.clear();

        while (nextEvent < events.size() && events[nextEvent].sample < written + thisBlock)
        {
            const auto& event = events[nextEvent++];
            const auto message = event.isNoteOn ? juce::MidiMessage::noteOn(1, event.note, (juce::uint8) 100)
                                                : juce::MidiMessage::noteOff(1, event.note);
            midi.addEvent(message, event.sample - written);
        }

        processor.getTempoSource().setFixedTransport(bpm, ppqPosition, true);

        // Only processBlock() is timed; building MIDI and moving the transport are harness costs.
        const auto start = juce::Time::getHighResolutionTicks();
        processor.processBlock(block, midi);
        const double seconds = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - start);

        totalSeconds += seconds;
        worst = std::max(worst, seconds / ((double) thisBlock / benchCase.sampleRate));

        ppqPosition += (double) thisBlock / benchCase.sampleRate * bpm / 60.0;
        written += thisBlock;
    }

    timing.cpuPercent = totalSeconds / ((double) totalSamples / benchCase.sampleRate) * 100.0;
    timing.worstBlockPercent = worst * 100.0;
    return timing;
}

double BenchmarkRunner::median(std::vector<double> values)
{
    if (values.empty())
        return 0.0;

    std::sort(values.begin(), values.end());
    const size_t middle = values.size() / 2;
    return values.size() % 2 == 1 ? values[middle] : (values[middle - 1] + values[middle]) / 2.0;
}

//==============================================================================

std::vector<BenchmarkRunner::Result> BenchmarkRunner::run(const juce::File& caseFile, const int onlyIndex, const int repetitions)
{
    const int timedRuns = std::max(1, repetitions);

    std::vector<Result> results;
    const auto cases = loadCases(caseFile);

    for (int i = 0; i < (int) cases.size(); ++i)
    {
        if (onlyIndex >= 0 && i != onlyIndex)
            continue;

        const auto& benchCase = cases[(size_t) i];

        Result result;
        result.name = benchCase.name;
        result.index = i;

        if (!benchCase.preset.existsAsFile())
            result.error = "Preset not found: " + benchCase.preset.getFullPathName();
        else if (!benchCase.settings.existsAsFile())
            result.error = "Settings not found: " + benchCase.settings.getFullPathName();

        if (result.error.isNotEmpty())
        {
            results.push_back(result);
            continue;
        }

        // Untimed warm-up, so the first measured run does not pay for cold caches and first-touch page faults.
        timeRender(benchCase);

        std::vector<double> cpu, worst;
        for (int r = 0; r < timedRuns; ++r)
        {
            const auto timing = timeRender(benchCase);
            cpu.push_back(timing.cpuPercent);
            worst.push_back(timing.worstBlockPercent);
            result.voiceLimit = timing.voiceLimit;
        }

        result.cpuPercent = median(cpu);
        result.worstBlockPercent = median(worst);
        results.push_back(result);
    }

    return results;
}

//==============================================================================

bool BenchmarkRunner::writeBaseline(const juce::File& destination, const std::vector<Result>& results, const int repetitions)
{
    juce::Array<juce::var> cases;
    for (const auto& result : results)
    {
        if (result.error.isNotEmpty())
            continue;

        auto* entry = new juce::DynamicObject();
        entry->setProperty("name", result.name);
        entry->setProperty("cpuPercent", result.cpuPercent);
        entry->setProperty("worstBlockPercent", result.worstBlockPercent);
        cases.add(juce::var(entry));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty("recorded", juce::Time::getCurrentTime().toISO8601(true));
    root->setProperty("cpu", juce::SystemStats::getCpuModel());
    root->setProperty("repetitions", repetitions);
    root->setProperty("cases", cases);

    destination.getParentDirectory().createDirectory();
    return destination.replaceWithText(juce::JSON::toString(juce::var(root)));
}

std::map<juce::String, BenchmarkRunner::Result> BenchmarkRunner::loadBaseline(const juce::File& file)
{
    std::map<juce::String, Result> baseline;
    if (!file.existsAsFile())
        return baseline;

    const auto json = juce::JSON::parse(file);
    const auto* casesArray = json.getProperty("cases", {}).getArray();
    if (casesArray == nullptr)
        return baseline;

    for (const auto& entry : *casesArray)
    {
        Result result;
        result.name = entry.getProperty("name", "").toString();
        result.cpuPercent = (double) entry.getProperty("cpuPercent", 0.0);
        result.worstBlockPercent = (double) entry.getProperty("worstBlockPercent", 0.0);
        baseline[result.name] = result;
    }

    return baseline;
}
