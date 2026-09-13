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

    Proportions are ratios rather than pixel counts, so the split survives the card being given a
    different size. Spacing, by contrast, belongs to the box model: this file says how the card
    DIVIDES, and the edge keys say how far things sit apart.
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
        @param editorHeightRatio Share of the card's content height given to the editor, 0..1. The
                                 control row takes the remainder.
        @param menuWidth         Pixel width of each of the two dropdowns.
        @param rateFieldWidth    Pixel width of the rate readout.
        @param popOutButtonWidth Pixel width of the pop-out button, which is square.
        @param fixedWidth        Pixel width the card keeps on that axis, or std::nullopt if it flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
        @param paddingKey        Key for the card's padding -- the band inside its border that the
                                 editor and control row are laid out within -- or std::nullopt for none.
    */
    LfoConfig(ConfigKeys::PanelType panelKey, ConfigKeys::CurveEditorType editorKey,
              ConfigKeys::MenuDropdownType menuKey, ConfigKeys::TextLabelDraggableType rateFieldKey,
              ConfigKeys::ButtonIconType popOutButtonKey,
              float editorHeightRatio, int menuWidth, int rateFieldWidth, int popOutButtonWidth,
              std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
              std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), editorKey(editorKey), menuKey(menuKey), rateFieldKey(rateFieldKey),
          popOutButtonKey(popOutButtonKey), editorHeightRatio(editorHeightRatio), menuWidth(menuWidth),
          rateFieldWidth(rateFieldWidth), popOutButtonWidth(popOutButtonWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType                getPanelKey()        const { return panelKey; }
    [[nodiscard]] ConfigKeys::CurveEditorType          getEditorKey()       const { return editorKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType         getMenuKey()         const { return menuKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType   getRateFieldKey()    const { return rateFieldKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType           getPopOutButtonKey() const { return popOutButtonKey; }
    [[nodiscard]] float getEditorHeightRatio() const { return editorHeightRatio; }
    [[nodiscard]] int   getMenuWidth()         const { return menuWidth; }
    [[nodiscard]] int   getRateFieldWidth()    const { return rateFieldWidth; }
    [[nodiscard]] int   getPopOutButtonWidth() const { return popOutButtonWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const LfoConfig&) const = default;

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::CurveEditorType editorKey;
    ConfigKeys::MenuDropdownType menuKey;
    ConfigKeys::TextLabelDraggableType rateFieldKey;
    ConfigKeys::ButtonIconType popOutButtonKey;
    float editorHeightRatio;
    int   menuWidth;
    int   rateFieldWidth;
    int   popOutButtonWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
