/*
  ==============================================================================

    ScopePresetTarget.cpp

  ==============================================================================
*/

#include "ScopePresetTarget.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Presets/PresetFormat.h"

//==============================================================================

namespace
{
    // The same child type and property names APVTS writes, so a component preset reads like a global one.
    const juce::Identifier paramNodeID { "PARAM" };
    const juce::Identifier idProperty { "id" };
    const juce::Identifier valueProperty { "value" };

    std::vector<DomainStateRegistry::Handle> handlesExcluding(const DomainStateRegistry& domainState,
                                                              const ParameterScope scope,
                                                              const juce::StringArray& excludedEntryIds)
    {
        std::vector<DomainStateRegistry::Handle> handles;

        for (const auto handle : domainState.getHandles(scope))
            if (! excludedEntryIds.contains(domainState.getId(handle)))
                handles.push_back(handle);

        return handles;
    }
}

//==============================================================================

ScopePresetTarget::ScopePresetTarget(ParameterRegistry& parametersToUse, DomainStateRegistry& domainStateToUse,
                                     const ParameterScope scopeToUse, juce::String componentIdToUse,
                                     juce::String folderPathToUse, juce::StringArray excludedEntryIds,
                                     std::function<void(const juce::ValueTree&)> onLoadedToUse,
                                     std::function<juce::String(const juce::String&)> toStoredIdToUse)
    : parameters(parametersToUse), domainState(domainStateToUse), scope(scopeToUse),
      componentId(std::move(componentIdToUse)), folderPath(std::move(folderPathToUse)),
      parameterIds(parametersToUse.getParameterIds(scopeToUse)),
      handles(handlesExcluding(domainStateToUse, scopeToUse, excludedEntryIds)),
      onLoaded(std::move(onLoadedToUse)),
      toStoredId(std::move(toStoredIdToUse))
{
}

juce::String ScopePresetTarget::storedId(const juce::String& liveId) const
{
    return toStoredId ? toStoredId(liveId) : liveId;
}

juce::String ScopePresetTarget::getComponentId() const
{
    return componentId;
}

juce::String ScopePresetTarget::getFolderPath() const
{
    return folderPath;
}

juce::ValueTree ScopePresetTarget::capture() const
{
    juce::ValueTree root(ParameterConfigs::parameterTreeID);
    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& id : parameterIds)
    {
        if (auto* parameter = apvts.getParameter(id))
        {
            juce::ValueTree node(paramNodeID);
            node.setProperty(idProperty, storedId(id), nullptr);
            node.setProperty(valueProperty, parameter->convertFrom0to1(parameter->getValue()), nullptr);
            root.appendChild(node, nullptr);
        }
    }

    domainState.writeEntriesInto(root, handles);

    for (auto entry : root.getChildWithName(DomainStateConfigs::domainStateTreeID))
        entry.setProperty(DomainStateConfigs::entryIdProperty,
                          storedId(entry.getProperty(DomainStateConfigs::entryIdProperty)), nullptr);

    PresetFormat::stamp(root, componentId);

    return root;
}

void ScopePresetTarget::apply(const juce::ValueTree& stored)
{
    // A copy with live ids, so the entry reader and the parameter loop below stay ignorant of the mapping.
    auto state = stored.createCopy();

    if (toStoredId)
    {
        for (const auto handle : handles)
            for (auto entry : state.getChildWithName(DomainStateConfigs::domainStateTreeID))
                if (entry.getProperty(DomainStateConfigs::entryIdProperty).toString() == storedId(domainState.getId(handle)))
                    entry.setProperty(DomainStateConfigs::entryIdProperty, domainState.getId(handle), nullptr);

        for (const auto& id : parameterIds)
            if (auto node = state.getChildWithProperty(idProperty, storedId(id)); node.isValid())
                node.setProperty(idProperty, id, nullptr);
    }

    domainState.readEntriesFrom(state, handles);

    if (onLoaded)
        onLoaded(state);

    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& id : parameterIds)
    {
        auto* parameter = apvts.getParameter(id);

        if (parameter == nullptr)
            continue;

        const auto node = state.getChildWithProperty(idProperty, id);
        const auto normalised = node.isValid()
                                    ? parameter->convertTo0to1((float) node.getProperty(valueProperty))
                                    : parameter->getDefaultValue();

        if (! juce::approximatelyEqual(normalised, parameter->getValue()))
            parameter->setValueNotifyingHost(normalised);
    }
}

void ScopePresetTarget::resetToDefault()
{
    domainState.resetScopeToDefault(scope);
    parameters.resetScopeToDefault(scope);
}

void ScopePresetTarget::readOwnedValues(std::vector<float>& out) const
{
    out.clear();

    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& id : parameterIds)
        if (auto* parameter = apvts.getParameter(id); parameter != nullptr && ParameterConfigs::countsAsEdit(id))
            out.push_back(parameter->getValue());

    for (const auto handle : handles)
        if (domainState.countsAsEdit(handle))
            domainState.appendValues(handle, out);
}

void ScopePresetTarget::readDefaultValues(std::vector<float>& out) const
{
    out.clear();

    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& id : parameterIds)
        if (auto* parameter = apvts.getParameter(id); parameter != nullptr && ParameterConfigs::countsAsEdit(id))
            out.push_back(parameter->getDefaultValue());

    for (const auto handle : handles)
        if (domainState.countsAsEdit(handle))
            domainState.appendDefaultValues(handle, out);
}
