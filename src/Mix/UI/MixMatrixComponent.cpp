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
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/MixConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Mix/MixerEngine.h"

//==============================================================================

namespace
{
    /** How long a row glows, in milliseconds. */
    constexpr int glowMs = 1000;

    /** How often the cable entry is checked for a label change, in watcher ticks. */
    constexpr int cableWatchDivisor = 4;

    constexpr float rowLabelFontHeight = 11.0f;
    constexpr float columnLabelFontHeight = 10.0f;
    constexpr float groupLabelFontHeight = 11.0f;

    /** Every column: the slots, then the channels. */
    constexpr int columnCount = Constants::matrixSlotCount + Constants::outputBusCount;

    static_assert(Constants::matrixSlotCount == Constants::outputBusCount, "the two halves are drawn equally wide");

    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

MixMatrixComponent::MixMatrixComponent(const ConfigKeys::MixMatrixType key, ParameterRegistry& registry, DomainStateRegistry& domainState,
                                       DomainStateWatcher& watcher, ModulationUiState* modulation)
    : config(ConfigFactory::getInstance().getMixMatrixConfig(key)), domainState(domainState), watcher(watcher),
      cablesHandle(domainState.resolve(MixConfigs::generatorCablesID)),
      rosterHandle(domainState.resolve(DomainStateConfigs::generatorRosterID)),
      muteHandle(domainState.resolve(MixConfigs::channelMuteID)),
      soloHandle(domainState.resolve(MixConfigs::channelSoloID))
{
    ManualAnchor::set(*this, ManualAnchors::mixMatrix);

    for (const auto handle : { cablesHandle, rosterHandle, muteHandle, soloHandle })
        watcher.watch(this, handle, cableWatchDivisor, [this] { refreshEnablement(); });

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

    refreshEnablement();
}

void MixMatrixComponent::setSlotFedQuery(std::function<bool(int slot)> query)
{
    isSlotFed = std::move(query);
    refreshEnablement();
}

bool MixMatrixComponent::slotFed(const int slot) const
{
    return ! isSlotFed || isSlotFed(slot);
}

bool MixMatrixComponent::channelSounds(const int channel) const
{
    bool anySolo = false;

    for (int other = 0; other < Constants::outputBusCount; ++other)
        anySolo = anySolo || domainState.get(soloHandle, other) >= 0.5f;

    return MixerEngine::channelSounds(domainState.get(muteHandle, channel) >= 0.5f, domainState.get(soloHandle, channel) >= 0.5f, anySolo);
}

void MixMatrixComponent::refreshEnablement()
{
    for (int row = 0; row < Constants::matrixSlotCount; ++row)
        for (int column = 0; column < columnCount; ++column)
        {
            const bool silentColumn = column >= Constants::matrixSlotCount && ! channelSounds(column - Constants::matrixSlotCount);

            cells[(size_t) row][(size_t) column]->setLocked(! slotFed(row) || silentColumn);
        }

    repaint();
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
    return rowY(Constants::matrixSlotCount) - config.getRowGap() + config.getCardInset();
}

int MixMatrixComponent::halfWidth() const
{
    return (getWidth() - 2 * (config.getCardInset() + config.getLabelWidth()) - config.getDividerWidth()) / 2;
}

int MixMatrixComponent::halfX(const int half) const
{
    const int first = config.getCardInset() + config.getLabelWidth();

    return half == 0 ? first : first + halfWidth() + config.getDividerWidth();
}

int MixMatrixComponent::columnX(const int column) const
{
    constexpr int perHalf = Constants::matrixSlotCount;

    return halfX(column / perHalf) + (column % perHalf) * halfWidth() / perHalf;
}

int MixMatrixComponent::columnRight(const int column) const
{
    constexpr int perHalf = Constants::matrixSlotCount;

    return column % perHalf == perHalf - 1 ? halfX(column / perHalf) + halfWidth() : columnX(column + 1);
}

int MixMatrixComponent::rowY(const int row) const
{
    return config.getCardInset() + config.getGroupHeaderHeight() + config.getHeaderHeight() + config.getRowGap()
         + row * (config.getRowHeight() + config.getRowGap());
}

void MixMatrixComponent::paint(juce::Graphics& g)
{
    const int inset = config.getCardInset();
    const int tintBottom = getRequiredHeight() - inset;

    g.setColour(colourOf(config.getBackgroundKey()));
    g.fillRect(getLocalBounds());

    g.setColour(colourOf(config.getOutlineKey()));
    g.drawRect(getLocalBounds());

    g.setColour(colourOf(config.getModTintKey()).withAlpha(config.getTintOpacity()));
    g.fillRect(halfX(0), inset, halfWidth(), tintBottom - inset);

    g.setColour(colourOf(config.getOutputTintKey()).withAlpha(config.getTintOpacity()));
    g.fillRect(halfX(1), inset, halfWidth(), tintBottom - inset);

    g.setColour(colourOf(config.getLabelKey()));
    g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(groupLabelFontHeight));
    g.drawText("Modulation", halfX(0), inset, halfWidth(), config.getGroupHeaderHeight(), juce::Justification::centred, false);
    g.drawText("Unison/Output", halfX(1), inset, halfWidth(), config.getGroupHeaderHeight(), juce::Justification::centred, false);

