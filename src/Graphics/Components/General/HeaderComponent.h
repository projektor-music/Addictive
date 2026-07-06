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

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"

//==============================================================================
/*
*/

class HeaderComponent  : public BaseComponent
{
public:
    explicit HeaderComponent(ConfigKeys::HeaderType key);
    ~HeaderComponent() override;

    std::function<void()> onClose;
    std::function<void()> onMinimize;

    int getHeaderHeight() const;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    // Floating is owned by the parent PanelComponent and pushed in; the header is
    // not its source of truth, so it is set, not configured. The header's own top
    // edge is an unconditional visual (see paint()), not pushed state.
    void setFloating(bool shouldFloat);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const HeaderConfig& config;

    bool floating = false;

    std::unique_ptr<ButtonTextComponent> closeButton;
    std::unique_ptr<ButtonTextComponent> minimizeButton;
    std::unique_ptr<PresetBrowserComponent> presetBrowser;

    void drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height) const;
    void drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height) const;

    // Total width reserved on the right edge for whichever of close/minimize/presetBrowser are
    // present, laid out sequentially right-to-left in resized(). Used to keep the decorative
    // bars (drawHeaderBars/drawHeaderBarsFloating) from drawing behind them.
    int rightReservedWidth() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderComponent)
};
