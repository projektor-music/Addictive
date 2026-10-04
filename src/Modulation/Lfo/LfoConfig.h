/*
  ==============================================================================

    LfoConfig.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Layout data for an LfoComponent, the drawable LFO's card.

    Holds its children's keys rather than their configs -- the curve editor, the two setting
    dropdowns, the rate field and the pop-out button -- which is what keeps this file free of any
    ConfigFactory include and so free of the circular dependency that would otherwise follow. It
    carries the panel key the same way, so the card takes one key rather than two.

    **No colours of its own, and the type accent is why that is worth stating.** The card's shell
    colours live on its PanelConfig, whose outline key IS the LFO's type accent -- so the accent is
    shared outright rather than copied here, the same arrangement the anchor envelope uses for its
    protection cue and for the same reason: a colour held in two places is a colour that can drift.

    One dropdown key for both dropdowns, not two: the trigger and the timebase sit in one row of one
    card and differ only in what they list, and two keys that could diverge would be two things to
    keep in step for no gain.

    **The control row is authored in pixels and the editor takes whatever is left**, which is the
    same rule HarmonicGlobalsConfig's two row heights follow: a row of type does not scale with a
    ratio. It was a ratio, and a 0.74 share of 175px of content left the row at 45px while its own
    comment claimed 22 -- a number that had stopped being true without anything noticing. The graph
    is the one thing in the card that can absorb an arbitrary height, so it is the one that does.

    **The bottom row's three controls take equal thirds of what the pop-out button leaves**, so they
    line up with the grid strip's three columns above them. The button's width is the one width in
    the row that is authored: it is square, and its shape is its meaning.
*/
class LfoConfig
{
public:
    /**
        @param panelKey          Key for the card's own panel shell, whose outline carries the type accent.
        @param editorKey         Key for the curve editor filling the card's face.
        @param menuKey           Key shared by the trigger and timebase dropdowns.
        @param rateFieldKey      Key for the rate readout, which shows either a frequency or a division.
        @param popOutButtonKey   Key for the button that opens the curve in a floating window.
        @param controlRowHeight  Pixel height of the card's bottom control row. The editor takes
                                 whatever the row and its gap leave over.
        @param controlRowGap     Pixel gap between the control row and the editor above it, and the
                                 pop-out button's inset from the graph's corner.
        @param popOutButtonWidth Pixel width of the pop-out button, which is square.
        @param fixedWidth        Pixel width the card keeps on that axis, or std::nullopt if it flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
        @param paddingKey        Key for the card's padding -- the band inside its border that the
                                 editor and control row are laid out within -- or std::nullopt for none.
        @param labelKey          Style shared by the three labels naming the bottom row's controls.
        @param labelHeight       Pixel height of that row's descriptor band.
    */
    LfoConfig(ConfigKeys::PanelType panelKey, ConfigKeys::CurveEditorType editorKey,
              ConfigKeys::MenuDropdownType menuKey, ConfigKeys::TextLabelDraggableType rateFieldKey,
              ConfigKeys::ButtonIconType popOutButtonKey,
              int controlRowHeight, int controlRowGap,
              int popOutButtonWidth,
              std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
              std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
              ConfigKeys::TextLabelStaticType labelKey = ConfigKeys::LfoTextLabelStatic,
              int labelHeight = 0)
        : panelKey(panelKey), editorKey(editorKey), menuKey(menuKey), rateFieldKey(rateFieldKey),
          popOutButtonKey(popOutButtonKey), controlRowHeight(controlRowHeight),
          controlRowGap(controlRowGap), popOutButtonWidth(popOutButtonWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey),
          labelKey(labelKey), labelHeight(labelHeight)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType                getPanelKey()        const { return panelKey; }
    [[nodiscard]] ConfigKeys::CurveEditorType          getEditorKey()       const { return editorKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType         getMenuKey()         const { return menuKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType   getRateFieldKey()    const { return rateFieldKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType           getPopOutButtonKey() const { return popOutButtonKey; }
    [[nodiscard]] int   getControlRowHeight() const { return controlRowHeight; }
    [[nodiscard]] int   getControlRowGap()     const { return controlRowGap; }
    [[nodiscard]] int   getPopOutButtonWidth() const { return popOutButtonWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getLabelKey()    const { return labelKey; }
    [[nodiscard]] int                             getLabelHeight() const { return labelHeight; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const LfoConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<LfoConfig>& describeFields()
    {
        static const FieldTable<LfoConfig> table {
            Fields::member("panelKey", &LfoConfig::panelKey),
            Fields::member("editorKey", &LfoConfig::editorKey),
            Fields::member("menuKey", &LfoConfig::menuKey),
            Fields::member("rateFieldKey", &LfoConfig::rateFieldKey),
            Fields::member("popOutButtonKey", &LfoConfig::popOutButtonKey),
            Fields::member("controlRowHeight", &LfoConfig::controlRowHeight, FieldBounds::nonNegative()),
            Fields::member("controlRowGap", &LfoConfig::controlRowGap, FieldBounds::nonNegative()),
            Fields::member("popOutButtonWidth", &LfoConfig::popOutButtonWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &LfoConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &LfoConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &LfoConfig::paddingKey),
            Fields::member("labelKey", &LfoConfig::labelKey),
            Fields::member("labelHeight", &LfoConfig::labelHeight, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::CurveEditorType editorKey;
    ConfigKeys::MenuDropdownType menuKey;
    ConfigKeys::TextLabelDraggableType rateFieldKey;
    ConfigKeys::ButtonIconType popOutButtonKey;
    int   controlRowHeight;
    int   controlRowGap;
    int   popOutButtonWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    ConfigKeys::TextLabelStaticType labelKey;
    int labelHeight;
};
