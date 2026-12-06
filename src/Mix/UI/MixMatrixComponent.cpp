/*
  ==============================================================================

    MixMatrixComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MixMatrixComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/MixConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** How long a row glows, in milliseconds. */
    constexpr int glowMs = 1000;

    /** How often the cable entry is checked for a label change, in watcher ticks. */
    constexpr int cableWatchDivisor = 4;

    constexpr float rowLabelFontHeight = 11.0f;
    constexpr float columnLabelFontHeight = 10.0f;

    /** Every column: the slots, then the channels. */
    constexpr int columnCount = Constants::matrixSlotCount + Constants::outputBusCount;

    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

MixMatrixComponent::MixMatrixComponent(const ConfigKeys::MixMatrixType key, ParameterRegistry& registry, DomainStateRegistry& domainState,
                                       DomainStateWatcher& watcher, ModulationUiState* modulation)
    : config(ConfigFactory::getInstance().getMixMatrixConfig(key)), domainState(domainState), watcher(watcher),
      cablesHandle(domainState.resolve(MixConfigs::generatorCablesID))
{
    ManualAnchor::set(*this, ManualAnchors::mixMatrix);

    watcher.watch(this, cablesHandle, cableWatchDivisor, [this] { repaint(); });

    // Row by row, left to right, so the keyboard's arrows walk the grid.
    for (int row = 0; row < Constants::matrixSlotCount; ++row)
    {
        for (int column = 0; column < columnCount; ++column)
        {
            const bool modulates = column < Constants::matrixSlotCount;
            const auto kind = modulates ? MatrixCellComponent::Kind::Modulation : MatrixCellComponent::Kind::Output;
            const int destination = modulates ? column : column - Constants::matrixSlotCount;

            auto cell = std::make_unique<MatrixCellComponent>(config, kind, row, destination, registry, domainState, watcher, modulation);
            addAndMakeVisible(cell.get());

            if (! modulates)
                cell->onOpenUnison = [this, row, destination] { openUnison(row, destination); };

            cells[(size_t) row][(size_t) column] = std::move(cell);
        }
    }
}

MixMatrixComponent::~MixMatrixComponent()
{
    watcher.unwatchAll(this);
    stopTimer();
    closeUnison();
}

void MixMatrixComponent::openUnison(const int slot, const int channel)
{
    const int column = Constants::matrixSlotCount + channel;
    const bool openHere = unisonPopup != nullptr && unisonRow == slot && unisonColumn == column;

    closeUnison();

    if (openHere)
        return;

    unisonRow = slot;
    unisonColumn = column;

    unisonPopup = std::make_unique<UnisonPopupComponent>(config, slot * Constants::matrixSlotCount + channel, domainState, watcher);
    unisonPopup->onDismiss = [this]
    {
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<MixMatrixComponent>(this)]
        {
            if (safe != nullptr)
                safe->closeUnison();
        });
    };

    const auto& cell = cells[(size_t) slot][(size_t) (Constants::matrixSlotCount + channel)];
    const auto below = juce::Rectangle<int>(cell->getX(), cell->getBottom(), config.getPopupWidth(), config.getPopupHeight());
    const auto above = below.withBottomY(cell->getY());

    unisonPopup->setBounds((below.getBottom() <= getHeight() ? below : above).constrainedWithin(getLocalBounds()));
    addAndMakeVisible(unisonPopup.get());
    unisonPopup->toFront(true);

    juce::Desktop::getInstance().addGlobalMouseListener(this);
}

void MixMatrixComponent::closeUnison()
{
    if (unisonPopup == nullptr)
        return;

    juce::Desktop::getInstance().removeGlobalMouseListener(this);
    unisonPopup.reset();
    unisonRow = unisonColumn = -1;
}

