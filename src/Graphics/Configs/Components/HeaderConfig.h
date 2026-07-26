/*
  ==============================================================================

    HeaderConfig.h
    Created: 27 Jun 2026 10:27:19am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a HeaderComponent.

    A HeaderConfig is referenced (by key) from a PanelConfig. Each of its close/minimize
    buttons and its preset browser exists only if its optional key is supplied; the
    HeaderComponent builds the matching ButtonTextComponent/PresetBrowserComponent from that key.

    Floating is deliberately NOT held here: it reflects runtime PanelComponent state, pushed
    onto the header via HeaderComponent::setFloating(). The header's own top edge is an
    unconditional visual (see HeaderComponent::paint()), not pushed state.

    Colour fields are StateColorType keys rather than raw ColorManager::Type values — each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base colour. These are single-state roles (HeaderComponent only ever reads .getBase());
    hover/select on their StateColorConfig entries stay std::nullopt. outlineMainKey and
    outlineAccentKey are different roles, not states of one another, so they stay separate
    StateColorConfig entries rather than collapsing into one.

    height is the header's own fixed total height — the single authoritative value both
    PanelComponent (to size the actual HeaderComponent) and HeaderComponent itself (to size its
    close/minimize buttons and preset browser) read, so the two can never drift out of sync.
    It is deliberately independent of textHeight/textOffset (which describe the title glyph and
    its left inset, not the component's own size) — a header with room to spare above/below its
    text is a valid, common case. It is also independent of fixedWidth/fixedHeight below (this
    class's own layoutRow()-facing per-axis fixed size, currently unconsumed by any header call
    site — every config carries the per-axis fields for uniformity, whether or not its component
    is laid out through layoutRow() yet).

    @param closeButtonKey    Optional key for the close button; without it, no close button is shown.
    @param minimizeButtonKey Optional key for the minimize button; without it, no minimize button is shown.
    @param presetBrowserKey  Optional key for a preset browser shown in the header; without it, none is shown.
    @param name              Title text drawn in the header.
    @param textKey           Key for the title text colour.
    @param outlineMainKey    Key for the header's line colour (top/bottom edges, button-area barrier).
    @param outlineAccentKey  Key for the decorative bar gradient and edge highlight colour.
    @param isItalic          When true, the title text is rendered italic.
    @param textHeight        Height of the title text in pixels.
    @param textOffset        Left x-offset of the title text in pixels.
    @param height            Fixed total height of the header component itself, in pixels.
    @param fixedWidth        Pixel width the header keeps on that axis, or std::nullopt if that axis flexes.
    @param fixedHeight       Pixel height, same rule as fixedWidth.
*/
class HeaderConfig
{
public:
    /**
        @param closeButtonKey    Optional key for the close button; without it, no close button is shown.
        @param minimizeButtonKey Optional key for the minimize button; without it, no minimize button is shown.
        @param presetBrowserKey  Optional key for a preset browser shown in the header; without it, none is shown.
        @param name              Title text drawn in the header.
        @param textKey           Key for the title text colour.
        @param outlineMainKey    Key for the header's line colour (top/bottom edges, button-area barrier).
        @param outlineAccentKey  Key for the decorative bar gradient and edge highlight colour.
        @param isItalic          When true, the title text is rendered italic.
        @param textHeight        Height of the title text in pixels.
        @param textOffset        Left x-offset of the title text in pixels.
        @param height            Fixed total height of the header component itself, in pixels.
        @param fixedWidth        Pixel width the header keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
    */
    HeaderConfig(std::optional<ConfigKeys::ButtonTextType> closeButtonKey, std::optional<ConfigKeys::ButtonTextType> minimizeButtonKey,
                 std::optional<ConfigKeys::PresetType> presetBrowserKey,
                 juce::String name, ConfigKeys::StateColorType textKey, ConfigKeys::StateColorType outlineMainKey,
                 ConfigKeys::StateColorType outlineAccentKey, bool isItalic, int textHeight, int textOffset, int height,
                 std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : closeButtonKey(closeButtonKey), minimizeButtonKey(minimizeButtonKey), presetBrowserKey(presetBrowserKey),
          name(std::move(name)), textKey(textKey), outlineMainKey(outlineMainKey), outlineAccentKey(outlineAccentKey),
          italic(isItalic), textHeight(textHeight), textOffset(textOffset), height(height),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] bool hasCloseButton()                       const { return closeButtonKey.has_value(); }
    [[nodiscard]] bool hasMinimizeButton()                    const { return minimizeButtonKey.has_value(); }
    [[nodiscard]] bool hasPresetBrowser()                     const { return presetBrowserKey.has_value(); }
    [[nodiscard]] ConfigKeys::ButtonTextType getCloseButtonKey()    const { return *closeButtonKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getMinimizeButtonKey() const { return *minimizeButtonKey; }
    [[nodiscard]] ConfigKeys::PresetType     getPresetBrowserKey()  const { return *presetBrowserKey; }
    [[nodiscard]] juce::String getName()                     const { return name; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()         const { return textKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineMainKey()  const { return outlineMainKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineAccentKey() const { return outlineAccentKey; }
    [[nodiscard]] bool isItalic()                            const { return italic; }
    [[nodiscard]] int  getTextHeight()                       const { return textHeight; }
    [[nodiscard]] int  getTextOffset()                       const { return textOffset; }
    [[nodiscard]] int  getHeight()                           const { return height; }
    [[nodiscard]] std::optional<int> getFixedWidth()         const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()        const { return fixedHeight; }

private:
    std::optional<ConfigKeys::ButtonTextType> closeButtonKey;
    std::optional<ConfigKeys::ButtonTextType> minimizeButtonKey;
    std::optional<ConfigKeys::PresetType> presetBrowserKey;
    juce::String name;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType outlineMainKey;
    ConfigKeys::StateColorType outlineAccentKey;
    bool italic;
    int textHeight;
    int textOffset;
    int height;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
