/*
  ==============================================================================

    EffectUi.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectUi.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectVisualizerComponent.h"
#include "Effects/Canvas/GenericEffectEditorComponent.h"
#include "Effects/Chorus/ChorusEditorComponent.h"
#include "Effects/Chorus/ChorusVisualizerComponent.h"
#include "Effects/Compressor/CompressorEditorComponent.h"
#include "Effects/Compressor/CompressorGraphComponent.h"
#include "Effects/Delay/DelayEditorComponent.h"
#include "Effects/Delay/DelayVisualizerComponent.h"
#include "Effects/Distortion/DistortionEditorComponent.h"
#include "Effects/Distortion/DistortionVisualizerComponent.h"
#include "Effects/Eq/EqEditorComponent.h"
#include "Effects/Eq/EqVisualizerComponent.h"
#include "Effects/Filter/FilterEditorComponent.h"
#include "Effects/Filter/FilterEffect.h"
#include "Effects/Filter/FilterVisualizerComponent.h"
#include "Effects/Reverb/ReverbEditorComponent.h"
#include "Effects/Reverb/ReverbVisualizerComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The chorus's Voices option counts from two voices. */
    constexpr int firstChorusVoices = 2;
}

std::unique_ptr<EffectVisualizerComponent> EffectUi::createVisualizer(const int slot, EffectUiContext& context)
{
    const auto& config = ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace);

    switch (EffectConfigs::typeOfSlot(slot))
    {
        case EffectType::Reverb:     return std::make_unique<ReverbVisualizerComponent>(config, slot, context);
        case EffectType::Delay:      return std::make_unique<DelayVisualizerComponent>(config, slot, context);
        case EffectType::Chorus:     return std::make_unique<ChorusVisualizerComponent>(config, slot, context);
        case EffectType::Distortion: return std::make_unique<DistortionVisualizerComponent>(config, slot, context);
        case EffectType::Eq:         return std::make_unique<EqVisualizerComponent>(config, slot, context);
        case EffectType::Compressor: return std::make_unique<CompressorGraphComponent>(config, slot, context, false);
        case EffectType::Filter:     return std::make_unique<FilterVisualizerComponent>(config, slot, context);
        default:                     return std::make_unique<PlaceholderVisualizerComponent>(config, slot, context);
    }
}

