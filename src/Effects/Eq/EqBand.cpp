/*
  ==============================================================================

    EqBand.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EqBand.h"

#include <complex>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr int maxStages = 4;

    /** Butterworth stage Qs for orders 2, 4, 6 and 8, lowest first; a row holds as many as its order needs. */
    constexpr double butterworthTable[maxStages][maxStages] {
        { 0.70711 },
        { 0.54120, 1.30656 },
        { 0.51764, 0.70711, 1.93185 },
        { 0.50980, 0.60134, 0.89998, 2.56292 }
    };

    /** How one band's settings become stages, shared by setup() and magnitudeDb() so the curve is the filter. */
    struct StagePlan
    {
        bool firstOrder = false;
        int count = 1;
        SvfCore::Response response = SvfCore::Response::Bell;
        std::array<double, maxStages> qs {};
        double gainDb = 0.0;
    };

    bool isCut(const EqBandType type) noexcept
    {
        return type == EqBandType::LowCut || type == EqBandType::HighCut;
    }

    StagePlan planFor(const EqBand::Settings& settings) noexcept
    {
        StagePlan plan;

        if (settings.type == EqBandType::TiltShelf || (isCut(settings.type) && settings.slope == EqSlope::Slope6))
        {
            plan.firstOrder = true;
            return plan;
        }

        if (isCut(settings.type))
        {
            // Slope12 is one stage, each step up adds one; the sharpest stage carries the band's Q against Butterworth.
            plan.count = juce::jlimit(1, maxStages, (int) settings.slope);
            plan.response = settings.type == EqBandType::LowCut ? SvfCore::Response::HighPass : SvfCore::Response::LowPass;

            for (int stage = 0; stage < plan.count; ++stage)
                plan.qs[(size_t) stage] = butterworthTable[plan.count - 1][stage];

            plan.qs[(size_t) plan.count - 1] *= settings.q / butterworthQ;
            return plan;
        }

        switch (settings.type)
        {
            case EqBandType::LowShelf:  plan.response = SvfCore::Response::LowShelf;  break;
            case EqBandType::HighShelf: plan.response = SvfCore::Response::HighShelf; break;
            case EqBandType::Notch:     plan.response = SvfCore::Response::Notch;     break;
            case EqBandType::BandPass:  plan.response = SvfCore::Response::BandPass;  break;
            case EqBandType::Bell:
            default:                    plan.response = SvfCore::Response::Bell;      break;
        }

        plan.qs[0] = settings.q;
        plan.gainDb = settings.gainDb;
        return plan;
    }
}

void EqBand::reset() noexcept
{
    for (auto& stage : stages)
        stage.reset();

    pole.reset();
}

void EqBand::setup(const Settings& settings, const double sampleRate) noexcept
{
    const auto plan = planFor(settings);

    // A stage or pole that was idle carries stale state from its last use, so it starts clean.
    if (plan.firstOrder && ! firstOrder)
        pole.reset();

    for (int stage = firstOrder ? 0 : stageCount; stage < plan.count && ! plan.firstOrder; ++stage)
        stages[(size_t) stage].reset();

    firstOrder = plan.firstOrder;
    stageCount = plan.count;
    type = settings.type;

    if (firstOrder)
    {
        pole.setup(settings.frequency, sampleRate);
        tiltLow = (float) std::pow(10.0, -settings.gainDb / 40.0);
        tiltHigh = (float) std::pow(10.0, settings.gainDb / 40.0);
        return;
    }

    for (int stage = 0; stage < stageCount; ++stage)
        stages[(size_t) stage].setup(plan.response, settings.frequency, plan.qs[(size_t) stage], plan.gainDb, sampleRate);
}

float EqBand::process(const float input) noexcept
{
    if (firstOrder)
    {
        const auto outputs = pole.process(input);

        switch (type)
        {
            case EqBandType::TiltShelf: return tiltLow * outputs.lowPass + tiltHigh * outputs.highPass;
            case EqBandType::LowCut:    return outputs.highPass;
            default:                    return outputs.lowPass;
        }
    }

    float output = input;

    for (int stage = 0; stage < stageCount; ++stage)
        output = stages[(size_t) stage].process(output);

    return output;
}

double EqBand::magnitudeDb(const Settings& settings, const double sampleRate, const double hz) noexcept
{
    const auto plan = planFor(settings);

    if (! plan.firstOrder)
    {
        double db = 0.0;

        for (int stage = 0; stage < plan.count; ++stage)
            db += SvfCore::magnitudeDb(plan.response, settings.frequency, plan.qs[(size_t) stage], plan.gainDb, sampleRate, hz);

        return db;
    }

    if (settings.type != EqBandType::TiltShelf)
        return OnePoleTpt::magnitudeDb(settings.type == EqBandType::LowCut, settings.frequency, sampleRate, hz);

    // The tilt weights the pair's two outputs, so its response is their weighted complex sum, not a dB sum.
    const double g = std::tan(juce::MathConstants<double>::pi * juce::jlimit(10.0, 0.49 * sampleRate, settings.frequency) / sampleRate);
    const std::complex<double> s(0.0, std::tan(juce::MathConstants<double>::pi * juce::jlimit(0.0, 0.4999 * sampleRate, hz) / sampleRate));
    const double low = std::pow(10.0, -settings.gainDb / 40.0);
    const double high = std::pow(10.0, settings.gainDb / 40.0);
    const auto h = (low * g + high * s) / (s + g);

    return 20.0 * std::log10(juce::jmax(1.0e-12, std::abs(h)));
}

std::vector<double> EqBand::butterworthQs(const int stageTotal)
{
    if (stageTotal < 1 || stageTotal > maxStages)
        return {};

    return { butterworthTable[stageTotal - 1], butterworthTable[stageTotal - 1] + stageTotal };
}
