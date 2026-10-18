/*
  ==============================================================================

    DistortionEditorComponent.cpp
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DistortionEditorComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;

    /** The five families as folders, each leaf's id its mode's frozen number. */
    std::vector<MenuNode> familyNodes()
    {
        const auto labels = EffectUi::modeLabels(EffectType::Distortion);
        const auto family = [&labels](const juce::String& name, std::initializer_list<DistortionMode> modes)
        {
            MenuNode folder;
            folder.label = name;

            for (const auto mode : modes)
            {
                MenuNode leaf;
                leaf.label = labels[(size_t) mode];
                leaf.id = juce::String((int) mode);
                folder.children.push_back(leaf);
            }

            return folder;
        };

        return { family("Analog", { DistortionMode::Tube, DistortionMode::Tape, DistortionMode::Diode }),
                 family("Pedal", { DistortionMode::Overdrive, DistortionMode::Distortion, DistortionMode::Fuzz }),
                 family("Clipping", { DistortionMode::SoftClip, DistortionMode::HardClip }),
                 family("Shaping", { DistortionMode::Asymmetric, DistortionMode::Rectify }),
                 family("Folding", { DistortionMode::Wavefold, DistortionMode::SineFold }) };
    }
}

DistortionEditorComponent::DistortionEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    modeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper, familyNodes(),
                                                       juce::String(context.patch.getMode(slot)));
    modeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*modeMenu, ManualAnchors::distMode);
    addAndMakeVisible(modeMenu.get());

    dcFilterToggle = std::make_unique<ButtonTextComponent>(ConfigKeys::EffectFaceBypassButton, "DC Filter");
    dcFilterToggle->setToggleState(context.patch.isDcFilterOn(slot), juce::dontSendNotification);
    dcFilterToggle->onToggle = [this](const bool on) { context.patch.setDcFilterOn(slot, on); };
    ManualAnchor::set(*dcFilterToggle, ManualAnchors::distDcFilter);
    addAndMakeVisible(dcFilterToggle.get());

    curve = std::make_unique<DistortionVisualizerComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace),
                                                            slot, context);
    addAndMakeVisible(curve.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Distortion);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*knob, EffectUi::manualAnchor(EffectType::Distortion, index));
        addAndMakeVisible(knob.get());
        knobs.push_back(std::move(knob));

        auto label = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(label.get());
        labels.push_back(std::move(label));
    }

    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::modeID), watchDivisor, [this] { refreshMenuFromState(); });
    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::distDcFilterID), watchDivisor,
                          [this] { refreshMenuFromState(); });
}

DistortionEditorComponent::~DistortionEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void DistortionEditorComponent::refreshMenuFromState()
{
    modeMenu->setSelectedId(juce::String(context.patch.getMode(slot)));
    dcFilterToggle->setToggleState(context.patch.isDcFilterOn(slot), juce::dontSendNotification);
}

juce::Rectangle<int> DistortionEditorComponent::getPreferredBounds() const
{
    return { 0, 0, columns * cellWidth + 2 * padding, menuRowHeight + curveHeight + 2 * cellHeight + 2 * padding };
}

void DistortionEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);

    const auto menuRow = area.removeFromTop(menuRowHeight);
    const auto menuBounds = menuRow.withSizeKeepingCentre(curveWidth, menuRowHeight);
    modeMenu->setBounds(menuBounds.reduced(2));
    dcFilterToggle->setBounds(juce::Rectangle<int>(menuBounds.getRight(), menuRow.getY(), dcToggleWidth, menuRowHeight).reduced(2));
    curve->setBounds(area.removeFromTop(curveHeight).withSizeKeepingCentre(curveWidth, curveHeight));

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    // Drive, Bias, Character and the pre cuts on the first row; the post cuts, tilt, mix, output and auto gain on the second.
    for (size_t index = 0; index < knobs.size(); ++index)
    {
        const bool firstRow = (int) index < firstRowCount;
        const int column = firstRow ? (int) index : (int) index - firstRowCount;
        const int rowWidth = (firstRow ? firstRowCount : columns) * cellWidth;
        const int rowX = area.getX() + (area.getWidth() - rowWidth) / 2;

        auto cell = juce::Rectangle<int>(rowX + column * cellWidth, area.getY() + (firstRow ? 0 : cellHeight), cellWidth, cellHeight);
        labels[index]->setBounds(cell.removeFromBottom(labelHeight));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }
}
