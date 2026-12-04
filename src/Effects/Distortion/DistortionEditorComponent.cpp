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

    preFilterToggle = std::make_unique<ButtonTextComponent>(ConfigKeys::EffectFaceBypassButton, "Pre Filter");
    preFilterToggle->setToggleState(context.patch.isPreFilterOn(slot), juce::dontSendNotification);
    preFilterToggle->onToggle = [this](const bool on) { context.patch.setPreFilterOn(slot, on); };
    ManualAnchor::set(*preFilterToggle, ManualAnchors::distPreFilter);
    addAndMakeVisible(preFilterToggle.get());

    postFilterToggle = std::make_unique<ButtonTextComponent>(ConfigKeys::EffectFaceBypassButton, "Post Filter");
    postFilterToggle->setToggleState(context.patch.isPostFilterOn(slot), juce::dontSendNotification);
    postFilterToggle->onToggle = [this](const bool on) { context.patch.setPostFilterOn(slot, on); };
    ManualAnchor::set(*postFilterToggle, ManualAnchors::distPostFilter);
    addAndMakeVisible(postFilterToggle.get());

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

        cells.push_back(std::make_unique<EffectKnobCellComponent>(slot, index, *parameter, table[(size_t) index].name, context));
        addAndMakeVisible(cells.back().get());
    }

    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::modeID), watchDivisor, [this] { refreshMenuFromState(); });

    for (const auto& id : { EffectConfigs::distDcFilterID, EffectConfigs::distPreFilterID, EffectConfigs::distPostFilterID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshMenuFromState(); });
    // The knob groups this effect's window shows, in reading order.
    layout = std::make_unique<EffectEditorLayout>(*this, EffectType::Distortion, std::vector<EffectEditorLayout::Group> {
            { "Drive", { "drive", "bias", "character" } },
            { "Pre Filter", { "preLowCut", "preHighCut" } },
            { "Post Filter", { "postLowCut", "postHighCut", "postTilt" } },
            { "Output", { "mix", "output", "autoGain" } },
        }, EffectEditorLayout::Picture::Beside);

    std::vector<juce::Component*> cellsByRow;

    for (const auto& cell : cells)
        cellsByRow.push_back(cell.get());

    layout->setCells(cellsByRow);
}

DistortionEditorComponent::~DistortionEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void DistortionEditorComponent::refreshMenuFromState()
{
    modeMenu->setSelectedId(juce::String(context.patch.getMode(slot)));
    dcFilterToggle->setToggleState(context.patch.isDcFilterOn(slot), juce::dontSendNotification);
    preFilterToggle->setToggleState(context.patch.isPreFilterOn(slot), juce::dontSendNotification);
    postFilterToggle->setToggleState(context.patch.isPostFilterOn(slot), juce::dontSendNotification);
}

juce::Rectangle<int> DistortionEditorComponent::getPreferredBounds() const
{
    return layout->preferredBounds();
}

void DistortionEditorComponent::resized()
{
    layout->layout(getLocalBounds(), { { modeMenu.get(), 0 }, { dcFilterToggle.get(), toggleWidth }, { preFilterToggle.get(), toggleWidth }, { postFilterToggle.get(), toggleWidth } }, curve.get());
}