std::unique_ptr<juce::Component> EffectUi::createEditor(const int slot, EffectUiContext& context)
{
    if (EffectConfigs::typeOfSlot(slot) == EffectType::Eq)
    {
        auto editor = std::make_unique<EqEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    if (EffectConfigs::typeOfSlot(slot) == EffectType::Reverb)
    {
        auto editor = std::make_unique<ReverbEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    if (EffectConfigs::typeOfSlot(slot) == EffectType::Delay)
    {
        auto editor = std::make_unique<DelayEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    if (EffectConfigs::typeOfSlot(slot) == EffectType::Chorus)
    {
        auto editor = std::make_unique<ChorusEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    if (EffectConfigs::typeOfSlot(slot) == EffectType::Distortion)
    {
        auto editor = std::make_unique<DistortionEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    if (EffectConfigs::typeOfSlot(slot) == EffectType::Compressor)
    {
        auto editor = std::make_unique<CompressorEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    if (EffectConfigs::typeOfSlot(slot) == EffectType::Filter)
    {
        auto editor = std::make_unique<FilterEditorComponent>(slot, context);
        editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
        return editor;
    }

    auto editor = std::make_unique<GenericEffectEditorComponent>(slot, context);
    editor->setSize(editor->getPreferredBounds().getWidth(), editor->getPreferredBounds().getHeight());
    return editor;
}

std::vector<juce::String> EffectUi::modeLabels(const EffectType type)
{
    switch (type)
    {
        case EffectType::Reverb:     return { "Room", "Chamber", "Hall", "Plate", "Cathedral", "Ambient", "Shimmer", "Gated", "Reverse" };
        case EffectType::Delay:      return { "Stereo", "Wide", "Ping-Pong", "Dual", "Mid/Side", "Diffuse" };
        case EffectType::Distortion: return { "Tube", "Tape", "Diode", "Overdrive", "Distortion", "Fuzz", "Soft Clip",
                                              "Hard Clip", "Asymmetric", "Rectify", "Wavefold", "Sine Fold" };
        case EffectType::Compressor: return { "Clean", "Glue", "FET", "Opto" };
        case EffectType::Chorus:     return { "Classic", "Ensemble", "Dimension", "Multi" };
        case EffectType::Filter:     return { "Low Pass", "High Pass", "Band Pass", "Notch", "Peak" };
        default:                     return {};
    }
}

juce::String EffectUi::optionTitle(const EffectType type)
{
    switch (type)
    {
        case EffectType::Reverb:     return "Tonality";
        case EffectType::Delay:      return "Time Mode";
        case EffectType::Compressor: return "Detector";
        case EffectType::Chorus:     return "Voices";
        case EffectType::Filter:     return "Slope";
        default:                     return {};
    }
}

std::vector<juce::String> EffectUi::optionLabels(const EffectType type, const int mode)
{
    switch (type)
    {
        case EffectType::Reverb:
            switch ((ReverbMode) mode)
            {
                case ReverbMode::Room:      return { "Studio", "Wood", "Tiled", "Living", "Booth", "Garage" };
                case ReverbMode::Chamber:   return { "Stone", "Echo", "Velvet", "Vintage", "Marble" };
                case ReverbMode::Hall:      return { "Concert", "Opera", "Wooden", "Modern", "Grand", "Arena" };
                case ReverbMode::Plate:     return { "Steel", "Gold", "Bright", "Dark", "Vintage" };
                case ReverbMode::Cathedral: return { "Gothic", "Crypt", "Basilica", "Chapel" };
                case ReverbMode::Ambient:   return { "Cloud", "Haze", "Ocean", "Void", "Glacier" };
                case ReverbMode::Shimmer:   return { "Octave", "Fifth", "Choir", "Crystal" };
                case ReverbMode::Gated:     return { "Snap", "Punch", "Drum", "Long" };
                case ReverbMode::Reverse:   return { "Swell", "Suck", "Ghost", "Rise" };
                default:                    return {};
            }

        case EffectType::Delay:      return { "Milliseconds", "Synced", "Samples", "Frequency" };
        case EffectType::Compressor: return { "Internal", "Sidechain", "Both" };
        case EffectType::Chorus:     return { "2", "3", "4", "5", "6", "7", "8" };
        case EffectType::Filter:
        {
            std::vector<juce::String> labels;

            for (const auto slope : FilterEffect::slopesFor((FilterType) juce::jlimit(0, (int) FilterType::Peak, mode)))
                labels.push_back(juce::String(FilterEffect::slopeDb(slope)) + " dB");

            return labels;
        }

        default:                     return {};
    }
}

int EffectUi::optionValueForIndex(const EffectType type, const int index)
{
    return type == EffectType::Chorus ? index + firstChorusVoices : index;
}

int EffectUi::indexForOptionValue(const EffectType type, const int value)
{
    return type == EffectType::Chorus ? value - firstChorusVoices : value;
}

juce::String EffectUi::manualAnchor(const EffectType type, const int parameterIndex)
{
    const auto& table = EffectParameterSpecs::specsFor(type);

    // The EQ's 24 band rows share three entries, one per band parameter, rather than one each.
    if (type == EffectType::Eq && parameterIndex >= 0 && parameterIndex < 3 * EffectConfigs::eqBandCount)
    {
        static const juce::String bandAnchors[3] { ManualAnchors::eqBandFreq, ManualAnchors::eqBandGain, ManualAnchors::eqBandQ };
        return bandAnchors[parameterIndex % 3];
    }

    if (! hasOwnManual(type) || parameterIndex < 0 || parameterIndex >= (int) table.size())
        return ManualAnchors::effectParameter;

    return juce::String(EffectConfigs::info(type).idPrefix) + "." + table[(size_t) parameterIndex].key;
}

bool EffectUi::hasOwnManual(const EffectType type)
{
    return type == EffectType::Filter || type == EffectType::Eq || type == EffectType::Compressor || type == EffectType::Distortion
           || type == EffectType::Chorus || type == EffectType::Delay || type == EffectType::Reverb;
}

juce::String EffectUi::chapterAnchor(const EffectType type)
{
    return hasOwnManual(type) ? juce::String(EffectConfigs::info(type).idPrefix) : ManualAnchors::effects;
}

std::vector<juce::String> EffectUi::eqBandTypeLabels()
{
    return { "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch", "Band Pass", "Tilt" };
}

std::vector<juce::String> EffectUi::eqSlopeLabels()
{
    return { "6 dB", "12 dB", "24 dB", "36 dB", "48 dB" };
}

std::vector<juce::String> EffectUi::eqPlacementLabels()
{
    return { "Stereo", "Left", "Right", "Mid", "Side" };
}
