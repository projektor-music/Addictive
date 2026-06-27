/*
  ==============================================================================

    HeaderComponent.h
    Created: 27 Jun 2026 9:40:44am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/HeaderConfig.h"

#include "Graphics/Components/ButtonComponent.h"

//==============================================================================
/*
*/

class HeaderComponent  : public juce::Component
{
public:
    HeaderComponent(const HeaderConfig& config, bool isFloating, bool hasOutline);
    ~HeaderComponent() override;

    std::function<void()> onClose;
    std::function<void()> onMinimize;

    int getHeaderHeight() const;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const HeaderConfig& config;
    bool isFloating;
    bool hasOutline;

    std::unique_ptr<ButtonComponent> closeButton;
    std::unique_ptr<ButtonComponent> minimizeButton;

    static constexpr int lowerOffset = 3;

    void drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height);
    void drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderComponent)
};
