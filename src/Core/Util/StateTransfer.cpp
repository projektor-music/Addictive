/*
  ==============================================================================

    StateTransfer.cpp
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "StateTransfer.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Modulation/ModulationRouter.h"

//==============================================================================
namespace
{
    const juce::Identifier parameterNode { "P" };
    const juce::Identifier entryNode     { "E" };
    const juce::Identifier elementNode   { "R" };
    const juce::Identifier incomingNode  { "IN" };
    const juce::Identifier outgoingNode  { "OUT" };

    const juce::Identifier indexProperty   { "index" };
    const juce::Identifier valueProperty   { "value" };
    const juce::Identifier valuesProperty  { "values" };
    const juce::Identifier activeProperty  { "active" };
    const juce::Identifier sourceProperty  { "source" };
    const juce::Identifier targetProperty  { "target" };
    const juce::Identifier depthProperty   { "depth" };
    const juce::Identifier bipolarProperty { "bipolar" };
    const juce::Identifier enabledProperty { "enabled" };
    const juce::Identifier selfProperty    { "self" };

    /** Every lane of elements [first, first + count) of `handle`, element-major. */
    juce::var readValues(const DomainStateRegistry& domainState, const DomainStateRegistry::Handle handle,
                         const int first, const int count)
    {
        juce::Array<juce::var> values;
        const int stride = domainState.getStride(handle);

        for (int element = first; element < first + count; ++element)
            for (int lane = 0; lane < stride; ++lane)
                values.add(domainState.get(handle, element, lane));

        return values;
    }

    /** Writes `values` back over elements starting at `first`, in readValues() order, stopping at the shorter end. */
    void writeValues(DomainStateRegistry& domainState, const DomainStateRegistry::Handle handle, const int first,
                     const juce::var& values)
    {
        const auto* list = values.getArray();

        if (list == nullptr)
            return;

        const int stride = juce::jmax(1, domainState.getStride(handle));
        const int elements = domainState.getElementCount(handle);

        for (int index = 0; index < list->size(); ++index)
        {
            const int element = first + index / stride;

            if (element >= elements)
                break;

            domainState.set(handle, element, (float) (*list)[index], index % stride);
        }
    }

    /** Gives `layout` the `count` target numbers starting at `base`. */
    void setRangeTargets(StateTransfer::Layout& layout, const int base, const int count)
    {
        layout.localTargetOf = [base, count](const ModTarget target)
        {
            const int number = (int) target - base;
            return juce::isPositiveAndBelow(number, count) ? number : -1;
        };

        layout.targetAt = [base](const int index) { return (ModTarget) (base + index); };
    }
}

//==============================================================================
juce::ValueTree StateTransfer::captureSettings(const Layout& layout, ParameterRegistry& parameters,
                                               const DomainStateRegistry& domainState)
{
    juce::ValueTree settings(settingsNode);
    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (int index = 0; index < layout.parameterIds.size(); ++index)
        if (auto* parameter = apvts.getParameter(layout.parameterIds[index]))
            settings.appendChild(juce::ValueTree(parameterNode, { { indexProperty, index },
                                                                  { valueProperty, parameter->getValue() } }), nullptr);

    for (int index = 0; index < layout.wholeEntryIds.size(); ++index)
    {
        const auto handle = domainState.resolve(layout.wholeEntryIds[index]);

        if (! handle.isValid())
            continue;

        settings.appendChild(juce::ValueTree(entryNode, { { indexProperty, index },
                                                          { activeProperty, domainState.getActiveCount(handle) },
                                                          { valuesProperty, readValues(domainState, handle, 0,
                                                                                       domainState.getElementCount(handle)) } }),
                             nullptr);
    }

    for (int index = 0; index < (int) layout.entryElements.size(); ++index)
    {
        const auto& [entryId, element] = layout.entryElements[(size_t) index];
        const auto handle = domainState.resolve(entryId);

        if (handle.isValid())
            settings.appendChild(juce::ValueTree(elementNode, { { indexProperty, index },
                                                                { valuesProperty, readValues(domainState, handle, element, 1) } }),
                                 nullptr);
    }

    return settings;
}

