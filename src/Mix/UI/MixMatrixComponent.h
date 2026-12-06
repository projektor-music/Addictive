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
#include <functional>
#include <memory>

#include "Core/Util/Constants.h"
#include "Mix/UI/MatrixCellComponent.h"
#include "Mix/UI/UnisonPopupComponent.h"

//==============================================================================
/** Rows M1 to M8 over sixteen columns, read as one grid. Message thread. */
class MixMatrixComponent final : public BaseComponent,
                                 private juce::Timer
{
public:
    /** Every reference must outlive this. */
    MixMatrixComponent(ConfigKeys::MixMatrixType key, ParameterRegistry& registry, DomainStateRegistry& domainState,
                       DomainStateWatcher& watcher, ModulationUiState* modulation);

    /** Stops the glow's timer and closes the popup. */
    ~MixMatrixComponent() override;

    /** Closes the unison popup on a press outside it. */
    void mouseDown(const juce::MouseEvent& event) override;

    /** Glows row `slot` for a second, for wayfinding from a slot click. */
    void glowRow(int slot);

    /** Whether a held generator is cabled into `slot`, which draws its row label in full rather than grey; unset reads as fed. */
    std::function<bool(int slot)> isSlotFed;

    /** The height the grid needs. */
    [[nodiscard]] int getRequiredHeight() const;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

private:
    /** Ends the glow. */
    void timerCallback() override;

    /** Opens the unison popup for output cell `slot`, `channel`, in the direction with room, or closes it when it is already open there. */
    void openUnison(int slot, int channel);

    /** Closes the unison popup. */
    void closeUnison();

    /** Half `half`'s left edge: 0 the modulation columns, 1 the output columns. */
    [[nodiscard]] int halfX(int half) const;

    /** One half's width: the card less its label column, that column's mirror on the right and the divider, halved. */
    [[nodiscard]] int halfWidth() const;

    /** Column `column`'s left edge, 0..columnCount - 1. */
    [[nodiscard]] int columnX(int column) const;

    /** Column `column`'s right edge, which for a half's last column is that half's right edge. */
    [[nodiscard]] int columnRight(int column) const;

    /** Row `row`'s top. */
    [[nodiscard]] int rowY(int row) const;

    const MixMatrixConfig& config;

    std::array<std::array<std::unique_ptr<MatrixCellComponent>, Constants::matrixSlotCount + Constants::outputBusCount>,
               Constants::matrixSlotCount> cells;

    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    // Watched so a cable or a generator coming or going regreys the row labels.
    DomainStateRegistry::Handle cablesHandle;
    std::unique_ptr<UnisonPopupComponent> unisonPopup;

    // The output cell the popup is open for, as row and grid column.
    int unisonRow = -1, unisonColumn = -1;

    int glowingRow = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixMatrixComponent)
};
