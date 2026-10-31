/*
  ==============================================================================

    EffectPresetTarget.cpp

  ==============================================================================
*/

#include "EffectPresetTarget.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Presets/PresetFormat.h"
#include "Effects/Patch/EffectsPatch.h"

//==============================================================================

namespace
{
    // The same child type and property names APVTS writes, so an effect preset reads like a global one.
    const juce::Identifier paramNodeID { "PARAM" };
    const juce::Identifier idProperty { "id" };
    const juce::Identifier valueProperty { "value" };
}

//==============================================================================

EffectPresetTarget::EffectPresetTarget(EffectsPatch& patchToUse, ParameterRegistry& parametersToUse,
                                       DomainStateRegistry& domainStateToUse, const int slotToUse)
    : patch(patchToUse), parameters(parametersToUse), domainState(domainStateToUse), slot(slotToUse),
      type(EffectConfigs::typeOfSlot(slotToUse)),
      modeHandle(domainStateToUse.resolve(EffectConfigs::modeID)),
      optionHandle(domainStateToUse.resolve(EffectConfigs::optionID)),
      eqBandHandle(domainStateToUse.resolve(EffectConfigs::eqBandID)),
      dcFilterHandle(domainStateToUse.resolve(EffectConfigs::distDcFilterID)),
      preFilterHandle(domainStateToUse.resolve(EffectConfigs::distPreFilterID)),
      postFilterHandle(domainStateToUse.resolve(EffectConfigs::distPostFilterID))
{
}

juce::String EffectPresetTarget::getComponentId() const
{
    return "effect." + juce::String(EffectConfigs::info(type).idPrefix);
}

juce::String EffectPresetTarget::getFolderPath() const
{
    return "Effects/" + juce::String(EffectConfigs::info(type).displayName);
}

juce::ValueTree EffectPresetTarget::capture() const
{
    juce::ValueTree root(ParameterConfigs::parameterTreeID);
    auto& apvts = parameters.getAudioProcessorValueTreeState();
    const auto& specs = EffectParameterSpecs::specsFor(type);

    for (int index = 0; index < (int) specs.size(); ++index)
    {
        if (auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index)))
        {
            juce::ValueTree node(paramNodeID);
            node.setProperty(idProperty, specs[(size_t) index].key, nullptr);
            node.setProperty(valueProperty, parameter->convertFrom0to1(parameter->getValue()), nullptr);
            root.appendChild(node, nullptr);
        }
    }

    juce::ValueTree effect(effectNodeID);
    effect.setProperty(modeProperty, patch.getMode(slot), nullptr);
    effect.setProperty(optionProperty, patch.getOption(slot), nullptr);

    if (type == EffectType::Distortion)
    {
        effect.setProperty(dcFilterProperty, patch.isDcFilterOn(slot), nullptr);
        effect.setProperty(preFilterProperty, patch.isPreFilterOn(slot), nullptr);
        effect.setProperty(postFilterProperty, patch.isPostFilterOn(slot), nullptr);
    }

    if (type == EffectType::Eq)
    {
        for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
        {
            juce::ValueTree bandNode(eqBandNodeID);
            bandNode.setProperty(bandProperty, band, nullptr);

            for (int lane = 0; lane < EffectConfigs::eqBandLaneCount; ++lane)
                bandNode.setProperty(laneProperties[lane], patch.getEqBand(slot, band, lane), nullptr);

            effect.appendChild(bandNode, nullptr);
        }
    }

    root.appendChild(effect, nullptr);
    PresetFormat::stamp(root, getComponentId());

    return root;
}

