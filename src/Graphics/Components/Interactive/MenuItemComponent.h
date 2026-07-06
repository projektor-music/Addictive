/*
  ==============================================================================

    MenuItemComponent.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/MenuItemConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/*
*/

class MenuItemComponent  : public BaseInteractiveComponent
{
public:
    // One row inside an opened MenuDropdownComponent. label and index are per-instance content
    // supplied at construction — a MenuItemConfig styles every row built from the same key.
    MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index);
    ~MenuItemComponent() override;

    [[nodiscard]] int getIndex() const { return index; }

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const MenuItemConfig& config;
    juce::String label;
    int index;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuItemComponent)
};