void StateTransfer::applySettings(const juce::ValueTree& settings, const Layout& layout, ParameterRegistry& parameters,
                                  DomainStateRegistry& domainState)
{
    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& child : settings)
    {
        const int index = child.getProperty(indexProperty, -1);

        if (child.hasType(parameterNode) && juce::isPositiveAndBelow(index, layout.parameterIds.size()))
        {
            if (auto* parameter = apvts.getParameter(layout.parameterIds[index]))
            {
                // Bracketed, so a host recording automation sees one gesture per pasted value.
                parameter->beginChangeGesture();
                parameter->setValueNotifyingHost((float) child.getProperty(valueProperty));
                parameter->endChangeGesture();
            }
        }
        else if (child.hasType(entryNode) && juce::isPositiveAndBelow(index, layout.wholeEntryIds.size()))
        {
            const auto handle = domainState.resolve(layout.wholeEntryIds[index]);

            if (! handle.isValid())
                continue;

            writeValues(domainState, handle, 0, child.getProperty(valuesProperty));
            domainState.setActiveCount(handle, child.getProperty(activeProperty, domainState.getActiveCount(handle)));
        }
        else if (child.hasType(elementNode) && juce::isPositiveAndBelow(index, (int) layout.entryElements.size()))
        {
            const auto& [entryId, element] = layout.entryElements[(size_t) index];
            const auto handle = domainState.resolve(entryId);

            if (handle.isValid())
                writeValues(domainState, handle, element, child.getProperty(valuesProperty));
        }
    }
}

juce::ValueTree StateTransfer::captureModulation(const Layout& layout, const ModulationRouter& router)
{
    juce::ValueTree modulation(modulationNode, { { selfProperty, (int) layout.source } });

    for (int index = 0; index < router.getAssignmentCount(); ++index)
    {
        const auto info = router.getAssignment(index);

        if (info.source == ModulationSourceId::None)
            continue;

        const int local = layout.localTargetOf ? layout.localTargetOf(info.target) : -1;

        if (local >= 0)
            modulation.appendChild(juce::ValueTree(incomingNode, { { sourceProperty, (int) info.source },
                                                                   { targetProperty, local },
                                                                   { depthProperty, info.depth },
                                                                   { bipolarProperty, info.bipolar },
                                                                   { enabledProperty, info.enabled } }), nullptr);
        else if (layout.source != ModulationSourceId::None && info.source == layout.source)
            modulation.appendChild(juce::ValueTree(outgoingNode, { { targetProperty, (int) info.target },
                                                                   { depthProperty, info.depth },
                                                                   { bipolarProperty, info.bipolar },
                                                                   { enabledProperty, info.enabled } }), nullptr);
    }

    return modulation;
}

void StateTransfer::applyModulation(const juce::ValueTree& modulation, const Layout& layout, ModulationRouter& router,
                                    DomainStateRegistry& domainState)
{
    // Back to front, since a removal closes the gap behind it.
    for (int index = router.getAssignmentCount() - 1; index >= 0; --index)
    {
        const auto info = router.getAssignment(index);
        const bool incoming = layout.localTargetOf && layout.localTargetOf(info.target) >= 0;
        const bool outgoing = layout.source != ModulationSourceId::None && info.source == layout.source;

        if (incoming || outgoing)
            router.removeAssignment(index);
    }

    const auto assignmentEntry = domainState.resolve(DomainStateConfigs::modAssignmentID);
    const auto copiedSelf = (ModulationSourceId) (int) modulation.getProperty(selfProperty, (int) ModulationSourceId::None);

    const auto add = [&](const ModulationSourceId source, const ModTarget target, const juce::ValueTree& row)
    {
        const int added = router.addAssignment(source, target, row.getProperty(depthProperty), row.getProperty(bipolarProperty));

        if (added >= 0 && assignmentEntry.isValid())
            domainState.set(assignmentEntry, added, (bool) row.getProperty(enabledProperty, true) ? 1.0f : 0.0f,
                            DomainStateConfigs::modAssignmentEnabledLane);
    };

    for (const auto& row : modulation)
    {
        if (row.hasType(incomingNode) && layout.targetAt)
        {
            // A modulator that modulated itself goes on modulating itself, not the one it was copied from.
            auto source = (ModulationSourceId) (int) row.getProperty(sourceProperty);

            if (source == copiedSelf && layout.source != ModulationSourceId::None)
                source = layout.source;

            add(source, layout.targetAt(row.getProperty(targetProperty)), row);
        }
        else if (row.hasType(outgoingNode) && layout.source != ModulationSourceId::None)
        {
            add(layout.source, (ModTarget) (int) row.getProperty(targetProperty), row);
        }
    }

    router.ensureStripsForAssignments();
}

