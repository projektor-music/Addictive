/*
  ==============================================================================

    HeaderConfig.h
    Created: 27 Jun 2026 10:27:19am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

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
    textHeightRatio is expressed as a fraction OF that height rather than as its own pixel value,
    so the title stays proportional to the header at any height: 1.0 is the plain "as tall as the
    header" default and 0.5 renders the title at half that. This is deliberately NOT the pixel
    textHeight field the other text-rendering configs carry -- a header's font is derived from a
    dimension it already owns, which a button's is not, so it is a different concept under a
    different name rather than the same name meaning two things. textOffset stays an absolute
    pixel inset. height is also independent of fixedWidth/fixedHeight below (this
    class's own layoutRow()-facing per-axis fixed size, currently unconsumed by any header call
    site — every config carries the per-axis fields for uniformity, whether or not its component
    is laid out through layoutRow() yet).
*/
class HeaderConfig
{
public:
    /**
        @param closeButtonKey    Optional key for the close button; without it, no close button is shown.
        @param minimizeButtonKey Optional key for the minimize button; without it, no minimize button is shown.
        @param presetBrowserKey  Optional key for a preset browser shown in the header; without it, none is shown.
        @param popOutButtonKey   Optional key for a pop-out button, which opens the panel's contents in a
                                 floating window; without it, no pop-out button is shown. A header that
                                 declares one may still hide it per instance -- see
                                 HeaderComponent::setPopOutButtonVisible(), which is how a slot whose
                                 occupant has no expanded editor ends up with no button rather than a dead one.
        @param name              Title text drawn in the header.
        @param textKey           Key for the title text colour.
        @param outlineMainKey    Key for the header's line colour (top/bottom edges, button-area barrier).
        @param outlineAccentKey  Key for the decorative bar gradient and edge highlight colour.
        @param isItalic          When true, the title text is rendered italic.
        @param textHeightRatio   Title font height as a fraction of `height`; 1.0 makes the title as
                                 tall as the header, 0.5 half that.
        @param textOffset        Left x-offset of the title text in pixels.
        @param height            Fixed total height of the header component itself, in pixels.
        @param fixedWidth        Pixel width the header keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
        @param buttonStripClearance Pixels of clearance the title text and header bars keep from each
                                 button in the right-hand strip. Not a gap between the buttons: they
                                 are placed flush against one another, and this only widens what the
                                 header reserves for them.
    */
    HeaderConfig(std::optional<ConfigKeys::ButtonTextType> closeButtonKey, std::optional<ConfigKeys::ButtonTextType> minimizeButtonKey,
                 std::optional<ConfigKeys::PresetType> presetBrowserKey,
                 std::optional<ConfigKeys::ButtonTextType> popOutButtonKey,
                 juce::String name, ConfigKeys::StateColorType textKey, ConfigKeys::StateColorType outlineMainKey,
                 ConfigKeys::StateColorType outlineAccentKey, bool isItalic, float textHeightRatio, int textOffset, int height,
                 std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                 int buttonStripClearance = 2)
        : closeButtonKey(closeButtonKey), minimizeButtonKey(minimizeButtonKey), presetBrowserKey(presetBrowserKey),
          popOutButtonKey(popOutButtonKey),
          name(std::move(name)), textKey(textKey), outlineMainKey(outlineMainKey), outlineAccentKey(outlineAccentKey),
          italic(isItalic), textHeightRatio(textHeightRatio), textOffset(textOffset), height(height),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), buttonStripClearance(buttonStripClearance)
    {
    }

    [[nodiscard]] bool hasCloseButton()                       const { return closeButtonKey.has_value(); }
    [[nodiscard]] bool hasMinimizeButton()                    const { return minimizeButtonKey.has_value(); }
    [[nodiscard]] bool hasPresetBrowser()                     const { return presetBrowserKey.has_value(); }
    [[nodiscard]] bool hasPopOutButton()                      const { return popOutButtonKey.has_value(); }
    [[nodiscard]] ConfigKeys::ButtonTextType getCloseButtonKey()    const { return *closeButtonKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getMinimizeButtonKey() const { return *minimizeButtonKey; }
    [[nodiscard]] ConfigKeys::PresetType     getPresetBrowserKey()  const { return *presetBrowserKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getPopOutButtonKey()   const { return *popOutButtonKey; }
    [[nodiscard]] juce::String getName()                     const { return name; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()         const { return textKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineMainKey()  const { return outlineMainKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineAccentKey() const { return outlineAccentKey; }
    [[nodiscard]] bool isItalic()                            const { return italic; }
    [[nodiscard]] float getTextHeightRatio()                 const { return textHeightRatio; }
    [[nodiscard]] int  getTextOffset()                       const { return textOffset; }
    [[nodiscard]] int  getHeight()                           const { return height; }
    [[nodiscard]] std::optional<int> getFixedWidth()         const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()        const { return fixedHeight; }
    [[nodiscard]] int  getButtonStripClearance()             const { return buttonStripClearance; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const HeaderConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<HeaderConfig>& describeFields()
    {
        static const FieldTable<HeaderConfig> table {
            Fields::member("closeButtonKey", &HeaderConfig::closeButtonKey),
            Fields::member("minimizeButtonKey", &HeaderConfig::minimizeButtonKey),
            Fields::member("presetBrowserKey", &HeaderConfig::presetBrowserKey),
            Fields::member("popOutButtonKey", &HeaderConfig::popOutButtonKey),
            Fields::member("name", &HeaderConfig::name),
            Fields::member("textKey", &HeaderConfig::textKey),
            Fields::member("outlineMainKey", &HeaderConfig::outlineMainKey),
            Fields::member("outlineAccentKey", &HeaderConfig::outlineAccentKey),
            Fields::member("italic", &HeaderConfig::italic),
            Fields::member("textHeightRatio", &HeaderConfig::textHeightRatio, FieldBounds::nonNegative()),
            Fields::member("textOffset", &HeaderConfig::textOffset),
            Fields::member("height", &HeaderConfig::height, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &HeaderConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &HeaderConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("buttonStripClearance", &HeaderConfig::buttonStripClearance),
        };

        return table;
    }

private:
    std::optional<ConfigKeys::ButtonTextType> closeButtonKey;
    std::optional<ConfigKeys::ButtonTextType> minimizeButtonKey;
    std::optional<ConfigKeys::PresetType> presetBrowserKey;
    std::optional<ConfigKeys::ButtonTextType> popOutButtonKey;
    juce::String name;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType outlineMainKey;
    ConfigKeys::StateColorType outlineAccentKey;
    bool italic;
    float textHeightRatio;
    int textOffset;
    int height;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    int buttonStripClearance;
};
