/*
  ==============================================================================

    KeyboardStripComponent.cpp
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#include "KeyboardStripComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

KeyboardStripComponent::KeyboardStripComponent(ConfigKeys::KeyboardStripType key, KeyboardInput& input,
                                               ParameterRegistry& registry, DomainStateRegistry& domainState,
                                               DomainStateWatcher& watcher)
    : config(ConfigFactory::getInstance().getKeyboardStripConfig(key))
{
    ManualAnchor::set(*this, ManualAnchors::keyboard);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationRole(Role::Level);
    setTitle("Keyboard");

    auto& apvts = registry.getAudioProcessorValueTreeState();
    pitchBendEditable = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::pitchBendID));
    modWheelEditable = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::modWheelID));
    bendUpEditable = std::make_unique<DomainStateEditableParameter>(
        domainState, watcher, domainState.resolve(DomainStateConfigs::keyboardBendUpID), 0, "Bend Up",
        ParameterFormats::Unit::Semitones, 0);
    bendDownEditable = std::make_unique<DomainStateEditableParameter>(
        domainState, watcher, domainState.resolve(DomainStateConfigs::keyboardBendDownID), 0, "Bend Down",
        ParameterFormats::Unit::Semitones, 0);

    pitchWheel = std::make_unique<WheelComponent>(config.getWheelKey(), *pitchBendEditable, true);
    modWheel = std::make_unique<WheelComponent>(config.getWheelKey(), *modWheelEditable, false);
    ManualAnchor::set(*pitchWheel, ParameterConfigs::pitchBendID);
    ManualAnchor::set(*modWheel, ParameterConfigs::modWheelID);
    bendUpLabel = std::make_unique<TextLabelDraggableComponent>(config.getRangeLabelKey(), *bendUpEditable);
    // Mirrored, so the downward range reads negative and drags down for a deeper bend while storage stays positive.
    bendDownMirror = std::make_unique<MirroredEditableParameter>(*bendDownEditable);
    bendDownLabel = std::make_unique<TextLabelDraggableComponent>(config.getRangeLabelKey(), *bendDownMirror);

    // One entry for the pair, so manual mode outlines them as one region.
    ManualAnchor::set(*bendUpLabel, ManualAnchors::keyboardBendRange);
    ManualAnchor::set(*bendDownLabel, ManualAnchors::keyboardBendRange);

    addAndMakeVisible(pitchWheel.get());
    addAndMakeVisible(modWheel.get());
    addAndMakeVisible(bendUpLabel.get());
    addAndMakeVisible(bendDownLabel.get());

    keys = std::make_unique<PianoKeysComponent>(config, input);
    ManualAnchor::set(*keys, ManualAnchors::keyboardKeys);
    addAndMakeVisible(keys.get());

    scale = std::make_unique<KeyboardScaleComponent>(config.getScaleMenuKey(), config.getScaleCaptionKey(),
                                                     domainState, watcher);
    addAndMakeVisible(scale.get());

    voices = std::make_unique<VoiceSectionComponent>(config.getVoiceSectionKey(), registry, domainState, watcher);
    addAndMakeVisible(voices.get());

    voices->onKeyboardToggled = [this](bool on)
    {
        if (onQwertyToggled)
            onQwertyToggled(on);
    };

    scale->onChoiceChanged = [this] { keys->setScaleChoice(scale->getChoice()); };
    keys->setScaleChoice(scale->getChoice());
}

void KeyboardStripComponent::setQwertyEnabled(bool enabled)
{
    voices->setKeyboardEnabled(enabled);
}

void KeyboardStripComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();

    g.fillAll(factory.getStateColorConfig(config.getBackgroundKey()).getColor(std::nullopt));

    g.setColour(factory.getStateColorConfig(config.getOutlineKey()).getColor(std::nullopt));
    g.fillRect(0, 0, getWidth(), 1);
    g.fillRect(wheelSection.getRight() - 1, 0, 1, getHeight());
    g.fillRect(voiceSection.getX(), 0, 1, getHeight());
    g.fillRect(scaleSection.getX(), 0, 1, getHeight());
}

void KeyboardStripComponent::resized()
{
    auto bounds = getContentBounds();

    wheelSection = bounds.removeFromLeft(config.getWheelSectionWidth());
    scaleSection = bounds.removeFromRight(config.getScaleSectionWidth());
    voiceSection = bounds.removeFromRight(config.getVoiceSectionWidth());

    keys->setBounds(bounds);
    // The 1 is the divider paint() draws at the scale section's left edge.
    scale->setBounds(scaleSection.withTrimmedLeft(1 + config.getSectionGap()));
    voices->setBounds(voiceSection.withTrimmedLeft(config.getSectionGap()).withTrimmedRight(config.getSectionGap()));

    auto wheels = wheelSection;
    auto labelColumn = wheels.removeFromLeft(config.getRangeLabelWidth());
    bendUpLabel->setBounds(labelColumn.removeFromTop(config.getRangeLabelHeight()));
    bendDownLabel->setBounds(labelColumn.removeFromBottom(config.getRangeLabelHeight()));

    wheels.removeFromLeft(config.getWheelGap());
    pitchWheel->setBounds(wheels.removeFromLeft(config.getWheelWidth()));
    wheels.removeFromLeft(config.getWheelGap());
    modWheel->setBounds(wheels.removeFromLeft(config.getWheelWidth()));
}