//==============================================================================
StateTransfer::Layout StateTransfer::generatorLayout(const int generator)
{
    Layout layout;

    // Depth and amount targets are left out: they modulate an assignment rather than a control.
    layout.localTargetOf = [generator](const ModTarget target)
    {
        if (ModulationTargets::isDepthTarget(target) || ModulationTargets::isAmountTarget(target)
            || ModulationTargets::generatorOf(target) != generator)
            return -1;

        return (int) ModulationTargets::firstGeneratorTargetOf(target);
    };

    layout.targetAt = [generator](const int index)
    {
        return ModulationTargets::generatorTarget(generator, (ModTarget) index);
    };

    return layout;
}

StateTransfer::Layout StateTransfer::effectLayout(const int slot)
{
    Layout layout;
    setRangeTargets(layout, ModulationTargets::effectInstanceBase(slot), ModulationTargets::effectParamCapacity);
    return layout;
}

StateTransfer::Layout StateTransfer::insertLayout(const int generator, const int block)
{
    Layout layout;

    for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
        layout.parameterIds.add(ParameterConfigs::insertParamID(generator, block, index));

    layout.parameterIds.add(ParameterConfigs::insertDepthVolumeID(generator, block));
    layout.parameterIds.add(ParameterConfigs::insertDepthPhaseID(generator, block));
    layout.parameterIds.add(ParameterConfigs::insertDepthRatioID(generator, block));

    for (const auto& id : { DomainStateConfigs::chainTargetEnableID, DomainStateConfigs::chainPhaseCyclesID,
                            DomainStateConfigs::chainOptionsID })
        layout.entryElements.emplace_back(DomainStateConfigs::generatorEntryID(generator, id), block);

    layout.wholeEntryIds.add(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::insertCurveID(block)));

    const int base = ModulationTargets::insertBlockBase(block);

    layout.localTargetOf = [generator, base](const ModTarget target)
    {
        if (ModulationTargets::isDepthTarget(target) || ModulationTargets::isAmountTarget(target)
            || ModulationTargets::generatorOf(target) != generator)
            return -1;

        const int number = (int) ModulationTargets::firstGeneratorTargetOf(target) - base;
        return juce::isPositiveAndBelow(number, ModulationTargets::insertTargetStride) ? number : -1;
    };

    layout.targetAt = [generator, base](const int index)
    {
        return ModulationTargets::generatorTarget(generator, (ModTarget) (base + index));
    };

    return layout;
}

StateTransfer::Layout StateTransfer::lfoLayout(const int instance)
{
    Layout layout;
    layout.parameterIds.add(ParameterConfigs::lfoRateID(instance));

    for (const auto& id : { DomainStateConfigs::lfoCurveID(instance), DomainStateConfigs::lfoTimebaseID(instance),
                            DomainStateConfigs::lfoTriggerID(instance), DomainStateConfigs::lfoDivisionID(instance),
                            DomainStateConfigs::lfoGridXID(instance), DomainStateConfigs::lfoGridYID(instance),
                            DomainStateConfigs::lfoSnapID(instance) })
        layout.wholeEntryIds.add(id);

    setRangeTargets(layout, (int) ModulationTargets::lfoTarget(instance, 0), ModulationTargets::lfoTargetStride);
    layout.source = ModulationTargets::lfoSource(instance);
    return layout;
}

StateTransfer::Layout StateTransfer::envelopeLayout(const int instance)
{
    Layout layout;

    for (const auto& id : { ParameterConfigs::envAttackID(instance), ParameterConfigs::envHoldID(instance),
                            ParameterConfigs::envDecayID(instance), ParameterConfigs::envSustainID(instance),
                            ParameterConfigs::envReleaseID(instance), ParameterConfigs::envAttackTensionID(instance),
                            ParameterConfigs::envDecayTensionID(instance), ParameterConfigs::envReleaseTensionID(instance) })
        layout.parameterIds.add(id);

    setRangeTargets(layout, (int) ModulationTargets::envelopeTarget(instance, 0), ModulationTargets::envelopeTargetStride);
    layout.source = ModulationTargets::envelopeSource(instance);
    return layout;
}
