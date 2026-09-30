/*
  ==============================================================================

    OvertoneConfig.h
    Created: 26 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Layout data for an OvertoneComponent: the panel it is drawn as, and how its interior splits.

    Holds the panel key as a CHILD KEY rather than the component taking two separate config
    arguments. OvertoneComponent derives PanelComponent, so it needs a PanelConfig as well as its
    own; routing that through this config keeps every construction site to one key, and matches how
    TuningConfig holds its four children's keys. The component passes getPanelKey() straight up to
    its base.

    That indirection is also what keeps OvertoneComponent-specific values out of PanelConfig, which
    is shared by every panel in the plugin -- a topRow field added there would attach this
    generator's proportions to WaveformDisplayPanel, OutputSectionPanel and the rest.

    **It owns two drawn things, and their numbers are here rather than borrowed.** The generator's
    exit arrow -- the stroke leaving the chain's locked slot upward into the tuning column -- is
    drawn by OvertoneComponent, so its thickness, arrowhead and colour are authored here. Reaching
    into EffectsStripConfig for them instead would look like reuse and would make either config
    un-retunable: the strip's numbers describe a flow BETWEEN slots and this one describes a single
    exit. They are deliberately given the same values today, so the two read as one system.

    The second is the rule between the top row and the chain strip. It has a colour and no geometry
    here, because its geometry is entirely derived -- one row, the content width, directly above the
    strip -- and nothing about it is a tuning decision.

    No fixed size: the component's per-axis size comes from the PanelConfig that panelKey resolves.
*/
class OvertoneConfig
{
public:
    /**
        @param panelKey           Key for the PanelConfig this component is drawn as, passed up to
                                  PanelComponent.
        @param topRowNumerator    How many of `topRowDenominator` vertical divisions the editor row
                                  takes; the remainder is left for whatever sits below it.
        @param topRowDenominator  Total vertical divisions the content area is split into.
        @param arrowThickness     Stroke width of the exit arrow, in pixels.
        @param arrowLength        How far back from its tip the arrowhead's two strokes reach.
        @param arrowWidth         How far from the stem's centre line those strokes spread.
        @param arrowGap           Clear pixels between the arrow and each of the two things it runs
                                  between.
        @param arrowKey           Colour of the exit arrow. One colour and no state: the arrow never
                                  dims, which is the whole reason it is drawn here rather than among
                                  the chain strip's occupancy-coloured flow paths.
        @param dividerKey         Colour of the rule between the top row and the chain strip.
    */
    OvertoneConfig(ConfigKeys::PanelType panelKey, int topRowNumerator, int topRowDenominator,
                   float arrowThickness, int arrowLength, int arrowWidth, int arrowGap,
                   ConfigKeys::StateColorType arrowKey, ConfigKeys::StateColorType dividerKey)
        : panelKey(panelKey), topRowNumerator(topRowNumerator), topRowDenominator(topRowDenominator),
          arrowThickness(arrowThickness), arrowLength(arrowLength), arrowWidth(arrowWidth),
          arrowGap(arrowGap), arrowKey(arrowKey), dividerKey(dividerKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType getPanelKey()  const { return panelKey; }
    [[nodiscard]] int getTopRowNumerator()             const { return topRowNumerator; }
    [[nodiscard]] int getTopRowDenominator()           const { return topRowDenominator; }
    [[nodiscard]] float getArrowThickness()            const { return arrowThickness; }
    [[nodiscard]] int getArrowLength()                 const { return arrowLength; }
    [[nodiscard]] int getArrowWidth()                  const { return arrowWidth; }

    /**
        Clear pixels between the arrow and whatever it points from and towards.

        The same gap at both ends deliberately: the arrow is one mark spanning one empty band, and an
        asymmetric pair of gaps reads as the arrow belonging to whichever end it sits nearer.
    */
    [[nodiscard]] int getArrowGap()                    const { return arrowGap; }
    [[nodiscard]] ConfigKeys::StateColorType getArrowKey() const { return arrowKey; }

    /**
        Colour of the rule between the top row and the chain strip.

        One colour and no state, like the arrow: the divider never dims and nothing selects it. Its
        own key rather than a top-row panel's outline key, so retuning either cannot silently move
        the other -- and so that the key survives a panel whose outline is turned transparent, which
        is exactly how the line went missing above the tuning column in the first place.
    */
    [[nodiscard]] ConfigKeys::StateColorType getDividerKey() const { return dividerKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const OvertoneConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<OvertoneConfig>& describeFields()
    {
        static const FieldTable<OvertoneConfig> table {
            Fields::member("panelKey", &OvertoneConfig::panelKey),
            Fields::member("topRowNumerator", &OvertoneConfig::topRowNumerator),
            Fields::member("topRowDenominator", &OvertoneConfig::topRowDenominator),
            Fields::member("arrowThickness", &OvertoneConfig::arrowThickness, FieldBounds::nonNegative()),
            Fields::member("arrowLength", &OvertoneConfig::arrowLength),
            Fields::member("arrowWidth", &OvertoneConfig::arrowWidth, FieldBounds::nonNegative()),
            Fields::member("arrowGap", &OvertoneConfig::arrowGap, FieldBounds::nonNegative()),
            Fields::member("arrowKey", &OvertoneConfig::arrowKey),
            Fields::member("dividerKey", &OvertoneConfig::dividerKey),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    int topRowNumerator;
    int topRowDenominator;
    float arrowThickness;
    int arrowLength;
    int arrowWidth;
    int arrowGap;
    ConfigKeys::StateColorType arrowKey;
    ConfigKeys::StateColorType dividerKey;
};
