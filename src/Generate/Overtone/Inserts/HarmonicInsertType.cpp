/*
  ==============================================================================

    HarmonicInsertType.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicInsertType.h"

#include "Generate/Overtone/Units/RemapEditorComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

std::unique_ptr<juce::Component> ShippingInsertLibrary::createEditor(const int type,
                                                                     DomainStateRegistry& domainState,
                                                                     DomainStateWatcher& watcher,
                                                                     ParameterRegistry&, ModulationUiState*, HarmonicChainState&,
                                                                     const int block, const int generator) const
{
    if (! HarmonicInsertTypeInfo::isInLibrary(type))
        return nullptr;

    switch ((HarmonicInsertTypeInfo::Type) type)
    {
        case HarmonicInsertTypeInfo::Type::None:
            return nullptr;

        case HarmonicInsertTypeInfo::Type::Remap:
            return std::make_unique<RemapEditorComponent>(ConfigKeys::RemapCurveEditor, domainState,
                                                          watcher, block, generator);
    }

    return nullptr;
}

const InsertLibrary& HarmonicInsertTypeInfo::shipping()
{
    // A function-local static rather than a namespace-scope object, so it cannot be read before it
    // is constructed. The object is stateless and shared by every slot.
    static const ShippingInsertLibrary library;

    return library;
}
