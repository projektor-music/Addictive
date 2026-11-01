/*
  ==============================================================================

    FilterInsert.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "FilterInsert.h"

#include <cmath>
#include <complex>

#include "Core/Managers/ColorManager.h"
#include "Effects/Dsp/FilterResponse.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    constexpr double lowestHz = 20.0;
    constexpr double frequencySpan = 1000.0;
    constexpr float outputRangeDb = 24.0f;

    /** The preview's vertical range. */
    constexpr float previewFloorDb = -48.0f, previewCeilingDb = 18.0f;

    /** The sample rate the preview is drawn at, since a slot has none of its own. */
    constexpr double previewSampleRate = 44100.0;

    FilterType typeIn(const InsertParams& params) noexcept
    {
        return (FilterType) juce::jlimit(0, (int) FilterType::Peak, params.options[FilterInsert::Type]);
    }

    FilterSlope slopeIn(const InsertParams& params) noexcept
    {
        return FilterResponse::effectiveSlope(typeIn(params), (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope48, params.options[FilterInsert::Slope]));
    }

    float outputGain(const InsertParams& params) noexcept
    {
        return juce::Decibels::decibelsToGain((params.values[FilterInsert::Output] * 2.0f - 1.0f) * outputRangeDb);
    }

    std::vector<std::pair<int, juce::String>> optionChoices(const int lane, const int firstOption)
    {
        std::vector<std::pair<int, juce::String>> choices;

        if (lane == FilterInsert::Type)
        {
            int value = 0;

            for (const auto* name : { "Low Pass", "High Pass", "Band Pass", "Notch", "Peak" })
                choices.emplace_back(value++, name);

            return choices;
        }

        for (const auto slope : FilterResponse::slopesFor((FilterType) juce::jlimit(0, (int) FilterType::Peak, firstOption)))
            choices.emplace_back((int) slope, juce::String(FilterResponse::slopeDb(slope)) + " dB");

        return choices;
    }

    int effectiveOption(const int lane, const int firstOption, const int stored)
    {
        if (lane == FilterInsert::Type)
            return stored;

        return (int) FilterResponse::effectiveSlope((FilterType) juce::jlimit(0, (int) FilterType::Peak, firstOption), (FilterSlope) stored);
    }
}

double FilterInsert::cutoffHz(const float normalised, const float keyTrack, const double note, const double sampleRate) noexcept
{
    const double authored = lowestHz * std::pow(frequencySpan, (double) normalised);
    const double tracked = authored * std::exp2((note - (double) keyTrackPivot) / 12.0 * (double) keyTrack);

    return juce::jlimit(lowestHz, 0.45 * sampleRate, tracked);
}

void FilterInsert::applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                                VoiceResponse& response) const noexcept
{
    const FilterResponse filter(typeIn(params), slopeIn(params),
                                cutoffHz(params.values[Cutoff], params.values[KeyTrack], input.note, input.sampleRate),
                                params.values[Resonance] * 100.0f, peakGainDb, input.sampleRate);

    const double mix = (double) params.values[Mix];
    const float output = outputGain(params);
    const bool reachesVolume = depths.volume > 0.0f;
    const bool reachesPhase = depths.phase > 0.0f;

    for (int h = 0; h < input.harmonicCount; ++h)
    {
        const double hz = input.harmonicHz[(size_t) h];

        if (hz <= 0.0)
            continue;

        const auto blended = (1.0 - mix) + mix * filter.at(hz);

        response.gains[(size_t) h] *= output;

        if (reachesVolume)
            response.gains[(size_t) h] *= 1.0f + depths.volume * ((float) std::abs(blended) - 1.0f);

        if (reachesPhase)
            response.phases[(size_t) h] += depths.phase * (float) (std::arg(blended) / juce::MathConstants<double>::twoPi);
    }
}

juce::String FilterInsert::displayName()
{
    return "Filter";
}

InsertDescription FilterInsert::describe()
{
    InsertDescription description;

    description.name = displayName();
    description.targets = { true, true, false };
    description.hasExpandedEditor = true;
    description.manualAnchor = ManualAnchors::harmonicFilter;

    using Unit = ParameterFormats::Unit;

    description.parameters = {
        { "Cutoff", 0.667f, Unit::Hertz, 20.0f, 20000.0f, true, 0 },
        { "Resonance", 0.0f, Unit::Percent, 0.0f, 100.0f, false, 1 },
        { "Key Track", 0.0f, Unit::Percent, 0.0f, 100.0f, false, 1 },
        { "Mix", 1.0f, Unit::Percent, 0.0f, 100.0f, false, 1 },
        { "Output", 0.5f, Unit::Decibels, -outputRangeDb, outputRangeDb, false, 1 },
    };

    description.optionChoices = &optionChoices;
    description.effectiveOption = &effectiveOption;
    description.paintPreview = &paintPreview;

    return description;
}

void FilterInsert::paintPreview(juce::Graphics& g, const juce::Rectangle<int> area, const DomainStateRegistry&,
                                const InsertParams& params, int, int)
{
    if (area.isEmpty())
        return;

    const auto& config = ConfigFactory::getInstance().getCurveEditorConfig(ConfigKeys::RemapCurveEditor);

    const FilterResponse filter(typeIn(params), slopeIn(params),
                                cutoffHz(params.values[Cutoff], params.values[KeyTrack], (double) keyTrackPivot, previewSampleRate),
                                params.values[Resonance] * 100.0f, peakGainDb, previewSampleRate);

    const double mix = (double) params.values[Mix];
    const float output = outputGain(params);

    // Inset inside the outline, so a curve at either extreme stays inside the frame rather than on it.
    const auto plot = area.withTrimmedTop(2).withTrimmedBottom(1);

    juce::Path line;

    for (int x = area.getX(); x < area.getRight(); ++x)
    {
        const double position = (double) (x - area.getX()) / (double) juce::jmax(1, area.getWidth() - 1);
        const double hz = lowestHz * std::pow(frequencySpan, position);
        const auto blended = (1.0 - mix) + mix * filter.at(hz);
        const float db = juce::Decibels::gainToDecibels((float) std::abs(blended) * output, previewFloorDb);
        const float level = juce::jlimit(0.0f, 1.0f, juce::jmap(db, previewFloorDb, previewCeilingDb, 0.0f, 1.0f));
        const float y = (float) plot.getBottom() - level * (float) plot.getHeight();

        if (x == area.getX())
            line.startNewSubPath((float) x, y);
        else
            line.lineTo((float) x, y);
    }

    juce::Path fill(line);
    fill.lineTo((float) (plot.getRight() - 1), (float) plot.getBottom());
    fill.lineTo((float) plot.getX(), (float) plot.getBottom());
    fill.closeSubPath();

    const auto curveColour = ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(config.getCurveKey()).getBase());

    g.setColour(curveColour.withAlpha(config.getCurveFillOpacity()));
    g.fillPath(fill);

    g.setColour(curveColour);
    g.strokePath(line, juce::PathStrokeType(config.getCurveThickness()));

    g.setColour(ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase()));
    g.drawRect(area, (int) config.getOutlineWidth());
}
