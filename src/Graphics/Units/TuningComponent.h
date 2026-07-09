/*
  ==============================================================================

    TuningComponent.h
    Created: 25 Jun 2026 10:02:58pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/TuningConfig.h"

//==============================================================================
/*
*/

class TuningComponent  : public BaseComponent
{
public:
    TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry);
    ~TuningComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }
    [[nodiscard]] int getFixedWidth() const override { return config.getFixedWidth(); }
    [[nodiscard]] int getFixedHeight() const override { return config.getFixedHeight(); }

private:
    const TuningConfig& config;
	ParameterRegistry& registry;

    std::unique_ptr<TextLabelDraggableComponent> octave;
    std::unique_ptr<TextLabelDraggableComponent> semitone;
    std::unique_ptr<TextLabelDraggableComponent> cent;
    std::unique_ptr<TextLabelDraggableComponent> coarsePitch;
    std::unique_ptr<TextLabelDraggableComponent> frequencyOffset;

    std::unique_ptr<TextLabelStaticComponent> octaveLabel;
    std::unique_ptr<TextLabelStaticComponent> semitoneLabel;
    std::unique_ptr<TextLabelStaticComponent> centLabel;
    std::unique_ptr<TextLabelStaticComponent> coarsePitchLabel;
    std::unique_ptr<TextLabelStaticComponent> frequencyOffsetLabel;

    void drawLeftComponent(int width, int height, int gap);
    void drawRightComponent(int width, int height, int gap, int xOffset);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningComponent)
};
