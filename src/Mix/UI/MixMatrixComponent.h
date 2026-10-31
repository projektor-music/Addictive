/*
  ==============================================================================

    MixMatrixComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <memory>

#include "Core/Util/Constants.h"
#include "Mix/UI/MatrixCellComponent.h"

//==============================================================================
/** Rows M1 to M8 over sixteen columns, read as one grid. Message thread. */
class MixMatrixComponent final : public BaseComponent,
                                 private juce::Timer
{
public:
    /** Every reference must outlive this. */
    MixMatrixComponent(ConfigKeys::MixMatrixType key, ParameterRegistry& registry, DomainStateRegistry& domainState,
                       DomainStateWatcher& watcher, ModulationUiState* modulation);

    /** Stops the glow's timer. */
    ~MixMatrixComponent() override;

    /** Glows row `slot` for a second, for wayfinding from a slot click. */
    void glowRow(int slot);

    /** The height the grid needs. */
    [[nodiscard]] int getRequiredHeight() const;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

private:
    /** Ends the glow. */
    void timerCallback() override;

    /** One column's width. */
    [[nodiscard]] int columnWidth() const;

    /** Row `row`'s top. */
    [[nodiscard]] int rowY(int row) const;

    const MixMatrixConfig& config;

    std::array<std::array<std::unique_ptr<MatrixCellComponent>, Constants::matrixSlotCount + Constants::outputBusCount>,
               Constants::matrixSlotCount> cells;

    int glowingRow = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixMatrixComponent)
};
