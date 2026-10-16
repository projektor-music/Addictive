/*
  ==============================================================================

    EffectParameterSpecs.cpp
    Created: 17 Oct 2026 12:10:59am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectParameterSpecs.h"

//==============================================================================

namespace
{
    using Unit = ParameterFormats::Unit;

    constexpr float noSkew = EffectParameterSpecs::noSkew;
    constexpr float hzStep = 0.01f, msStep = 0.01f, dbStep = 0.01f, percentStep = 0.1f, plainStep = 0.01f;

    /** One row of a table, with the unit's step filled in. */
    EffectParameterSpec row(const char* key, const char* name, const Unit unit, const float min, const float max,
                            const float skewCentre, const float defaultValue)
    {
        float step = plainStep;

        switch (unit)
        {
            case Unit::Hertz:        step = hzStep; break;
            case Unit::Milliseconds: step = msStep; break;
            case Unit::Decibels:     step = dbStep; break;
            case Unit::Percent:      step = percentStep; break;
            default:                 break;
        }

        return { key, name, unit, min, max, step, skewCentre, defaultValue };
    }

    /** A delay Time row: 0..1, unstepped, shown in the instance's time mode. */
    EffectParameterSpec delayTimeRow(const char* key, const char* name)
    {
        return { key, name, Unit::Normalised, 0.0f, 1.0f, 0.0f, noSkew, 0.5f, true };
    }

    std::vector<EffectParameterSpec> makeReverb()
    {
        std::vector<EffectParameterSpec> table {
            row("mix",         "Mix",            Unit::Percent,      0.0f,  100.0f,   noSkew,  30.0f),
            row("preDelay",    "Pre-Delay",      Unit::Milliseconds, 0.0f,  500.0f,   50.0f,   10.0f),
            row("size",        "Size",           Unit::Percent,      0.0f,  100.0f,   noSkew,  50.0f),
            row("width",       "Width",          Unit::Percent,      0.0f,  200.0f,   noSkew,  100.0f),
            row("balance",     "Early/Late",     Unit::Percent,      0.0f,  100.0f,   noSkew,  50.0f),
            row("erSize",      "ER Size",        Unit::Percent,      0.0f,  100.0f,   noSkew,  50.0f),
            row("erDiffusion", "ER Diffusion",   Unit::Percent,      0.0f,  100.0f,   noSkew,  60.0f),
            row("erLowCut",    "ER Low Cut",     Unit::Hertz,        20.0f, 2000.0f,  200.0f,  20.0f),
            row("erHighCut",   "ER High Cut",    Unit::Hertz,        1000.0f, 20000.0f, 6000.0f, 20000.0f),
            row("decay",       "Decay",          Unit::Milliseconds, 100.0f, 30000.0f, 2000.0f, 2000.0f),
            row("diffusion",   "Diffusion",      Unit::Percent,      0.0f,  100.0f,   noSkew,  70.0f),
            row("damping",     "Damping",        Unit::Percent,      0.0f,  100.0f,   noSkew,  40.0f),
            row("bassDecay",   "Bass Decay",     Unit::Percent,      25.0f, 200.0f,   100.0f,  100.0f),
            row("modRate",     "Mod Rate",       Unit::Hertz,        0.05f, 5.0f,     0.5f,    0.4f),
            row("modDepth",    "Mod Depth",      Unit::Percent,      0.0f,  100.0f,   noSkew,  20.0f),
            row("lowCut",      "Low Cut",        Unit::Hertz,        20.0f, 2000.0f,  200.0f,  20.0f),
            row("highCut",     "High Cut",       Unit::Hertz,        1000.0f, 20000.0f, 6000.0f, 12000.0f),
            row("duckAmount",  "Duck Amount",    Unit::Percent,      0.0f,  100.0f,   noSkew,  0.0f),
            row("duckRelease", "Duck Release",   Unit::Milliseconds, 10.0f, 2000.0f,  200.0f,  250.0f),
            row("shimmer",     "Shimmer Amount", Unit::Percent,      0.0f,  100.0f,   noSkew,  50.0f)
        };

        jassert(table.size() == 20);
        return table;
    }

    std::vector<EffectParameterSpec> makeDelay()
    {
        std::vector<EffectParameterSpec> table {
            delayTimeRow("time", "Time"),
            delayTimeRow("time2", "Time 2"),
            row("feedback",    "Feedback",     Unit::Percent,      0.0f,  100.0f,   noSkew,  35.0f),
            row("feedback2",   "Feedback 2",   Unit::Percent,      0.0f,  100.0f,   noSkew,  35.0f),
            row("lowCut",      "Low Cut",      Unit::Hertz,        20.0f, 2000.0f,  200.0f,  20.0f),
            row("highCut",     "High Cut",     Unit::Hertz,        500.0f, 20000.0f, 4000.0f, 12000.0f),
            row("drive",       "Drive",        Unit::Percent,      0.0f,  100.0f,   noSkew,  0.0f),
            row("modRate",     "Mod Rate",     Unit::Hertz,        0.05f, 10.0f,    1.0f,    0.5f),
            row("modDepth",    "Mod Depth",    Unit::Percent,      0.0f,  100.0f,   noSkew,  0.0f),
            row("mix",         "Mix",          Unit::Percent,      0.0f,  100.0f,   noSkew,  30.0f),
            row("width",       "Width",        Unit::Percent,      0.0f,  200.0f,   noSkew,  100.0f),
            row("duckAmount",  "Duck Amount",  Unit::Percent,      0.0f,  100.0f,   noSkew,  0.0f),
            row("duckRelease", "Duck Release", Unit::Milliseconds, 10.0f, 2000.0f,  200.0f,  250.0f),
            row("diffusion",   "Diffusion",    Unit::Percent,      0.0f,  100.0f,   noSkew,  50.0f)
        };

        jassert(table.size() == 14);
        return table;
    }

    std::vector<EffectParameterSpec> makeDistortion()
    {
        std::vector<EffectParameterSpec> table {
            row("drive",       "Drive",         Unit::Decibels, 0.0f,    48.0f,    noSkew,  12.0f),
            row("bias",        "Bias",          Unit::Percent,  -100.0f, 100.0f,   noSkew,  0.0f),
            row("character",   "Character",     Unit::Percent,  0.0f,    100.0f,   noSkew,  50.0f),
            row("preLowCut",   "Pre Low Cut",   Unit::Hertz,    20.0f,   2000.0f,  200.0f,  20.0f),
            row("preHighCut",  "Pre High Cut",  Unit::Hertz,    1000.0f, 20000.0f, 6000.0f, 20000.0f),
            row("postLowCut",  "Post Low Cut",  Unit::Hertz,    20.0f,   2000.0f,  200.0f,  20.0f),
            row("postHighCut", "Post High Cut", Unit::Hertz,    1000.0f, 20000.0f, 6000.0f, 20000.0f),
            row("postTilt",    "Post Tilt",     Unit::Decibels, -12.0f,  12.0f,    noSkew,  0.0f),
            row("mix",         "Mix",           Unit::Percent,  0.0f,    100.0f,   noSkew,  100.0f),
            row("output",      "Output",        Unit::Decibels, -24.0f,  12.0f,    noSkew,  0.0f),
            row("autoGain",    "Auto Gain",     Unit::Percent,  0.0f,    100.0f,   noSkew,  100.0f)
        };

        jassert(table.size() == 11);
        return table;
    }

    std::vector<EffectParameterSpec> makeEq()
    {
        constexpr float frequencyDefaults[] { 60.0f, 150.0f, 350.0f, 800.0f, 1800.0f, 3500.0f, 7000.0f, 12000.0f };
        static_assert(std::size(frequencyDefaults) == EffectConfigs::eqBandCount);

        std::vector<EffectParameterSpec> table;

        for (int band = 1; band <= EffectConfigs::eqBandCount; ++band)
        {
            const juce::String key = "b" + juce::String(band);
            const juce::String name = "Band " + juce::String(band);

            table.push_back({ key + "Freq", name + " Freq", Unit::Hertz, 20.0f, 20000.0f, hzStep, 1000.0f,
                              frequencyDefaults[band - 1] });
            table.push_back({ key + "Gain", name + " Gain", Unit::Decibels, -24.0f, 24.0f, dbStep, noSkew, 0.0f });
            table.push_back({ key + "Q", name + " Q", Unit::Normalised, 0.1f, 18.0f, plainStep, 1.0f, 0.71f });
        }

        table.push_back(row("output",    "Output",     Unit::Decibels, -24.0f, 12.0f,  noSkew, 0.0f));
        table.push_back(row("gainScale", "Gain Scale", Unit::Percent,  0.0f,   200.0f, noSkew, 100.0f));

        jassert(table.size() == 26);
        return table;
    }

    std::vector<EffectParameterSpec> makeCompressor()
    {
        std::vector<EffectParameterSpec> table {
            row("threshold",      "Threshold",        Unit::Decibels,     -60.0f, 0.0f,    noSkew, -18.0f),
            row("ratio",          "Ratio",            Unit::Normalised,   1.0f,   20.0f,   4.0f,   4.0f),
            row("upThreshold",    "Upward Threshold", Unit::Decibels,     -80.0f, 0.0f,    noSkew, -40.0f),
            row("upRatio",        "Upward Ratio",     Unit::Normalised,   1.0f,   20.0f,   2.0f,   1.0f),
            row("attack",         "Attack",           Unit::Milliseconds, 0.1f,   300.0f,  10.0f,  10.0f),
            row("release",        "Release",          Unit::Milliseconds, 5.0f,   3000.0f, 150.0f, 150.0f),
            row("knee",           "Knee",             Unit::Decibels,     0.0f,   24.0f,   noSkew, 6.0f),
            row("detectorLowCut", "Detector Low Cut", Unit::Hertz,        20.0f,  500.0f,  100.0f, 20.0f),
            row("stereoLink",     "Stereo Link",      Unit::Percent,      0.0f,   100.0f,  noSkew, 100.0f),
            row("makeup",         "Makeup",           Unit::Decibels,     -12.0f, 24.0f,   noSkew, 0.0f),
            row("mix",            "Mix",              Unit::Percent,      0.0f,   100.0f,  noSkew, 100.0f)
        };

        jassert(table.size() == 11);
        return table;
    }

    std::vector<EffectParameterSpec> makeChorus()
    {
        std::vector<EffectParameterSpec> table {
            row("rate",      "Rate",      Unit::Hertz,        0.02f,   10.0f,    0.8f,    0.6f),
            row("depth",     "Depth",     Unit::Percent,      0.0f,    100.0f,   noSkew,  50.0f),
            row("drift",     "Drift",     Unit::Percent,      0.0f,    100.0f,   noSkew,  20.0f),
            row("delay",     "Delay",     Unit::Milliseconds, 1.0f,    40.0f,    10.0f,   12.0f),
            row("feedback",  "Feedback",  Unit::Percent,      0.0f,    50.0f,    noSkew,  0.0f),
            row("spread",    "Spread",    Unit::Percent,      0.0f,    100.0f,   noSkew,  80.0f),
            row("character", "Character", Unit::Percent,      0.0f,    100.0f,   noSkew,  50.0f),
            row("lowCut",    "Low Cut",   Unit::Hertz,        20.0f,   2000.0f,  200.0f,  150.0f),
            row("highCut",   "High Cut",  Unit::Hertz,        1000.0f, 20000.0f, 6000.0f, 16000.0f),
            row("mix",       "Mix",       Unit::Percent,      0.0f,    100.0f,   noSkew,  50.0f)
        };

        jassert(table.size() == 10);
        return table;
    }

    std::vector<EffectParameterSpec> makeFilter()
    {
        std::vector<EffectParameterSpec> table {
            row("cutoff",    "Cutoff",    Unit::Hertz,     20.0f,  20000.0f, 1000.0f, 1000.0f),
            row("resonance", "Resonance", Unit::Percent,   0.0f,   100.0f,   noSkew,  10.0f),
            row("drive",     "Drive",     Unit::Decibels,  0.0f,   24.0f,    noSkew,  0.0f),
            row("keyTrack",  "Key Track", Unit::Percent,   0.0f,   100.0f,   noSkew,  0.0f),
            row("spread",    "Spread",    Unit::Semitones, -24.0f, 24.0f,    noSkew,  0.0f),
            row("peakGain",  "Peak Gain", Unit::Decibels,  -24.0f, 24.0f,    noSkew,  6.0f),
            row("mix",       "Mix",       Unit::Percent,   0.0f,   100.0f,   noSkew,  100.0f),
            row("output",    "Output",    Unit::Decibels,  -24.0f, 12.0f,    noSkew,  0.0f)
        };

        jassert(table.size() == 8);
        return table;
    }
}

