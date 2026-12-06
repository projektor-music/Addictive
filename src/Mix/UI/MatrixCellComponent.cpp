/*
  ==============================================================================

    MatrixCellComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MatrixCellComponent.h"

#include <array>
#include <cmath>
#include <vector>

#include "Core/Parameters/MixConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    /** How dim a value at zero reads. */
    constexpr float zeroAlpha = 0.5f;

    /** How close to the middle of a bipolar range a value lands on zero, in normalised units. */
    constexpr float zeroDetent = 0.004f;

    /** Divides the watcher's tick, as a toggle's watch does. */
    constexpr int watchRateDivisor = 4;

    /** Every mode a cell's menu can offer, in the order the mode enum keeps. */
    constexpr std::array runningModes { ModulationMode::PM, ModulationMode::FM, ModulationMode::AM, ModulationMode::RM };

    juce::String nameOf(const ModulationMode mode)
    {
        switch (mode)
        {
            case ModulationMode::PM: return "PM";
            case ModulationMode::FM: return "FM";
            case ModulationMode::AM: return "AM";
            case ModulationMode::RM: return "RM";
        }

        return {};
    }

    /** A bipolar value that catches on zero as a drag crosses it. */
    class DetentParameter : public ApvtsEditableParameter
    {
    public:
        using ApvtsEditableParameter::ApvtsEditableParameter;

        void setValueNotifyingHost(const float normalised) override
        {
            ApvtsEditableParameter::setValueNotifyingHost(std::abs(normalised - 0.5f) < zeroDetent ? 0.5f : normalised);
        }
    };

    /** A send level whose reset is level 0, while its declared default stays what a fresh patch needs. */
    class OutputCellParameter final : public DetentParameter
    {
    public:
        using DetentParameter::DetentParameter;

        [[nodiscard]] float getDefaultValue() const override { return 0.5f; }
    };
}

MatrixCellComponent::MatrixCellComponent(const MixMatrixConfig& configToUse, const Kind kindToUse, const int source,
                                         const int destination, ParameterRegistry& registry, DomainStateRegistry& domainStateToUse,
                                         DomainStateWatcher& watcherToUse, ModulationUiState* modulation)
    : config(configToUse), kind(kindToUse), cell(source * Constants::matrixSlotCount + destination),
      domainState(domainStateToUse), watcher(watcherToUse), modeHandle(domainStateToUse.resolve(MixConfigs::cellModeID)),
      unisonHandle(domainStateToUse.resolve(MixConfigs::unisonID))
{
    ManualAnchor::set(*this, ManualAnchors::mixMatrix);

    const bool modulates = kind == Kind::Modulation;
    const auto& anchor = modulates ? ManualAnchors::mixModes : ManualAnchors::mixSend;
    const auto id = modulates ? MixConfigs::modAmountID(source, destination) : MixConfigs::sendLevelID(source, destination);

    auto* parameter = registry.getAudioProcessorValueTreeState().getParameter(id);

    if (modulates)
        editable = std::make_unique<DetentParameter>(*parameter);
    else
        editable = std::make_unique<OutputCellParameter>(*parameter);

    amount = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(), *editable);
    ManualAnchor::set(*amount, anchor);

    if (modulates)
    {
        secondary = std::make_unique<ButtonTextComponent>(config.getButtonKey(), "");
        ManualAnchor::set(*secondary, anchor);
        addAndMakeVisible(secondary.get());

        modeMenu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(config.getModeMenuKey()));
        modeMenu->onDismiss = [this] { modeMenu->hide(); };

        secondary->onClick = [this] { openSecondary(); };

        refreshMode();
        watcher.watch(this, modeHandle, watchRateDivisor, [this] { refreshMode(); });
    }
    else
    {
        countEditable = std::make_unique<DomainStateEditableParameter>(domainState, watcher, unisonHandle, cell, "Count",
                                                                       ParameterFormats::Unit::Normalised, 0, MixConfigs::unisonCountLane);
        countEditable->setDisplayRange({ 1.0f, (float) Constants::maxUnisonCount });
        countEditable->setWholeNumbers(true);
        countEditable->setTextFormatter([](const float count) { return "x" + juce::String(juce::roundToInt(count)); });

        countField = std::make_unique<TextLabelDraggableComponent>(config.getCountFieldKey(), *countEditable);
        ManualAnchor::set(*countField, ManualAnchors::mixUnison);
        countField->onPlainClick = [this] { openSecondary(); };
        addAndMakeVisible(countField.get());

        detuneEditable = std::make_unique<DomainStateEditableParameter>(domainState, watcher, unisonHandle, cell, "Detune",
                                                                        ParameterFormats::Unit::Percent, 1, MixConfigs::unisonDetuneLane);
        detuneEditable->setDisplayRange({ 0.0f, MixConfigs::unisonDetuneMax });
        detuneEditable->setSkewFactor(MixConfigs::unisonDetuneSkew);

        detuneKnob = std::make_unique<KnobComponent>(config.getDetuneKnobKey(), *detuneEditable);
        ManualAnchor::set(*detuneKnob, ManualAnchors::mixUnison);
        addAndMakeVisible(detuneKnob.get());

        refreshCount();
        watcher.watch(this, unisonHandle, watchRateDivisor, [this] { refreshCount(); });
    }

    if (modulation != nullptr)
        amount->wireModulation(*modulation, modulates ? ModulationTargets::modAmountTarget(source, destination)
                                                      : ModulationTargets::sendLevelTarget(source, destination));

    attachment = std::make_unique<juce::ParameterAttachment>(*parameter, [this](const float value)
    {
        amount->setAlpha(juce::exactlyEqual(value, 0.0f) ? zeroAlpha : 1.0f);
    });
    attachment->sendInitialUpdate();

    addAndMakeVisible(amount.get());
}

