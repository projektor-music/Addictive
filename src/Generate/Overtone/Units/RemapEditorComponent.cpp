/*
  ==============================================================================

    RemapEditorComponent.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "RemapEditorComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Util/Constants.h"

#include "Generate/Overtone/Inserts/RemapInsert.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /**
        The three curve values worth marking, because each is neutral for one of the three targets.

        Drawn as lines rather than as an axis label, because one curve feeds all three and there is
        no single unit to label the axis with. A user driving ratio needs to see where 0.5 is; a user
        driving volume needs to see where 1 is.
    */
    constexpr std::array<float, 3> neutralLevels { 0.0f, 0.5f, 1.0f };
}

//==============================================================================

RemapEditorComponent::RemapEditorComponent(const ConfigKeys::CurveEditorType key,
                                           DomainStateRegistry& domainState,
                                           DomainStateWatcher& watcher,
                                           const int block)
    : CurveEditorComponent(key, domainState, watcher,
                           domainState.resolve(DomainStateConfigs::insertCurveID(block)))
{
    ManualAnchor::set(*this, ManualAnchors::remap);

}

void RemapEditorComponent::appendReferencePositions(std::vector<float>& positions) const
{
    // One line per octave of harmonics, which is what makes a logarithmic axis readable at all:
    // these fall on harmonics 2, 4, 8 ... 256, so a user can see that the left half is the first
    // four and a half octaves rather than the first half of the spectrum.
    //
    // Their positions come from RemapInsert's own mapping rather than from an even division, even
    // though the two agree today. The mapping is the thing that decides where a harmonic reads the
    // curve; a grid drawn from a second copy of it would be a picture of an axis the sound does not
    // use the moment either changed.
    for (int harmonic = 2; harmonic < Constants::harmonicAmount; harmonic *= 2)
        positions.push_back(RemapInsert::harmonicToCurvePosition(harmonic - 1));
}

void RemapEditorComponent::appendReferenceValues(std::vector<float>& values) const
{
    for (const float level : neutralLevels)
        values.push_back(level);
}
