/*
  ==============================================================================

    KeyboardStripComponent.cpp
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#include "KeyboardStripComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

KeyboardStripComponent::KeyboardStripComponent(ConfigKeys::KeyboardStripType key, KeyboardInput& input,
                                               DomainStateRegistry& domainState, DomainStateWatcher& watcher)
    : config(ConfigFactory::getInstance().getKeyboardStripConfig(key))
{
    keys = std::make_unique<PianoKeysComponent>(config, input);
    addAndMakeVisible(keys.get());

    scale = std::make_unique<KeyboardScaleComponent>(config.getScaleMenuKey(), domainState, watcher);
    addAndMakeVisible(scale.get());

    scale->onChoiceChanged = [this] { keys->setScaleChoice(scale->getChoice()); };
    keys->setScaleChoice(scale->getChoice());
}

void KeyboardStripComponent::setQwertyEnabled(bool enabled)
{
    keys->setQwertyEnabled(enabled);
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
    scale->setBounds(scaleSection);
}