//==============================================================================
const std::vector<EffectParameterSpec>& EffectParameterSpecs::specsFor(const EffectType type)
{
    static const std::vector<EffectParameterSpec> reverb = makeReverb();
    static const std::vector<EffectParameterSpec> delay = makeDelay();
    static const std::vector<EffectParameterSpec> distortion = makeDistortion();
    static const std::vector<EffectParameterSpec> eq = makeEq();
    static const std::vector<EffectParameterSpec> compressor = makeCompressor();
    static const std::vector<EffectParameterSpec> chorus = makeChorus();
    static const std::vector<EffectParameterSpec> filter = makeFilter();
    static const std::vector<EffectParameterSpec> none;

    switch (type)
    {
        case EffectType::Reverb:     return reverb;
        case EffectType::Delay:      return delay;
        case EffectType::Distortion: return distortion;
        case EffectType::Eq:         return eq;
        case EffectType::Compressor: return compressor;
        case EffectType::Chorus:     return chorus;
        case EffectType::Filter:     return filter;
        default:                     return none;
    }
}

const std::vector<int>& EffectParameterSpecs::faceParametersFor(const EffectType type)
{
    static const std::vector<int> reverb { 0, 9, 2, 1 };
    static const std::vector<int> delay { 0, 2, 9, 5 };
    static const std::vector<int> distortion { 0, 2, 6, 8 };
    static const std::vector<int> eq { 24, 25 };
    static const std::vector<int> compressor { 0, 1, 4, 5 };
    static const std::vector<int> chorus { 0, 1, 5, 9 };
    static const std::vector<int> filter { 0, 1, 2, 6 };
    static const std::vector<int> none;

    switch (type)
    {
        case EffectType::Reverb:     return reverb;
        case EffectType::Delay:      return delay;
        case EffectType::Distortion: return distortion;
        case EffectType::Eq:         return eq;
        case EffectType::Compressor: return compressor;
        case EffectType::Chorus:     return chorus;
        case EffectType::Filter:     return filter;
        default:                     return none;
    }
}

