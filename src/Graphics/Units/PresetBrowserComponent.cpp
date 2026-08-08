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
    presetDropdown->onSelect = [this](const juce::String& id) { if (onPresetSelected) onPresetSelected(id); };

    applyFixedSizeFromConfig();
}

void PresetBrowserComponent::paint (juce::Graphics& g)
{
    // One fill across the whole strip. Before this, the browser painted nothing at all and what
    // read as its background was each child filling its own bounds -- so the gaps resized() leaves
    // between the buttons and the dropdown showed the host straight through.
    //
    // fillRect(getBorderBounds()) rather than fillAll(): this component carries a margin, and
    // fillAll() would flood that band too.
    // Resolved the long way rather than through resolveColor(): that helper lives on
    // BaseInteractiveComponent, and this is a plain BaseComponent with no hover or press state to
    // resolve against -- the base color is the only one this strip ever draws.
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    g.setColour(ColorManager::getInstance().get(background.getBase()));
    g.fillRect(getBorderBounds());
}

void PresetBrowserComponent::resized()
{
    // Buttons are square, taking their side length from the bar's height, and are carved off the
    // ends first. The dropdown then takes whatever is left, so it absorbs the whole remainder
    // rather than having a width of its own.
    //
    // There is no spacing arithmetic here any more: every child carries its own margin and paints
    // inside it, so the slots handed out below are simply laid end to end and the gaps fall out of
    // the margins meeting. A slot is the square side length plus that child's own margin, because a
    // margin sits inside the child's bounds -- handing it exactly `side` would render `side` minus
    // the margin and shrink the button instead of spacing it.
    // getContentBounds(), not getLocalBounds(): this component's own margin is what keeps it clear of
    // the header strip hosting it. The host hands over a slot of its full height and the browser
    // declines to fill it, rather than the host shrinking the slot on the browser's behalf.
    auto bounds = getContentBounds();
    const int side = bounds.getHeight();

    backButton->setBounds(bounds.removeFromLeft(side + backButton->getTotalMarginWidth()));
    forwardButton->setBounds(bounds.removeFromLeft(side + forwardButton->getTotalMarginWidth()));
    menuButton->setBounds(bounds.removeFromRight(side + menuButton->getTotalMarginWidth()));

    presetDropdown->setBounds(bounds);
}
