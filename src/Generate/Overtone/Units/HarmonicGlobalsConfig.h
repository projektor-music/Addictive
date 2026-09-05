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

    **No fixed-size fields, and that is a contract rather than an omission.** Every slot in the chain
    is sized by the strip, which divides what is left of the bar after its gutters -- so a slot
    declaring its own width would put two owners on one number and leave whichever ran last to win.
    The PanelConfig this key resolves declares neither axis for the same reason.

    Two column heights and one gap, all in pixels. Type does not scale with a ratio -- a label and a
    readout need the height their font needs -- and the two together imply the slot's MINIMUM
    COMFORTABLE HEIGHT: header + padding * 2 + labelHeight + valueHeight. Below that the columns have
    no slack left and the group stops being centred; above it, the extra goes evenly above and below.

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
                             PanelComponent. Its header key is what draws the slot's name.
        @param valueKey      Key SHARED by all three value fields. One key, because the three differ
                             only in which parameter each is handed, which is per-instance content
                             rather than style.
        @param descriptorKey Key SHARED by all three descriptor labels, for the same reason.
        @param labelHeight   Pixel height of a column's descriptor row.
        @param valueHeight   Pixel height of a column's value row.
        @param columnGap     Pixel gap between neighbouring columns, taken from the inside of their
                             shared edges and on top of the two widget margins already meeting there.
        @param paddingKey    Key for the slot's padding -- the band inside its own border that the
                             columns are laid out within -- or std::nullopt for none.
    */
    HarmonicGlobalsConfig(ConfigKeys::PanelType panelKey,
                          ConfigKeys::TextLabelDraggableType valueKey,
                          ConfigKeys::TextLabelStaticType descriptorKey,
                          int labelHeight, int valueHeight, int columnGap,
                          std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), valueKey(valueKey), descriptorKey(descriptorKey),
          labelHeight(labelHeight), valueHeight(valueHeight), columnGap(columnGap),
          paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType              getPanelKey()      const { return panelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getValueKey()      const { return valueKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getDescriptorKey() const { return descriptorKey; }
    [[nodiscard]] int getLabelHeight() const { return labelHeight; }
    [[nodiscard]] int getValueHeight() const { return valueHeight; }
    [[nodiscard]] int getColumnGap()   const { return columnGap; }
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
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
