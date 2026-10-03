/*
  ==============================================================================

    ModWheelCurveEditorComponent.cpp
    Created: 3 Oct 2026 2:44:27pm
    Author:  Projektor

  ==============================================================================
*/

#include "ModWheelCurveEditorComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ModWheelCurveEditorComponent::ModWheelCurveEditorComponent(ConfigKeys::CurveEditorType key,
                                                           DomainStateRegistry& domainState,
                                                           DomainStateWatcher& watcher,
                                                           DomainStateRegistry::Handle curveEntry,
                                                           ConfigKeys::StateColorType markerKey,
                                                           float markerDiameter)
    : CurveEditorComponent(key, domainState, watcher, curveEntry, std::nullopt),
      markerKey(markerKey), markerDiameter(markerDiameter)
{
}

void ModWheelCurveEditorComponent::setMarkerPosition(float position)
{
    position = juce::jlimit(0.0f, 1.0f, position);

    if (position == markerPosition)
        return;

    markerPosition = position;
    repaint();
}

void ModWheelCurveEditorComponent::paint(juce::Graphics& g)
{
    CurveEditorComponent::paint(g);

    const auto plot = getPlotBounds().toFloat();
    const juce::Point<float> centre(plot.getX() + positionToFraction(markerPosition) * plot.getWidth(),
                                    plot.getY() + valueToFraction(getCurve().valueAt(markerPosition)) * plot.getHeight());

    g.setColour(ConfigFactory::getInstance().getStateColorConfig(markerKey).getColor(std::nullopt));
    g.fillEllipse(juce::Rectangle<float>(markerDiameter, markerDiameter).withCentre(centre));
}