void EffectPresetTarget::apply(const juce::ValueTree& state)
{
    auto& apvts = parameters.getAudioProcessorValueTreeState();
    const auto& specs = EffectParameterSpecs::specsFor(type);

    for (int index = 0; index < (int) specs.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        const auto node = state.getChildWithProperty(idProperty, specs[(size_t) index].key);
        const auto normalised = node.isValid()
                                    ? parameter->convertTo0to1((float) node.getProperty(valueProperty))
                                    : parameter->getDefaultValue();

        if (! juce::approximatelyEqual(normalised, parameter->getValue()))
            parameter->setValueNotifyingHost(normalised);
    }

    // The default elements match the ones EffectsPatch::add() restores.
    const auto set = EffectConfigs::setOfSlot(slot);
    const auto effect = state.getChildWithName(effectNodeID);

    const auto intOr = [](const juce::ValueTree& node, const juce::Identifier& property, const float fallback) {
        return node.hasProperty(property) ? (int) node.getProperty(property) : juce::roundToInt(fallback);
    };

    patch.setMode(slot, intOr(effect, modeProperty, domainState.getDefault(modeHandle, slot)));
    patch.setOption(slot, intOr(effect, optionProperty, domainState.getDefault(optionHandle, slot)));

    if (type == EffectType::Distortion)
    {
        patch.setDcFilterOn(slot, intOr(effect, dcFilterProperty, domainState.getDefault(dcFilterHandle, set)) != 0);
        patch.setPreFilterOn(slot, intOr(effect, preFilterProperty, domainState.getDefault(preFilterHandle, set)) != 0);
        patch.setPostFilterOn(slot, intOr(effect, postFilterProperty, domainState.getDefault(postFilterHandle, set)) != 0);
    }

    if (type == EffectType::Eq)
    {
        for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
        {
            const auto bandNode = effect.getChildWithProperty(bandProperty, band);
            const auto element = set * EffectConfigs::eqBandCount + band;

            for (int lane = 0; lane < EffectConfigs::eqBandLaneCount; ++lane)
                patch.setEqBand(slot, band, lane,
                                intOr(bandNode, laneProperties[lane], domainState.getDefault(eqBandHandle, element, lane)));
        }
    }
}

void EffectPresetTarget::resetToDefault()
{
    apply(juce::ValueTree());
}

void EffectPresetTarget::readOwnedValues(std::vector<float>& out) const
{
    out.clear();

    auto& apvts = parameters.getAudioProcessorValueTreeState();
    const auto& specs = EffectParameterSpecs::specsFor(type);

    for (int index = 0; index < (int) specs.size(); ++index)
        if (auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index)))
            out.push_back(parameter->getValue());

    out.push_back((float) patch.getMode(slot));
    out.push_back((float) patch.getOption(slot));

    if (type == EffectType::Distortion)
    {
        out.push_back(patch.isDcFilterOn(slot) ? 1.0f : 0.0f);
        out.push_back(patch.isPreFilterOn(slot) ? 1.0f : 0.0f);
        out.push_back(patch.isPostFilterOn(slot) ? 1.0f : 0.0f);
    }

    if (type == EffectType::Eq)
        for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
            for (int lane = 0; lane < EffectConfigs::eqBandLaneCount; ++lane)
                out.push_back((float) patch.getEqBand(slot, band, lane));
}

void EffectPresetTarget::readDefaultValues(std::vector<float>& out) const
{
    out.clear();

    auto& apvts = parameters.getAudioProcessorValueTreeState();
    const auto& specs = EffectParameterSpecs::specsFor(type);

    for (int index = 0; index < (int) specs.size(); ++index)
        if (auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index)))
            out.push_back(parameter->getDefaultValue());

    // Rounded as apply() rounds them, since the patch only ever holds whole numbers.
    const auto set = EffectConfigs::setOfSlot(slot);
    const auto rounded = [](const float value) { return (float) juce::roundToInt(value); };

    out.push_back(rounded(domainState.getDefault(modeHandle, slot)));
    out.push_back(rounded(domainState.getDefault(optionHandle, slot)));

    if (type == EffectType::Distortion)
        for (const auto& handle : { dcFilterHandle, preFilterHandle, postFilterHandle })
            out.push_back(juce::roundToInt(domainState.getDefault(handle, set)) != 0 ? 1.0f : 0.0f);

    if (type == EffectType::Eq)
        for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
            for (int lane = 0; lane < EffectConfigs::eqBandLaneCount; ++lane)
                out.push_back(rounded(domainState.getDefault(eqBandHandle, set * EffectConfigs::eqBandCount + band, lane)));
}
