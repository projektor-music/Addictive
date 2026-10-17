/*
  ==============================================================================

    CompressorGraphComponent.cpp
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CompressorGraphComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    constexpr float minDb = -60.0f, maxDb = 0.0f;
    constexpr float grabRadius = 8.0f, handleRadius = 4.0f;
    constexpr float minRatio = 1.0f, maxRatio = 20.0f;
    constexpr float thresholdStep = 0.5f, ratioStep = 0.1f, fineDivisor = 4.0f;
    constexpr int pointCount = 121;

    float xFor(const juce::Rectangle<float> area, const float db)
    {
        return juce::jmap(juce::jlimit(minDb, maxDb, db), minDb, maxDb, area.getX(), area.getRight());
    }

    float yFor(const juce::Rectangle<float> area, const float db)
    {
        return juce::jmap(juce::jlimit(minDb, maxDb, db), minDb, maxDb, area.getBottom(), area.getY());
    }

    float dbForX(const juce::Rectangle<float> area, const float x)
    {
        return juce::jlimit(minDb, maxDb, juce::jmap(x, area.getX(), area.getRight(), minDb, maxDb));
    }

    float dbForY(const juce::Rectangle<float> area, const float y)
    {
        return juce::jlimit(minDb, maxDb, juce::jmap(y, area.getBottom(), area.getY(), minDb, maxDb));
    }

    float outputDb(const CompressorCurve::Settings& settings, const float inputDb)
    {
        return inputDb + CompressorCurve::gainDb(settings, inputDb);
    }
}

CompressorGraphComponent::CompressorGraphComponent(const EffectFaceConfig& configToUse, const int slotToUse, EffectUiContext& contextToUse,
                                                   const bool isEditable)
    : EffectVisualizerComponent(configToUse, slotToUse, contextToUse),
      editable(isEditable)
{
    if (editable)
    {
        setNavigationRole(Role::Level);
        setTitle("Compressor graph");
        ManualAnchor::set(*this, ManualAnchors::compGraph);
    }
}

CompressorCurve::Settings CompressorGraphComponent::currentSettings() const
{
    CompressorCurve::Settings settings;
    settings.mode = (CompressorMode) juce::jlimit(0, (int) CompressorMode::Opto, context.patch.getMode(slot));
    settings.thresholdDb = baseValue(ThresholdRow);
    settings.ratio = baseValue(RatioRow);
    settings.kneeDb = baseValue(KneeRow);
    settings.upThresholdDb = baseValue(UpThresholdRow);
    settings.upRatio = baseValue(UpRatioRow);
    return settings;
}

juce::Rectangle<float> CompressorGraphComponent::plotArea() const
{
    return getLocalBounds().toFloat().reduced(1.0f);
}

int CompressorGraphComponent::rowOf(const Handle handle) noexcept
{
    switch (handle)
    {
        case Handle::Threshold:   return ThresholdRow;
        case Handle::Ratio:       return RatioRow;
        case Handle::UpThreshold: return UpThresholdRow;
        case Handle::UpRatio:     return UpRatioRow;
        case Handle::None:
        default:                  return -1;
    }
}

juce::Point<float> CompressorGraphComponent::handleCentre(const Handle handle) const
{
    const auto area = plotArea();
    const auto settings = currentSettings();

    switch (handle)
    {
        case Handle::Threshold:   return { xFor(area, settings.thresholdDb), yFor(area, outputDb(settings, settings.thresholdDb)) };
        case Handle::Ratio:       return { xFor(area, maxDb), yFor(area, outputDb(settings, maxDb)) };
        case Handle::UpThreshold: return { xFor(area, settings.upThresholdDb), yFor(area, outputDb(settings, settings.upThresholdDb)) };
        case Handle::UpRatio:     return { xFor(area, minDb), yFor(area, outputDb(settings, minDb)) };
        case Handle::None:
        default:                  return {};
    }
}

void CompressorGraphComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    g.setColour(gridColour());
    g.drawLine(area.getX(), area.getBottom(), area.getRight(), area.getY(), 1.0f);

    const auto settings = currentSettings();
    juce::Path path;

    for (int point = 0; point < pointCount; ++point)
    {
        const float input = minDb + (maxDb - minDb) * (float) point / (float) (pointCount - 1);
        const juce::Point<float> p(xFor(area, input), yFor(area, outputDb(settings, input)));

        if (point == 0)
            path.startNewSubPath(p);
        else
            path.lineTo(p);
    }

    g.setColour(traceColour());
    g.strokePath(path, juce::PathStrokeType(1.5f));

    if (! editable)
        return;

    for (const auto handle : { Handle::Threshold, Handle::Ratio, Handle::UpThreshold, Handle::UpRatio })
    {
        const float radius = handle == dragged ? handleRadius + 2.0f : handleRadius;
        g.setColour(traceColour());
        g.fillEllipse(juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(handleCentre(handle)));
    }
}

CompressorGraphComponent::Handle CompressorGraphComponent::handleAt(const juce::Point<float> point) const
{
    auto nearest = Handle::None;
    float nearestDistance = grabRadius;

    for (const auto handle : { Handle::Threshold, Handle::Ratio, Handle::UpThreshold, Handle::UpRatio })
    {
        const float distance = handleCentre(handle).getDistanceFrom(point);

        if (distance <= nearestDistance)
        {
            nearest = handle;
            nearestDistance = distance;
        }
    }

    return nearest;
}

void CompressorGraphComponent::setParameter(const int index, const float plainValue)
{
    auto* parameter = context.parameters.getAudioProcessorValueTreeState().getParameter(EffectParameterSpecs::parameterId(slot, index));

    if (parameter == nullptr)
        return;

    const bool ownGesture = dragged == Handle::None;

    if (ownGesture)
        parameter->beginChangeGesture();

    parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));

    if (ownGesture)
        parameter->endChangeGesture();
}

void CompressorGraphComponent::mouseDown(const juce::MouseEvent& e)
{
    if (! editable)
        return;

    dragged = handleAt(e.position);

    if (dragged == Handle::None)
        return;

    if (auto* parameter = context.parameters.getAudioProcessorValueTreeState().getParameter(EffectParameterSpecs::parameterId(slot, rowOf(dragged))))
        parameter->beginChangeGesture();
}

void CompressorGraphComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (! editable || dragged == Handle::None)
        return;

    const auto area = plotArea();
    const auto settings = currentSettings();
    const float y = dbForY(area, e.position.y);

    switch (dragged)
    {
        case Handle::Threshold:
            setParameter(ThresholdRow, dbForX(area, e.position.x));
            break;

        case Handle::UpThreshold:
            setParameter(UpThresholdRow, dbForX(area, e.position.x));
            break;

        // R = T / (T - y): the ratio that puts the downward segment through (0, y); at or below T it is as flat as it gets.
        case Handle::Ratio:
        {
            const float span = settings.thresholdDb - y;
            setParameter(RatioRow, span >= 0.0f ? maxRatio : juce::jlimit(minRatio, maxRatio, settings.thresholdDb / span));
            break;
        }

        // Ru = (-60 - Tu) / (y - Tu): the ratio that puts the upward segment through (-60, y); at or above Tu it is as flat as it gets.
        case Handle::UpRatio:
        {
            const float span = y - settings.upThresholdDb;
            setParameter(UpRatioRow, span >= 0.0f ? maxRatio : juce::jlimit(minRatio, maxRatio, (minDb - settings.upThresholdDb) / span));
            break;
        }

        case Handle::None:
        default:
            break;
    }

    repaint();
}

void CompressorGraphComponent::mouseUp(const juce::MouseEvent&)
{
    if (dragged == Handle::None)
        return;

    if (auto* parameter = context.parameters.getAudioProcessorValueTreeState().getParameter(EffectParameterSpecs::parameterId(slot, rowOf(dragged))))
        parameter->endChangeGesture();

    dragged = Handle::None;
    repaint();
}

juce::Rectangle<int> CompressorGraphComponent::getNavigationSubItemBounds(const int index) const
{
    if (! editable || index < 0 || index >= 4)
        return {};

    const auto centre = handleCentre((Handle) (index + 1));
    return juce::Rectangle<float>(2.0f * grabRadius, 2.0f * grabRadius).withCentre(centre).getSmallestIntegerContainer();
}

bool CompressorGraphComponent::adjustNavigationSubItem(const int index, const int dx, const int dy, const bool fine)
{
    if (! editable || index < 0 || index >= 4 || (dx == 0 && dy == 0))
        return false;

    const auto handle = (Handle) (index + 1);
    const int row = rowOf(handle);
    const float divisor = fine ? fineDivisor : 1.0f;

    // Thresholds move along the input axis and ratios along the output axis, but either arrow pair steps either.
    const bool isRatio = handle == Handle::Ratio || handle == Handle::UpRatio;
    const float steps = (float) (dx + dy);
    const float step = (isRatio ? ratioStep : thresholdStep) / divisor;

    setParameter(row, baseValue(row) + steps * step);
    repaint();
    return true;
}
