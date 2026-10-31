/*
  ==============================================================================

    MatrixCellComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MatrixCellComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/MixConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    /** A cell's text height in pixels. */
    constexpr float cellFontHeight = 10.0f;

    /** How dim a value at zero reads. */
    constexpr float zeroAlpha = 0.5f;

    /** How close to the middle of a bipolar range a value lands on zero, in normalised units. */
    constexpr float zeroDetent = 0.004f;

    /** A bipolar value that catches on zero as a drag crosses it. */
    class DetentParameter final : public ApvtsEditableParameter
    {
    public:
        using ApvtsEditableParameter::ApvtsEditableParameter;

        void setValueNotifyingHost(const float normalised) override
        {
            ApvtsEditableParameter::setValueNotifyingHost(std::abs(normalised - 0.5f) < zeroDetent ? 0.5f : normalised);
        }
    };
}

MatrixCellComponent::MatrixCellComponent(const MixMatrixConfig& configToUse, const Kind kindToUse, const int source,
                                         const int destination, ParameterRegistry& registry, ModulationUiState* modulation)
    : config(configToUse), kind(kindToUse)
{
    ManualAnchor::set(*this, ManualAnchors::mixMatrix);

    // Modulation cells stay inert until the matrix runs AM, RM, PM and FM.
    if (kind == Kind::Modulation)
        return;

    auto* parameter = registry.getAudioProcessorValueTreeState().getParameter(MixConfigs::sendLevelID(source, destination));

    editable = std::make_unique<DetentParameter>(*parameter);
    amount = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(), *editable);
    ManualAnchor::set(*amount, ManualAnchors::mixSend);

    secondary = std::make_unique<ButtonTextComponent>(config.getButtonKey(), "x1");
    ManualAnchor::set(*secondary, ManualAnchors::mixSend);
    secondary->setEnabled(false);

    if (modulation != nullptr)
        amount->wireModulation(*modulation, ModulationTargets::sendLevelTarget(source, destination));

    attachment = std::make_unique<juce::ParameterAttachment>(*parameter, [this](const float value)
    {
        amount->setAlpha(juce::exactlyEqual(value, 0.0f) ? zeroAlpha : 1.0f);
    });
    attachment->sendInitialUpdate();

    addAndMakeVisible(amount.get());
    addAndMakeVisible(secondary.get());
}

MatrixCellComponent::~MatrixCellComponent() = default;

void MatrixCellComponent::paint(juce::Graphics& g)
{
    if (kind != Kind::Modulation)
        return;

    g.setFont(FontManager::getInstance().get(FontManager::Mono).withHeight(cellFontHeight));
    g.setColour(ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(config.getDimKey()).getBase()));
    g.drawText("--", getLocalBounds(), juce::Justification::centred, false);
}

void MatrixCellComponent::resized()
{
    if (kind == Kind::Modulation)
        return;

    auto area = getLocalBounds();

    secondary->setBounds(area.removeFromRight(config.getSecondaryWidth()));
    amount->setBounds(area);
}

void MatrixCellComponent::openSecondary()
{
}
