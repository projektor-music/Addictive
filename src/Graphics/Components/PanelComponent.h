/*
  ==============================================================================

    PanelComponent.h
    Created: 26 Oct 2025 5:54:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <string.h>

#include "Graphics/Configs/PanelConfig.h"
#include "Graphics/Components/ButtonComponent.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================
/*
*/

class PanelComponent  : public juce::Component
{
public:
    explicit PanelComponent(const PanelConfig& config);
    /*
    PanelComponent(std::string headerText,
        bool isFloating,
        bool hasHeader,
        bool hasClose,
        bool hasMinimize,
        bool hasOutline,
        bool italic,
        int textHeight,
        int textOffset,
        ColorManager::Type background,
        ColorManager::Type outlineMain,
        ColorManager::Type outlineAccent,
        ColorManager::Type header,
        ColorManager::Type selected,
        ColorManager::Type backgroundHover);
    */
    ~PanelComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void close();
    void minimize();

protected:
    const PanelConfig& config;

private:
    int characterMultiplier = 7;
    int barrierMultiplier = 8;
    int lowerOffset = 3;
    int headerBaseline = 2;
    int oldHeight;

    bool minimized = false;

    std::unique_ptr<ButtonComponent> closeButton;
    std::unique_ptr<ButtonComponent> minimizeButton;

    void mouseUp(const juce::MouseEvent& event);
    void updateChildVisibility();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelComponent)
};
