/*
  ==============================================================================

    HeaderConfig.h
    Created: 27 Jun 2026 10:27:19am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/Components/ButtonConfig.h"

//==============================================================================

/**
    Visual style data for a HeaderComponent.

    A HeaderConfig is held by value inside a PanelConfig's std::optional. Its
    presence there is what tells a PanelComponent to build and render a header at
    all; std::nullopt means a headerless panel. It embeds the ButtonConfig used for
    its own close/minimize buttons.

    Floating and outline are deliberately NOT held here: both reflect runtime
    PanelComponent state. The owning panel is their single source of truth and
    pushes them onto the header via HeaderComponent::setFloating()/setOutline().

    @param name           Title text drawn in the header.
    @param header         Base header colour: used for the title text and as the close/minimize button backgrounds.
    @param outlineMain    Primary line colour for the header's button outlines.
    @param outlineAccent  Accent colour for the decorative bar gradient and edge highlights.
    @param hasClose       When true, the header shows a close (X) button wired to the panel's close().
    @param hasMinimize    When true, the header shows a minimize (-) button wired to the panel's minimize().
    @param isItalic       When true, the title text is rendered italic.
    @param textHeight     Height of the title text in pixels. Also added to textOffset to derive the header height.
    @param textOffset     Left x-offset of the title text in pixels. Also added to textHeight to derive the header height.
    @param buttonConfig   Style for the close/minimize buttons.
    @param resizes        Whether the header rescales with its parent (true) or keeps a fixed shape (false).
*/
class HeaderConfig
{
public:
    /**
        @param name           Title text drawn in the header.
        @param header         Base header colour: used for the title text and as the close/minimize button backgrounds.
        @param outlineMain    Primary line colour for the header's button outlines.
        @param outlineAccent  Accent colour for the decorative bar gradient and edge highlights.
        @param hasClose       When true, the header shows a close (X) button wired to the panel's close().
        @param hasMinimize    When true, the header shows a minimize (-) button wired to the panel's minimize().
        @param isItalic       When true, the title text is rendered italic.
        @param textHeight     Height of the title text in pixels. Also added to textOffset to derive the header height.
        @param textOffset     Left x-offset of the title text in pixels. Also added to textHeight to derive the header height.
        @param buttonConfig   Style for the close/minimize buttons.
        @param resizes        Whether the header rescales with its parent (true) or keeps a fixed shape (false).
    */
    HeaderConfig(juce::String name, ColorManager::Type header, ColorManager::Type outlineMain, ColorManager::Type outlineAccent,
    bool hasClose, bool hasMinimize, bool isItalic, int textHeight, int textOffset, ButtonConfig buttonConfig, bool resizes);
    ~HeaderConfig();

    [[nodiscard]] juce::String getName()                    const { return name; }
    [[nodiscard]] ColorManager::Type getHeader()            const { return header; }
    [[nodiscard]] ColorManager::Type getOutlineMain()       const { return outlineMain; }
    [[nodiscard]] ColorManager::Type getOutlineAccent()     const { return outlineAccent; }
    [[nodiscard]] bool hasClose()                           const { return close; }
    [[nodiscard]] bool hasMinimize()                        const { return minimize; }
    [[nodiscard]] bool isItalic()                           const { return italic; }
    [[nodiscard]] int  getTextHeight()                      const { return textHeight; }
    [[nodiscard]] int  getTextOffset()                      const { return textOffset; }
    [[nodiscard]] const ButtonConfig& getButtonConfig()     const { return buttonConfig; }
    [[nodiscard]] bool isResizable()                        const { return resizable; }

private:
    juce::String name;
    ColorManager::Type header;
    ColorManager::Type outlineMain;
    ColorManager::Type outlineAccent;
    bool close;
    bool minimize;
    bool italic;
    int textHeight;
    int textOffset;
    ButtonConfig buttonConfig;
    bool resizable;
};
