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

#include "Graphics/Components/ButtonComponent.h"
#include "Core/Managers/ColourManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================
/*
*/
class PanelComponent  : public juce::Component
{
public:
    PanelComponent();
    PanelComponent(std::string headerText,
        bool isFloating,
        bool hasHeader,
        bool hasClose,
        bool hasMinimize,
        bool hasOutline,
        bool italic,
        int textHeight,
        int textOffset,
        ColourManager::Type background,
        ColourManager::Type outlineMain,
        ColourManager::Type outlineAccent,
        ColourManager::Type header,
        ColourManager::Type selected,
        ColourManager::Type backgroundHover);
    ~PanelComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void close();
    void minimize();

protected:
    std::string headerText;
    bool isFloating;
    bool hasHeader;
    bool hasClose;
    bool hasMinimize;
    bool hasOutline;
    bool italic;
    int textHeight;
    int textOffset;

    ColourManager::Type background;
    ColourManager::Type outlineMain;
    ColourManager::Type outlineAccent;
    ColourManager::Type header;
    ColourManager::Type selected;
    ColourManager::Type backgroundHover;

private:
    int characterMultiplier = 7;
    int barrierMultiplier = 8;
    int lowerOffset = 3;
    int headerBaseline = 2;
    int oldHeight;

    bool minimized = false;

    std::unique_ptr<ButtonComponent> closeButton;
    std::unique_ptr<ButtonComponent> minimizeButton;

    void drawHeader(juce::Graphics& g, int halfY, int width, int headerHeight, int textLength);
    void mouseUp(const juce::MouseEvent& event);
    void updateChildVisibility();    
    void drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height);
    void drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height);
        
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelComponent)
};
