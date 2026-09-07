/*
  ==============================================================================

    OvertoneConfig.h
    Created: 26 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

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

    **It does own one drawn thing, and its numbers are here rather than borrowed.** The generator's
    exit arrow -- the stroke leaving the chain's locked slot upward into the tuning column -- is
    drawn by OvertoneComponent, so its thickness, arrowhead and colour are authored here. Reaching
    into EffectsStripConfig for them instead would look like reuse and would make either config
    un-retunable: the strip's numbers describe a flow BETWEEN slots and this one describes a single
    exit. They are deliberately given the same values today, so the two read as one system.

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
    */
    OvertoneConfig(ConfigKeys::PanelType panelKey, int topRowNumerator, int topRowDenominator,
                   float arrowThickness, int arrowLength, int arrowWidth, int arrowGap,
                   ConfigKeys::StateColorType arrowKey)
        : panelKey(panelKey), topRowNumerator(topRowNumerator), topRowDenominator(topRowDenominator),
          arrowThickness(arrowThickness), arrowLength(arrowLength), arrowWidth(arrowWidth),
          arrowGap(arrowGap), arrowKey(arrowKey)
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
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const OvertoneConfig&) const = default;

private:
    ConfigKeys::PanelType panelKey;
    int topRowNumerator;
    int topRowDenominator;
    float arrowThickness;
    int arrowLength;
    int arrowWidth;
    int arrowGap;
    ConfigKeys::StateColorType arrowKey;
};
