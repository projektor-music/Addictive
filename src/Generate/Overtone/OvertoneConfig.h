/*
  ==============================================================================

    OvertoneConfig.h
    Created: 26 Jul 2026
    Author:  projektor-music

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

    No color fields and no fixed size: the component paints nothing of its own beyond what
    PanelComponent draws, and its per-axis size comes from the PanelConfig that panelKey resolves.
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
    */
    OvertoneConfig(ConfigKeys::PanelType panelKey, int topRowNumerator, int topRowDenominator)
        : panelKey(panelKey), topRowNumerator(topRowNumerator), topRowDenominator(topRowDenominator)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType getPanelKey()  const { return panelKey; }
    [[nodiscard]] int getTopRowNumerator()             const { return topRowNumerator; }
    [[nodiscard]] int getTopRowDenominator()           const { return topRowDenominator; }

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
};
