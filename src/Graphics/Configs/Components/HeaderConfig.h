/*
  ==============================================================================

    HeaderConfig.h
    Created: 27 Jun 2026 10:27:19am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a HeaderComponent.

    A HeaderConfig is referenced (by key) from a PanelConfig. Each of its close/minimize
    buttons exists only if its optional button key is supplied; the HeaderComponent builds the
    matching ButtonTextComponent from that key.

    Floating and outline are deliberately NOT held here: both reflect runtime PanelComponent
    state, pushed onto the header via HeaderComponent::setFloating()/setOutline().

    @param closeButtonKey    Optional key for the close button; without it, no close button is shown.
    @param minimizeButtonKey Optional key for the minimize button; without it, no minimize button is shown.
    @param name              Title text drawn in the header.
    @param header            Base header color: title text and close/minimize button backgrounds.
    @param outlineMain       Primary line color for the header's button outlines.
    @param outlineAccent     Accent color for the decorative bar gradient and edge highlights.
    @param isItalic          When true, the title text is rendered italic.
    @param textHeight        Height of the title text in pixels. Also added to textOffset to derive the header height.
    @param textOffset        Left x-offset of the title text in pixels. Also added to textHeight to derive the header height.
    @param resizes           Whether the header rescales with its parent (true) or keeps a fixed shape (false).
*/
class HeaderConfig
{
public:
    /**
        @param closeButtonKey    Optional key for the close button; without it, no close button is shown.
        @param minimizeButtonKey Optional key for the minimize button; without it, no minimize button is shown.
        @param name              Title text drawn in the header.
        @param header            Base header color: title text and close/minimize button backgrounds.
        @param outlineMain       Primary line color for the header's button outlines.
        @param outlineAccent     Accent color for the decorative bar gradient and edge highlights.
        @param isItalic          When true, the title text is rendered italic.
        @param textHeight        Height of the title text in pixels. Also added to textOffset to derive the header height.
        @param textOffset        Left x-offset of the title text in pixels. Also added to textHeight to derive the header height.
        @param resizes           Whether the header rescales with its parent (true) or keeps a fixed shape (false).
    */
    HeaderConfig(std::optional<ConfigKeys::ButtonTextType> closeButtonKey, std::optional<ConfigKeys::ButtonTextType> minimizeButtonKey,
                 juce::String name, ColorManager::Type header, ColorManager::Type outlineMain,
                 ColorManager::Type outlineAccent, bool isItalic, int textHeight, int textOffset, bool resizes)
        : closeButtonKey(closeButtonKey), minimizeButtonKey(minimizeButtonKey),
          name(std::move(name)), header(header), outlineMain(outlineMain), outlineAccent(outlineAccent),
          italic(isItalic), textHeight(textHeight), textOffset(textOffset), resizable(resizes)
    {
    }

    [[nodiscard]] bool hasCloseButton()                       const { return closeButtonKey.has_value(); }
    [[nodiscard]] bool hasMinimizeButton()                    const { return minimizeButtonKey.has_value(); }
    [[nodiscard]] ConfigKeys::ButtonTextType getCloseButtonKey()    const { return *closeButtonKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getMinimizeButtonKey() const { return *minimizeButtonKey; }
    [[nodiscard]] juce::String getName()                     const { return name; }
    [[nodiscard]] ColorManager::Type getHeader()             const { return header; }
    [[nodiscard]] ColorManager::Type getOutlineMain()        const { return outlineMain; }
    [[nodiscard]] ColorManager::Type getOutlineAccent()      const { return outlineAccent; }
    [[nodiscard]] bool isItalic()                            const { return italic; }
    [[nodiscard]] int  getTextHeight()                       const { return textHeight; }
    [[nodiscard]] int  getTextOffset()                       const { return textOffset; }
    [[nodiscard]] bool isResizable()                         const { return resizable; }

private:
    std::optional<ConfigKeys::ButtonTextType> closeButtonKey;
    std::optional<ConfigKeys::ButtonTextType> minimizeButtonKey;
    juce::String name;
    ColorManager::Type header;
    ColorManager::Type outlineMain;
    ColorManager::Type outlineAccent;
    bool italic;
    int textHeight;
    int textOffset;
    bool resizable;
};
