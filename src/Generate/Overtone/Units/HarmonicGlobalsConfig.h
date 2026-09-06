/*
  ==============================================================================

    HarmonicGlobalsConfig.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Layout data for a HarmonicGlobalsComponent: the panel it is drawn as, the two widget keys its
    three columns are built from, and the pixel heights and gap those columns are arranged with.

    Lives beside its component in Generate/Overtone/Units/ rather than in Graphics/Configs/Units/,
    which is the rule for a config whose component is specific to one generator: the locked slot
    belongs to the Overtone chain and no other oscillator type can hold one. OutputSectionConfig
    moved the other way in 2026-09-03 for the mirror-image reason -- its module stopped being
    generator-specific -- so the two sit in different folders on purpose.

    Holds the panel key as a CHILD KEY, the way OutputSectionConfig and OvertoneConfig do, so the
    component takes one key rather than two: HarmonicGlobalsComponent derives PanelComponent and
    passes getPanelKey() straight up to its base.

    **The WIDTH is fixed and the height is not, which reverses half of an earlier contract.** Until
    2026-09-06 no slot in the chain declared a size at all: the strip divided the bar evenly, so a
    slot declaring its own width would have put two owners on one number. The locked slot is now the
    exception, because its width has a job the strip cannot do -- lining up with the tuning column
    directly above it. It lives on the PanelConfig this key resolves rather than here, so the strip
    can read it back through the getFixedWidth() every panel already forwards. The height is still
    the strip's: the bar is one row and every slot fills it.

    Two column heights and one gap, all in pixels. Type does not scale with a ratio -- a label and a
    readout need the height their font needs -- and with the flow band they imply the slot's MINIMUM
    COMFORTABLE HEIGHT: flowBandHeight + padding * 2 + labelHeight + valueHeight. Below that the
    columns have no slack left and the group stops being centred; above it, the extra goes evenly
    above and below.

    columnGap is separation taken from the INSIDE of the columns' shared edges, so the three still
    tile the content exactly and the slot's outer inset stays its padding alone. It sits on top of
    the two widget margins already meeting between neighbours, exactly as the output module's
    toggleSpacing does.
*/
class HarmonicGlobalsConfig
{
public:
    /**
        @param panelKey      Key for the PanelConfig this slot is drawn as, passed up to
                             PanelComponent. It declares no header and carries the slot's fixed
                             width.
        @param valueKey      Key SHARED by all three value fields. One key, because the three differ
                             only in which parameter each is handed, which is per-instance content
                             rather than style.
        @param descriptorKey Key SHARED by all three descriptor labels, for the same reason.
        @param labelHeight   Pixel height of a column's descriptor row.
        @param valueHeight   Pixel height of a column's value row.
        @param columnGap     Pixel gap between neighbouring columns, taken from the inside of their
                             shared edges and on top of the two widget margins already meeting there.
        @param flowBandHeight Pixels reserved across the top of the face, above the three columns.
        @param paddingKey    Key for the slot's padding -- the band inside its own border that the
                             columns are laid out within -- or std::nullopt for none.
    */
    HarmonicGlobalsConfig(ConfigKeys::PanelType panelKey,
                          ConfigKeys::TextLabelDraggableType valueKey,
                          ConfigKeys::TextLabelStaticType descriptorKey,
                          int labelHeight, int valueHeight, int columnGap, int flowBandHeight,
                          std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), valueKey(valueKey), descriptorKey(descriptorKey),
          labelHeight(labelHeight), valueHeight(valueHeight), columnGap(columnGap),
          flowBandHeight(flowBandHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType              getPanelKey()      const { return panelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getValueKey()      const { return valueKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getDescriptorKey() const { return descriptorKey; }
    [[nodiscard]] int getLabelHeight() const { return labelHeight; }
    [[nodiscard]] int getValueHeight() const { return valueHeight; }
    [[nodiscard]] int getColumnGap()   const { return columnGap; }

    /**
        Pixels reserved across the top of the face, above the three columns.

        The corridor the generator draws its exit arrow through. Reserved HERE rather than left as
        incidental slack because the columns are vertically centred in whatever is left -- without an
        explicit reservation they would drift up into it at every height, and the arrow would be
        drawn over the labels at some sizes and not others.

        Deliberately not called "headerHeight". This slot HAD an 18px header until 2026-09-06 and the
        band happens to be a similar size; naming it after the thing it replaced would invite someone
        to put a title back in it.
    */
    [[nodiscard]] int getFlowBandHeight() const { return flowBandHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const HarmonicGlobalsConfig&) const = default;

private:
    ConfigKeys::PanelType              panelKey;
    ConfigKeys::TextLabelDraggableType valueKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    int labelHeight;
    int valueHeight;
    int columnGap;
    int flowBandHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
