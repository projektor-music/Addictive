/*
  ==============================================================================

    HeaderComponent.h
    Created: 27 Jun 2026 9:40:44am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/HeaderConfig.h"

#include "Graphics/Components/ButtonTextComponent.h"

//==============================================================================
/*
*/

class HeaderComponent  : public juce::Component
{
public:
    explicit HeaderComponent(ConfigKeys::HeaderType key);
    ~HeaderComponent() override;

    std::function<void()> onClose;
    std::function<void()> onMinimize;

    int getHeaderHeight() const;

    // Floating and outline are owned by the parent PanelComponent and pushed in;
    // the header is not their source of truth, so they are set, not configured.
    void setFloating(bool shouldFloat);
    void setOutline(bool shouldHaveOutline);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const HeaderConfig& config;

    bool floating = false;
    bool outline = false;

    std::unique_ptr<ButtonTextComponent> closeButton;
    std::unique_ptr<ButtonTextComponent> minimizeButton;

    static constexpr int lowerOffset = 3;

    void drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height);
    void drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderComponent)
};
