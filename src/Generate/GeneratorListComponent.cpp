/*
  ==============================================================================

    GeneratorListComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorListComponent.h"

#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Units/PresetBrowserComponent.h"
#include "PluginProcessor.h"
#include "Graphics/Util/CardShadow.h"

//==============================================================================

GeneratorListComponent::GeneratorListComponent(const ConfigKeys::GeneratorListType key, AddictiveAudioProcessor& processor,
                                               DomainStateWatcher& watcherReference, FloatingLayerComponent* floatingLayer,
                                               ModulationUiState* modulation)
    : config(ConfigFactory::getInstance().getGeneratorListConfig(key)),
      roster(processor.getGeneratorRoster()),
      watcher(watcherReference)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        auto component = std::make_unique<OvertoneComponent>(generator, ConfigKeys::OvertoneComponent,
                                                             processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                                                             watcher, processor.getGeneratorOutputTap(generator),
                                                             floatingLayer, modulation);

        const auto requestRemoval = [this, generator]
        {
            if (onRemoveRequested)
                onRemoveRequested(generator);
        };

        if (auto* browser = component->getPresetBrowser())
            browser->setWindowAction("Remove Generator", requestRemoval);

        // Load-bearing, because the panel's default close deletes a panel this list owns.
        if (auto* header = component->getHeader())
            header->onClose = requestRemoval;

        addChildComponent(component.get());
        CardShadow::setCasting(*component, true);
        generators[(size_t) generator] = std::move(component);
    }

    addSlot = std::make_unique<GeneratorAddSlotComponent>(config.getAddSlotKey());
    addSlot->onTypeChosen = [this](const GeneratorRoster::Type type) { roster.add(type); };
    addSlot->canPaste = [this] { return canPasteGenerator && canPasteGenerator(); };
    addSlot->onPasteChosen = [this](const bool withModulation)
    {
        const int added = roster.add(GeneratorRoster::Type::Overtone);

        if (added >= 0 && onPasteIntoNewGenerator)
            onPasteIntoNewGenerator(added, withModulation);
    };
    addChildComponent(addSlot.get());

    syncWithRoster();

    // Watched rather than called from the add and remove paths, because a preset load changes it too.
    watcher.watch(this, roster.getHandle(), 4, [this] { syncWithRoster(); });
}

GeneratorListComponent::~GeneratorListComponent()
{
    watcher.unwatchAll(this);
}

int GeneratorListComponent::generatorHeight()
{
    return ConfigFactory::getInstance().getPanelConfig(ConfigKeys::OscillatorPanel).getFixedHeight()
        .value_or(Constants::generatorMinHeight);
}

int GeneratorListComponent::getRequiredHeight() const
{
    const int held = (int) roster.getHeld().size();
    const int stacked = held * generatorHeight() + (held - 1) * config.getGeneratorGap();

    return roster.canAdd() ? stacked + config.getGeneratorGap() + config.getAddSlotHeight() : stacked;
}

OvertoneComponent* GeneratorListComponent::generatorFor(const int generator) const
{
    return roster.contains(generator) ? generators[(size_t) generator].get() : nullptr;
}

OvertoneComponent& GeneratorListComponent::generatorAt(const int generator) const
{
    return *generators[(size_t) generator];
}

void GeneratorListComponent::paint(juce::Graphics& g)
{
    CardShadow::paintBehindChildren(g, *this);
}

int GeneratorListComponent::getCardRight() const noexcept
{
    // Narrower than the list by the shadow's depth, so the right-hand shadow has room to show.
    return juce::jmax(0, getWidth() - CardShadow::depth);
}

void GeneratorListComponent::resized()
{
    const int width = getCardRight();
    int y = 0;

    for (const int generator : roster.getHeld())
    {
        generators[(size_t) generator]->setBounds(0, y, width, generatorHeight());
        y += generatorHeight() + config.getGeneratorGap();
    }

    addSlot->setBounds(juce::Rectangle<int>(0, y, width, config.getAddSlotHeight())
                           .withSizeKeepingCentre(addSlot->getSquareSize(), addSlot->getSquareSize()));
}

void GeneratorListComponent::syncWithRoster()
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        generators[(size_t) generator]->setVisible(roster.contains(generator));

        if (auto* browser = generators[(size_t) generator]->getPresetBrowser())
            browser->setWindowActionEnabled(roster.canRemove(generator));
    }

    addSlot->setVisible(roster.canAdd());
    resized();

    if (onContentChanged)
        onContentChanged();
}
