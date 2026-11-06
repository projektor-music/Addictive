/*
  ==============================================================================

    DisperserInsert.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DisperserInsert.h"

#include <cmath>
#include <complex>

#include "Core/Managers/ColorManager.h"
#include "Effects/Dsp/SvfCore.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    constexpr double lowestHz = 20.0, frequencySpan = 1000.0;
    constexpr double lowestQ = 0.5, qSpan = 32.0;
    constexpr double previewSampleRate = 44100.0;

    double frequencyOf(const InsertParams& params) noexcept
    {
        return lowestHz * std::pow(frequencySpan, (double) params.values[DisperserInsert::Frequency]);
    }

    double qOf(const InsertParams& params) noexcept
    {
        return lowestQ * std::pow(qSpan, (double) params.values[DisperserInsert::Pinch]);
    }

    /** One prepared stage's unwrapped phase at `hz`, so a voice pays one coefficient set rather than one per harmonic. */
    double unwrappedPhase(const SvfCore::Coefficients& stage, const double frequencyHz, const double sampleRate, const double hz) noexcept
    {
        const std::complex<double> s(0.0, std::tan(juce::MathConstants<double>::pi * juce::jlimit(0.0, 0.4999 * sampleRate, hz) / sampleRate));
        const double wrapped = std::arg(SvfCore::response(stage, s));

        // arg() folds the second half of the fall back up to +pi .. 0.
        return wrapped > 0.0 && hz >= frequencyHz ? wrapped - juce::MathConstants<double>::twoPi : wrapped;
    }
}

double DisperserInsert::stagePhase(const double frequencyHz, const double q, const double sampleRate, const double hz) noexcept
{
    return unwrappedPhase(SvfCore::coefficientsFor(SvfCore::Response::AllPass, frequencyHz, q, 0.0, sampleRate), frequencyHz, sampleRate, hz);
}

void DisperserInsert::applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                                   VoiceResponse& response) const noexcept
{
    if (depths.phase <= 0.0f)
        return;

    const double frequency = frequencyOf(params);
    const auto stage = SvfCore::coefficientsFor(SvfCore::Response::AllPass, frequency, qOf(params), 0.0, input.sampleRate);
    const double scale = (double) stageCount * (double) depths.phase / juce::MathConstants<double>::twoPi;

    for (int h = 0; h < input.harmonicCount; ++h)
    {
        const double hz = input.harmonicHz[(size_t) h];

        if (hz <= 0.0)
            continue;

        const auto cycles = (float) (-unwrappedPhase(stage, frequency, input.sampleRate, hz) * scale);

        if (depths.phaseCycles)
            response.onsetCycles[(size_t) h] += cycles;
        else
            response.phases[(size_t) h] -= cycles;
    }
}

juce::String DisperserInsert::displayName()
{
    return "Disperser";
}

InsertDescription DisperserInsert::describe()
{
    InsertDescription description;

    description.name = displayName();
    description.targets = { false, true, false };
    description.hasExpandedEditor = true;
    description.hasPhaseCycles = true;
    description.showsPhaseDepth = true;
    description.manualAnchor = ManualAnchors::disperser;

    using Unit = ParameterFormats::Unit;

    description.parameters = {
        { "Frequency", 0.533f, Unit::Hertz, 20.0f, 20000.0f, true, 0 },
        { "Pinch", 0.4f, Unit::Normalised, 0.5f, 16.0f, true, 2 },
    };

    description.paintPreview = &paintPreview;

    return description;
}

void DisperserInsert::paintPreview(juce::Graphics& g, const juce::Rectangle<int> area, const DomainStateRegistry&,
                                   const InsertParams& params, int, int)
{
    if (area.isEmpty())
        return;

    const auto& config = ConfigFactory::getInstance().getCurveEditorConfig(ConfigKeys::RemapCurveEditor);

    const double frequency = frequencyOf(params);
    const auto stage = SvfCore::coefficientsFor(SvfCore::Response::AllPass, frequency, qOf(params), 0.0, previewSampleRate);

    // Inset inside the outline, so a curve at either extreme stays inside the frame rather than on it.
    const auto plot = area.withTrimmedTop(2).withTrimmedBottom(1);

    juce::Path line;

    for (int x = area.getX(); x < area.getRight(); ++x)
    {
        const double position = (double) (x - area.getX()) / (double) juce::jmax(1, area.getWidth() - 1);
        const double hz = lowestHz * std::pow(frequencySpan, position);

        // One whole cycle per stage is the top, so the plot reads the same whatever Amount is.
        const auto level = (float) (-unwrappedPhase(stage, frequency, previewSampleRate, hz) / juce::MathConstants<double>::twoPi);
        const float y = (float) plot.getBottom() - juce::jlimit(0.0f, 1.0f, level) * (float) plot.getHeight();

        if (x == area.getX())
            line.startNewSubPath((float) x, y);
        else
            line.lineTo((float) x, y);
    }

    const auto curveColour = ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(config.getCurveKey()).getBase());

    g.setColour(curveColour);
    g.strokePath(line, juce::PathStrokeType(config.getCurveThickness()));

    g.setColour(ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase()));
    g.drawRect(area, (int) config.getOutlineWidth());
}
