/*
  ==============================================================================

    ModulationBarComponent.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationBarComponent.h"
#include "Graphics/Components/BoxPainter.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

ModulationBarComponent::ModulationBarComponent(const ConfigKeys::ModulationBarType key,
                                               ModulationUiState& state)
    : config(ConfigFactory::getInstance().getModulationBarConfig(key))
{
    for (const auto& description : ModulationUiState::getSources())
    {
        auto chip = std::make_unique<ModulationChipComponent>(config.getChipKey(), state, description.id);
        ManualAnchor::set(*chip, ManualAnchors::modulationChip);

        addAndMakeVisible(chip.get());
        chips.push_back(std::move(chip));
    }
}

ModulationBarComponent::~ModulationBarComponent() = default;

//==============================================================================

int ModulationBarComponent::getRequiredWidth() const
{
    if (chips.empty())
        return 0;

    const int count = (int) chips.size();

    // One more gap than there are chips: a gap sits before the first chip and after the last as well as between them.
    return count * config.getChipWidth() + (count + 1) * config.getChipGap();
}

void ModulationBarComponent::paint(juce::Graphics& g)
{
    const auto area = getContentBounds().toFloat();
    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    BoxPainter::paint(g, area, colours.get(factory.getStateColorConfig(config.getBackgroundKey()).getBase()),
                      colours.get(factory.getStateColorConfig(config.getOutlineKey()).getBase()),
                      config.getOutlineWidth(), config.getOutlineRounding());
}

void ModulationBarComponent::resized()
{
    auto row = getContentBounds();

    // The gap before the first chip too, so the chips sit the same distance from the box's left edge as from each other.
    row.removeFromLeft(config.getChipGap());

    for (auto& chip : chips)
    {
        const auto slot = row.removeFromLeft(config.getChipWidth());

        // Through layoutRow() rather than setBounds(), because that call is the one place the
        // editor-wide downscale step is applied -- a child positioned by hand silently opts out of
        // GlobalScaleManager. One child per call, since each has its own slot rather than a share of
        // a common one.
        std::vector<LayoutParticipant*> chipRow { chip.get() };
        layoutRow(chipRow, slot, juce::FlexBox::Direction::row, juce::FlexItem::AlignSelf::center);

        row.removeFromLeft(config.getChipGap());
    }
}