    g.setFont(FontManager::getInstance().get(FontManager::Mono).withHeight(columnLabelFontHeight));

    const int columnLabelY = inset + config.getGroupHeaderHeight();

    for (int column = 0; column < columnCount; ++column)
    {
        const bool output = column >= Constants::matrixSlotCount;
        const auto label = output ? "Ch " + juce::String(column - Constants::matrixSlotCount + 1) : MixConfigs::slotName(column);

        g.setColour(colourOf(output && ! channelSounds(column - Constants::matrixSlotCount) ? config.getEmptyLabelKey()
                                                                                             : config.getLabelKey()));
        g.drawText(label, columnX(column), columnLabelY, columnRight(column) - columnX(column), config.getHeaderHeight(),
                   juce::Justification::centred, false);
    }

    g.setFont(FontManager::getInstance().get(FontManager::Mono).withHeight(rowLabelFontHeight));

    for (int row = 0; row < Constants::matrixSlotCount; ++row)
    {
        g.setColour(colourOf(slotFed(row) ? config.getLabelKey() : config.getEmptyLabelKey()));
        g.drawText(MixConfigs::slotName(row), inset, rowY(row), config.getLabelWidth(), config.getRowHeight(),
                   juce::Justification::centred, false);
    }

    // Centred on each row's amount field, the cell's upper half.
    const float arrowX = (float) (halfX(0) + halfWidth()) + 0.5f * (float) config.getDividerWidth();
    const float halfArrowWidth = 0.5f * (float) config.getArrowWidth();
    const float halfArrowHeight = 0.5f * (float) config.getArrowHeight();

    for (int row = 0; row < Constants::matrixSlotCount; ++row)
    {
        g.setColour(colourOf(config.getArrowKey()).withMultipliedAlpha(slotFed(row) ? 1.0f : config.getDisabledOpacity()));

        const float arrowY = (float) rowY(row) + 0.25f * (float) (config.getRowHeight() - config.getRowInnerGap());

        juce::Path arrow;
        arrow.addTriangle(arrowX - halfArrowWidth, arrowY - halfArrowHeight, arrowX - halfArrowWidth, arrowY + halfArrowHeight,
                          arrowX + halfArrowWidth, arrowY);
        g.fillPath(arrow);
    }
}

void MixMatrixComponent::paintOverChildren(juce::Graphics& g)
{
    // The self-modulation cells, which feed back rather than reach another slot; over the cell's own
    // controls, since they cover the whole cell and would hide a tint drawn beneath them.
    g.setColour(colourOf(config.getDiagonalTintKey()).withAlpha(config.getDiagonalTintOpacity()));

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        g.fillRect(columnX(slot), rowY(slot), columnRight(slot) - columnX(slot), config.getRowHeight());

    if (glowingRow < 0)
        return;

    g.setColour(colourOf(config.getGlowKey()).withAlpha(config.getGlowOpacity()));
    g.fillRect(config.getCardInset(), rowY(glowingRow), columnRight(columnCount - 1) - config.getCardInset(), config.getRowHeight());
}

void MixMatrixComponent::resized()
{
    for (int row = 0; row < Constants::matrixSlotCount; ++row)
        for (int column = 0; column < columnCount; ++column)
            cells[(size_t) row][(size_t) column]->setBounds(columnX(column), rowY(row), columnRight(column) - columnX(column), config.getRowHeight());
}