MatrixCellComponent::~MatrixCellComponent()
{
    watcher.unwatchAll(this);
}

float MatrixCellComponent::getResetDefault() const
{
    return editable->getDefaultValue();
}

void MatrixCellComponent::refreshMode()
{
    secondary->setLabel(nameOf(MixConfigs::runningMode(cell, (ModulationMode) std::lround(domainState.get(modeHandle, cell)))));
}

void MatrixCellComponent::refreshCount()
{
    // One voice has nothing to detune.
    const bool detunes = std::lround(domainState.get(unisonHandle, cell, MixConfigs::unisonCountLane)) > 1;

    detuneKnob->setEnabled(detunes);
    detuneKnob->setAlpha(detunes ? 1.0f : config.getDisabledOpacity());
    detuneKnob->setInterceptsMouseClicks(detunes, detunes);
}

void MatrixCellComponent::setLocked(const bool locked)
{
    setEnabled(! locked);
    setAlpha(locked ? config.getDisabledOpacity() : 1.0f);

    // These children handle the mouse without asking isEnabled(), so the clicks are stopped here.
    setInterceptsMouseClicks(! locked, ! locked);
}

void MatrixCellComponent::paint(juce::Graphics&)
{
}

void MatrixCellComponent::resized()
{
    auto area = getLocalBounds().reduced(config.getCellSideInset(), 0);

    amount->setBounds(area.removeFromTop((area.getHeight() - config.getRowInnerGap()) / 2));
    area.removeFromTop(config.getRowInnerGap());

    if (detuneKnob != nullptr)
    {
        detuneKnob->setBounds(area.removeFromRight(config.getDetuneKnobSize()));
        area.removeFromRight(config.getRowInnerGap());
    }

    if (secondary != nullptr)
        secondary->setBounds(area);
    else
        countField->setBounds(area);
}

juce::Rectangle<int> MatrixCellComponent::getSecondaryScreenBounds() const
{
    return secondary != nullptr ? secondary->getScreenBounds() : countField->getScreenBounds();
}

void MatrixCellComponent::openSecondary()
{
    if (kind != Kind::Modulation)
    {
        if (onOpenUnison)
            onOpenUnison();

        return;
    }

    std::vector<MenuNode> nodes;

    for (const auto mode : runningModes)
    {
        if (MixConfigs::runningMode(cell, mode) != mode)
            continue;

        MenuNode node;
        node.label = nameOf(mode);
        node.id = juce::String((int) mode);
        nodes.push_back(node);
    }

    modeMenu->setNodes(nodes, [this](const juce::String& id, bool)
    {
        modeMenu->hide();
        domainState.set(modeHandle, cell, (float) id.getIntValue());
    });

    modeMenu->showAt(*this, secondary->getBounds().getBottomLeft());
}
