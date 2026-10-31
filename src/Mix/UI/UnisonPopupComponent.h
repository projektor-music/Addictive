/*
  ==============================================================================

    UnisonPopupComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <memory>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Mix/UI/MixMatrixConfig.h"

//==============================================================================
/** An output cell's unison count, detune, blend and spread. Message thread. */
class UnisonPopupComponent final : public PanelComponent
{
public:
    /** `cell` is slot * 8 + channel; every reference must outlive this. */
    UnisonPopupComponent(const MixMatrixConfig& config, int cell, DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    void resized() override;

    /** Closes on Escape. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** Called when the keyboard dismisses the popup. */
    std::function<void()> onDismiss;

private:
    static constexpr int rowCount = 4;

    const MixMatrixConfig& config;

    std::array<std::unique_ptr<DomainStateEditableParameter>, rowCount> editables;
    std::array<std::unique_ptr<TextLabelStaticComponent>, rowCount> labels;
    std::array<std::unique_ptr<TextLabelDraggableComponent>, rowCount> values;
};