int EffectParameterSpecs::indexOf(const EffectType type, const juce::String& key)
{
    const auto& table = specsFor(type);

    for (size_t index = 0; index < table.size(); ++index)
        if (table[index].key == key)
            return (int) index;

    return -1;
}

juce::String EffectParameterSpecs::parameterId(const int slot, const int index)
{
    const auto& table = specsFor(EffectConfigs::typeOfSlot(slot));

    if (index < 0 || index >= (int) table.size())
        return {};

    return EffectConfigs::instanceStem(slot) + "_" + table[(size_t) index].key;
}

juce::String EffectParameterSpecs::parameterName(const int slot, const int index)
{
    const auto& table = specsFor(EffectConfigs::typeOfSlot(slot));

    if (index < 0 || index >= (int) table.size())
        return {};

    return EffectConfigs::instanceName(slot) + " " + table[(size_t) index].name;
}

juce::String EffectParameterSpecs::cableGainId(const int slot, const bool isOutput, const int node, const int cable)
{
    return EffectConfigs::instanceStem(slot) + (isOutput ? "_out" : "_in") + juce::String(node + 1)
           + "_c" + juce::String(cable + 1);
}

juce::String EffectParameterSpecs::cableGainName(const int slot, const bool isOutput, const int node, const int cable)
{
    juce::StringArray words { EffectConfigs::instanceName(slot) };

    const auto nodeLabel = nodeName(EffectConfigs::typeOfSlot(slot), isOutput, node);

    if (nodeLabel.isNotEmpty())
        words.add(nodeLabel);

    words.add("Cable " + juce::String(cable + 1));
    words.add(isOutput ? "Volume" : "Gain");

    return words.joinIntoString(" ");
}

juce::String EffectParameterSpecs::nodeName(const EffectType type, const bool isOutput, const int node)
{
    if (! isOutput && type == EffectType::Compressor)
        return node == 0 ? "Main" : "Sidechain";

    return {};
}
