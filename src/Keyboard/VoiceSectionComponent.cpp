/*
  ==============================================================================

    VoiceSectionComponent.cpp
    Created: 3 Oct 2026 3:02:37pm
    Author:  Projektor

  ==============================================================================
*/

#include "VoiceSectionComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // The scale units' poll rate, so every strip control follows outside writes alike.
    constexpr int watchDivisor = 4;

    // Phosphor's "keyboard" glyph.
    constexpr juce::juce_wchar iconKeyboard = 0xE2D8;
}

//==============================================================================

VoiceSectionComponent::VoiceSectionComponent(ConfigKeys::VoiceSectionType key, ParameterRegistry& registry,
                                             DomainStateRegistry& domainStateReference,
                                             DomainStateWatcher& watcherReference)
    : config(ConfigFactory::getInstance().getVoiceSectionConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    ManualAnchor::set(*this, ManualAnchors::voices);

    voiceCountHandle = domainState.resolve(DomainStateConfigs::voiceCountID);
    legatoHandle = domainState.resolve(DomainStateConfigs::legatoID);
    overlapHandle = domainState.resolve(DomainStateConfigs::glideOverlapID);
    scaledHandle = domainState.resolve(DomainStateConfigs::glideScaledID);

    jassert(voiceCountHandle.isValid() && legatoHandle.isValid() && overlapHandle.isValid() && scaledHandle.isValid());

    voicesEditable = std::make_unique<VoiceCountEditableParameter>(domainState, watcher, voiceCountHandle);
    glideEditable = std::make_unique<ApvtsEditableParameter>(
        *registry.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::glideTimeID));

    voicesCaption = std::make_unique<TextLabelStaticComponent>(config.getCaptionKey(), "Voices");
    glideCaption = std::make_unique<TextLabelStaticComponent>(config.getCaptionKey(), "Glide");
    keyboardCaption = std::make_unique<TextLabelStaticComponent>(config.getCaptionKey(), "Keyboard");
    voicesField = std::make_unique<TextLabelDraggableComponent>(config.getValueKey(), *voicesEditable);
    glideField = std::make_unique<TextLabelDraggableComponent>(config.getValueKey(), *glideEditable);
    legatoButton = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Legato");
    scaledButton = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Scaled");
    overlapButton = std::make_unique<ButtonTextComponent>(config.getModeKey(), "Always");
    keyboardButton = std::make_unique<ButtonIconComponent>(config.getKeyboardKey(),
                                                           juce::String::charToString(iconKeyboard));
    ManualAnchor::set(*legatoButton, DomainStateConfigs::legatoID);
    ManualAnchor::set(*scaledButton, DomainStateConfigs::glideScaledID);
    ManualAnchor::set(*overlapButton, DomainStateConfigs::glideOverlapID);
    ManualAnchor::set(*keyboardButton, ManualAnchors::voicesQwerty);
    keyboardButton->setTitle("Computer Keyboard");

    for (auto* child : std::initializer_list<juce::Component*> { voicesCaption.get(), glideCaption.get(),
                                                                 voicesField.get(), glideField.get(),
                                                                 legatoButton.get(), scaledButton.get(),
                                                                 overlapButton.get(), keyboardCaption.get(),
                                                                 keyboardButton.get() })
        addAndMakeVisible(child);

    legatoButton->onToggle = [this](bool on) { domainState.set(legatoHandle, 0, on ? 1.0f : 0.0f); };
    scaledButton->onToggle = [this](bool on) { domainState.set(scaledHandle, 0, on ? 1.0f : 0.0f); };

    keyboardButton->onToggle = [this](bool on)
    {
        if (onKeyboardToggled)
            onKeyboardToggled(on);
    };

    // Momentary, so a click writes the other mode and the refresh relabels it.
    overlapButton->onClick = [this]
    {
        const bool overlap = domainState.get(overlapHandle, 0) >= 0.5f;
        domainState.set(overlapHandle, 0, overlap ? 0.0f : 1.0f);
        refreshFromState();
    };

    refreshFromState();

    watcher.watch(this, voiceCountHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, legatoHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, overlapHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, scaledHandle, watchDivisor, [this] { refreshFromState(); });
}

VoiceSectionComponent::~VoiceSectionComponent()
{
    watcher.unwatchAll(this);
}

void VoiceSectionComponent::resized()
{
    auto content = getContentBounds();

    auto firstRow = content.removeFromTop(config.getRowHeight());
    content.removeFromTop(config.getRowGap());
    auto secondRow = content.removeFromTop(config.getRowHeight());
    content.removeFromTop(config.getRowGap());
    auto thirdRow = content.removeFromTop(config.getRowHeight());

    voicesCaption->setBounds(firstRow.removeFromLeft(config.getCaptionWidth()));
    voicesField->setBounds(firstRow.removeFromLeft(config.getValueWidth()));
    legatoButton->setBounds(firstRow.removeFromLeft(config.getToggleWidth()));

    glideCaption->setBounds(secondRow.removeFromLeft(config.getCaptionWidth()));
    glideField->setBounds(secondRow.removeFromLeft(config.getValueWidth()));
    scaledButton->setBounds(secondRow.removeFromLeft(config.getToggleWidth()));

    keyboardBox = thirdRow.removeFromLeft(config.getCaptionWidth() + config.getValueWidth());
    auto boxContent = keyboardBox.reduced(config.getKeyboardBoxInset());
    keyboardCaption->setBounds(boxContent.removeFromLeft(config.getCaptionWidth() - config.getKeyboardBoxInset()));
    keyboardButton->setBounds(boxContent);
    overlapButton->setBounds(thirdRow.removeFromLeft(config.getToggleWidth()));
}

void VoiceSectionComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    const auto width = config.getKeyboardBoxOutlineWidth();
    // Inset by half the outline so the stroke lands inside the box.
    const auto box = keyboardBox.toFloat().reduced(width * 0.5f);

    g.setColour(factory.getStateColorConfig(config.getKeyboardBoxBackgroundKey()).getColor(std::nullopt));
    g.fillRoundedRectangle(box, config.getKeyboardBoxRounding());
    g.setColour(factory.getStateColorConfig(config.getKeyboardBoxOutlineKey()).getColor(std::nullopt));
    g.drawRoundedRectangle(box, config.getKeyboardBoxRounding(), width);
}

void VoiceSectionComponent::setKeyboardEnabled(bool enabled)
{
    keyboardButton->setToggleState(enabled, juce::dontSendNotification);
}

void VoiceSectionComponent::refreshFromState()
{
    legatoButton->setToggleState(domainState.get(legatoHandle, 0) >= 0.5f, juce::dontSendNotification);
    scaledButton->setToggleState(domainState.get(scaledHandle, 0) >= 0.5f, juce::dontSendNotification);
    overlapButton->setLabel(domainState.get(overlapHandle, 0) >= 0.5f ? "Overlap" : "Always");
}
