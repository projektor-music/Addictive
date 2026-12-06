/*
  ==============================================================================

    ModWheelComponent.cpp
    Created: 3 Oct 2026 2:44:26pm
    Author:  Projektor

  ==============================================================================
*/

#include "ModWheelComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulatorRoster.h"

//==============================================================================

ModWheelComponent::ModWheelComponent(ConfigKeys::ModWheelType key, const int instance, ParameterRegistry& registry,
                                     DomainStateRegistry& domainState, DomainStateWatcher& watcher)
    : PanelComponent(ConfigFactory::getInstance().getModWheelConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getModWheelConfig(key))
{
    ManualAnchor::set(*this, ManualAnchors::modWheelCard);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    const auto name = ModulatorRoster::nameOf(ModulationTargets::modWheelSource(instance));
    setTitle(name);

    if (auto* strip = getHeader())
        strip->setTitle(name);


    wheel = registry.getRawParameterPointer(ParameterConfigs::modWheelID);

    editor = std::make_unique<ModWheelCurveEditorComponent>(config.getEditorKey(), domainState, watcher,
                                                            domainState.resolve(DomainStateConfigs::modWheelCurveID(instance)),
                                                            config.getMarkerKey(), config.getMarkerDiameter());
    addAndMakeVisible(editor.get());

    applyFixedSizeFromConfig();
    startTimer(pollIntervalMs);
}

void ModWheelComponent::resized()
{
    // Below getContentTop(), as the LFO card does: anything placed above it is treated as inside the header.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    editor->setBounds(content);

    // Last, because the base's visibility pass reads the position just set.
    PanelComponent::resized();
}

void ModWheelComponent::timerCallback()
{
    editor->setMarkerPosition(wheel->load());
}