void MixMatrixComponent::mouseDown(const juce::MouseEvent& event)
{
    if (unisonPopup == nullptr || unisonPopup->containsScreenPoint(event.getScreenPosition()))
        return;

    // The count box that opened it is left to its own click, which toggles the popup shut.
    if (cells[(size_t) unisonRow][(size_t) unisonColumn]->getSecondaryScreenBounds().contains(event.getScreenPosition()))
        return;

    closeUnison();
}

void MixMatrixComponent::glowRow(const int slot)
{
    glowingRow = slot;
    startTimer(glowMs);
    repaint();
}

void MixMatrixComponent::timerCallback()
{
    stopTimer();
    glowingRow = -1;
    repaint();
}

int MixMatrixComponent::getRequiredHeight() const
{
    return rowY(Constants::matrixSlotCount) - config.getRowGap();
}

int MixMatrixComponent::columnX(const int column) const
{
    const int gridX = config.getLeftGap() + config.getLabelWidth();
    const int gridWidth = getWidth() - gridX - config.getRightGap();

    return gridX + column * gridWidth / columnCount;
}

int MixMatrixComponent::rowY(const int row) const
{
    return config.getHeaderHeight() + config.getRowGap() + row * (config.getRowHeight() + config.getRowGap());
}

void MixMatrixComponent::paint(juce::Graphics& g)
{
    const int gridX = config.getLeftGap() + config.getLabelWidth();
    const int gridBottom = getRequiredHeight();
    const int halfWidth = columnX(Constants::matrixSlotCount) - gridX;

    g.setColour(colourOf(config.getModTintKey()).withAlpha(config.getTintOpacity()));
    g.fillRect(gridX, 0, halfWidth, gridBottom);

    g.setColour(colourOf(config.getOutputTintKey()).withAlpha(config.getTintOpacity()));
    g.fillRect(gridX + halfWidth, 0, columnX(columnCount) - gridX - halfWidth, gridBottom);

    g.setColour(colourOf(config.getLabelKey()));
    g.setFont(FontManager::getInstance().get(FontManager::Mono).withHeight(columnLabelFontHeight));

    for (int column = 0; column < columnCount; ++column)
    {
        const auto label = column < Constants::matrixSlotCount ? MixConfigs::slotName(column)
                                                               : "Ch " + juce::String(column - Constants::matrixSlotCount + 1);

        g.drawText(label, columnX(column), 0, columnX(column + 1) - columnX(column), config.getHeaderHeight(), juce::Justification::centred, false);
    }

    g.setFont(FontManager::getInstance().get(FontManager::Mono).withHeight(rowLabelFontHeight));

    for (int row = 0; row < Constants::matrixSlotCount; ++row)
    {
        g.setColour(colourOf(isSlotFed && ! isSlotFed(row) ? config.getEmptyLabelKey() : config.getLabelKey()));
        g.drawText(MixConfigs::slotName(row), config.getLeftGap(), rowY(row), config.getLabelWidth(), config.getRowHeight(),
                   juce::Justification::centred, false);
    }
}

void MixMatrixComponent::paintOverChildren(juce::Graphics& g)
{
    // The self-modulation cells, which feed back rather than reach another slot; over the cell's own
    // controls, since they cover the whole cell and would hide a tint drawn beneath them.
    g.setColour(colourOf(config.getDiagonalTintKey()).withAlpha(config.getDiagonalTintOpacity()));

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        g.fillRect(columnX(slot), rowY(slot), columnX(slot + 1) - columnX(slot), config.getRowHeight());

    if (glowingRow < 0)
        return;

    g.setColour(colourOf(config.getGlowKey()).withAlpha(config.getGlowOpacity()));
    g.fillRect(0, rowY(glowingRow), getWidth() - config.getRightGap(), config.getRowHeight());
}

void MixMatrixComponent::resized()
{
    for (int row = 0; row < Constants::matrixSlotCount; ++row)
        for (int column = 0; column < columnCount; ++column)
            cells[(size_t) row][(size_t) column]->setBounds(columnX(column), rowY(row), columnX(column + 1) - columnX(column), config.getRowHeight());
}
