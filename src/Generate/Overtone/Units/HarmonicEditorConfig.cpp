/*
  ==============================================================================

    HarmonicEditorConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicEditorConfig.h"

//==============================================================================

const FieldTable<HarmonicEditorConfig>& HarmonicEditorConfig::describeFields()
{
    static const FieldTable<HarmonicEditorConfig> table {
        Fields::member("zoomMin", &HarmonicEditorConfig::zoomMin),
        Fields::member("zoomMax", &HarmonicEditorConfig::zoomMax),
        Fields::member("zoomDefault", &HarmonicEditorConfig::zoomDefault),
        Fields::member("slopeStep", &HarmonicEditorConfig::slopeStep),
        Fields::member("slopeDefault", &HarmonicEditorConfig::slopeDefault),
        Fields::member("snapAmount", &HarmonicEditorConfig::snapAmount),
        Fields::member("scrimKey", &HarmonicEditorConfig::scrimKey),
        Fields::member("scrimOpacity", &HarmonicEditorConfig::scrimOpacity),
    };

    return table;
}
