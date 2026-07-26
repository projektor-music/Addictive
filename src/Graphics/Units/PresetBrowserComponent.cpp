/*
  ==============================================================================

    PresetBrowserComponent.cpp
    Created: 30 Jun 2026 7:41:37pm
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PresetBrowserComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

namespace
{
    // Phosphor (regular) private-use-area codepoints -- see res/Fonts/Icon.otf.
    constexpr juce::juce_wchar iconCaretLeft  = 0xE138;
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
    constexpr juce::juce_wchar iconList       = 0xE2F0;
}

//==============================================================================

PresetBrowserComponent::PresetBrowserComponent(ConfigKeys::PresetType type)
    : config(ConfigFactory::getInstance().getPresetBrowserConfig(type))
{
    backButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconCaretLeft));
    addAndMakeVisible(backButton.get());
    backButton->onClick = [this]() { if (onBack) onBack(); };

    forwardButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconCaretRight));
    addAndMakeVisible(forwardButton.get());
    forwardButton->onClick = [this]() { if (onForward) onForward(); };

    menuButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconList));
    addAndMakeVisible(menuButton.get());
    menuButton->onClick = [this]() { if (onMenu) onMenu(); };

    presetDropdown = std::make_unique<MenuDropdownComponent>(config.getMenuDropdownKey(),
        std::vector<juce::String>{ "Default", "Preset 1", "Preset 2" });
    addAndMakeVisible(presetDropdown.get());
    presetDropdown->onSelect = [this](int index) { if (onPresetSelected) onPresetSelected(index); };

    applyFixedSizeFromConfig();
}

PresetBrowserComponent::~PresetBrowserComponent()
{
}

void PresetBrowserComponent::paint (juce::Graphics& g)
{
}

void PresetBrowserComponent::resized()
{
    // Buttons are square, taking their side length from the bar's height, and are carved off the
    // ends first. The dropdown then takes whatever is left, so it absorbs the whole remainder
    // rather than having a width of its own.
    const int gap = config.getGap();
    auto bounds = getLocalBounds();
    int sz = bounds.getHeight();

    backButton->setBounds(bounds.removeFromLeft(sz));
    bounds.removeFromLeft(gap);
    forwardButton->setBounds(bounds.removeFromLeft(sz));
    bounds.removeFromLeft(gap);

    menuButton->setBounds(bounds.removeFromRight(sz));
    bounds.removeFromRight(gap);

    presetDropdown->setBounds(bounds);
}
