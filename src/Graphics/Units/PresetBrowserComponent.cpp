/*
  ==============================================================================

    PresetBrowserComponent.cpp
    Created: 30 Jun 2026 7:41:37pm
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PresetBrowserComponent.h"

namespace
{
    // Phosphor (regular) private-use-area codepoints -- see res/Fonts/Icon.otf.
    constexpr juce::juce_wchar iconCaretLeft  = 0xE138;
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
    constexpr juce::juce_wchar iconList       = 0xE2F0;
}

//==============================================================================

PresetBrowserComponent::PresetBrowserComponent(ConfigKeys::PresetType type, ParameterRegistry& registry)
{
    backButton = std::make_unique<ButtonIconComponent>(ConfigKeys::PresetBrowserButtonIcon, juce::String::charToString(iconCaretLeft));
    addAndMakeVisible(backButton.get());
    backButton->onClick = [this]() { if (onBack) onBack(); };

    forwardButton = std::make_unique<ButtonIconComponent>(ConfigKeys::PresetBrowserButtonIcon, juce::String::charToString(iconCaretRight));
    addAndMakeVisible(forwardButton.get());
    forwardButton->onClick = [this]() { if (onForward) onForward(); };

    menuButton = std::make_unique<ButtonIconComponent>(ConfigKeys::PresetBrowserButtonIcon, juce::String::charToString(iconList));
    addAndMakeVisible(menuButton.get());
    menuButton->onClick = [this]() { if (onMenu) onMenu(); };
}

PresetBrowserComponent::~PresetBrowserComponent()
{
}

void PresetBrowserComponent::paint (juce::Graphics& g)
{
}

void PresetBrowserComponent::resized()
{
    int sz = getHeight();
    backButton->setBounds(0, 0, sz, sz);
    forwardButton->setBounds(sz, 0, sz, sz);
    menuButton->setBounds(getWidth() - sz, 0, sz, sz);
}
