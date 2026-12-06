/*
  ==============================================================================

    ModulatorRackComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulatorRackComponent.h"

#include <algorithm>

#include "Core/Util/Constants.h"
#include "Core/Util/PluginClipboard.h"
#include "Core/Util/StateTransfer.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Modulation/Ahdsr/AhdsrComponent.h"
#include "Modulation/Lfo/LfoComponent.h"
#include "Modulation/ModWheel/ModWheelComponent.h"
#include "Graphics/Util/CardShadow.h"
#include "Core/Randomization/Randomization.h"
#include "Modulation/ModulatorRandomizer.h"

//==============================================================================

ModulatorRackComponent::ModulatorRackComponent(ModulatorRoster& rosterToUse, ParameterRegistry& registryToUse,
                                               DomainStateRegistry& domainStateToUse, DomainStateWatcher& watcherToUse,
                                               FloatingLayerComponent& floatingLayerToUse,
                                               ModulationUiState& modulationToUse)
    : roster(rosterToUse), registry(registryToUse), domainState(domainStateToUse), watcher(watcherToUse),
      floatingLayer(floatingLayerToUse), modulation(modulationToUse)
{
    addCard = std::make_unique<ModulatorAddCardComponent>(roster);
    addCard->onAdded = [this](const ModulationSourceId source) { pendingAdded = source; };
    addAndMakeVisible(addCard.get());

    watcher.watch(this, roster.getOrderHandle(), 1, [this] { sync(); });

    sync();
}

ModulatorRackComponent::~ModulatorRackComponent()
{
    watcher.unwatchAll(this);
}

void ModulatorRackComponent::paint(juce::Graphics& g)
{
    CardShadow::paintBehindChildren(g, *this);
}

void ModulatorRackComponent::resized()
{
    int x = inset;

    for (const auto& card : cards)
    {
        card.panel->setTopLeftPosition(x, inset);
        x = card.panel->getBoundsInParent().getRight() + Constants::modulatorRackInset;
    }

    addCard->setBounds(x, inset, Constants::modulatorAddCardWidth, juce::jmax(0, getHeight() - inset));
}

int ModulatorRackComponent::getRequiredWidth() const
{
    return addCard->getBoundsInParent().getRight() + inset;
}

void ModulatorRackComponent::setInset(const int newInset)
{
    inset = newInset;

    resized();
}

void ModulatorRackComponent::sync()
{
    const auto order = roster.getOrder();
    bool changed = false;

    const auto held = [&order](const ModulationSourceId source)
    {
        return std::find(order.begin(), order.end(), source) != order.end();
    };

    for (auto card = cards.begin(); card != cards.end();)
    {
        if (held(card->source))
        {
            ++card;
            continue;
        }

        modulation.sourceRemoved(card->source);
        card = cards.erase(card);
        changed = true;
    }

    std::vector<Card> ordered;

    for (const auto source : order)
    {
        const auto existing = std::find_if(cards.begin(), cards.end(), [source](const Card& card)
        {
            return card.source == source;
        });

        if (existing == cards.end())
        {
            auto panel = makeCard(source);
            addAndMakeVisible(panel.get());
            CardShadow::setCasting(*panel, true);
            ordered.push_back({ source, std::move(panel) });
            changed = true;
            continue;
        }

        // Compared by what will stand at this place, so a reorder from a preset load counts as a change.
        changed = changed || existing - cards.begin() != (juce::int64) ordered.size();
        ordered.push_back(std::move(*existing));
    }

    cards = std::move(ordered);

    if (! changed)
        return;

    resized();

    if (onRosterChanged)
        onRosterChanged();

    if (pendingAdded != ModulationSourceId::None && findCard(pendingAdded) != nullptr)
    {
        if (onCardAdded)
            onCardAdded(pendingAdded);

        pendingAdded = ModulationSourceId::None;
    }
}

PanelComponent* ModulatorRackComponent::findCard(const ModulationSourceId source) const
{
    for (const auto& card : cards)
        if (card.source == source)
            return card.panel.get();

    return nullptr;
}

void ModulatorRackComponent::openCardMenu(const ModulationSourceId source, juce::Component& header)
{
    copyPasteMenu.extraNodes = [] { return std::vector<MenuNode> { Randomization::folder(Randomization::Presets::None) }; };
    copyPasteMenu.onExtraChosen = [this, source](const juce::String& id)
    {
        ModulatorRandomizer::perform(id, source, registry, domainState, random);
    };

    const int lfo = ModulationTargets::lfoInstanceOf(source);

    // Only an LFO or an envelope can be copied; a Mod Wheel's menu holds the folder alone.
    copyPasteMenu.showsClipboard = lfo >= 0 || ModulationTargets::envelopeInstanceOf(source) >= 0;

    if (! copyPasteMenu.showsClipboard)
    {
        copyPasteMenu.toggleFor(header, header.getLocalBounds());
        return;
    }

    const auto layout = lfo >= 0 ? StateTransfer::lfoLayout(lfo)
                                 : StateTransfer::envelopeLayout(ModulationTargets::envelopeInstanceOf(source));

    // One kind per modulator type, so an LFO only ever pastes onto an LFO.
    static const juce::Identifier lfoKind { "Lfo" };
    static const juce::Identifier envelopeKind { "Envelope" };
    const auto kind = lfo >= 0 ? lfoKind : envelopeKind;

    copyPasteMenu.canPaste = [kind] { return PluginClipboard::getInstance().holds(kind); };

    copyPasteMenu.onCopy = [this, layout, kind]
    {
        juce::ValueTree copied(kind);
        copied.appendChild(StateTransfer::captureSettings(layout, registry, domainState), nullptr);
        copied.appendChild(StateTransfer::captureModulation(layout, modulation.getRouter()), nullptr);
        PluginClipboard::getInstance().set(copied);
    };

    copyPasteMenu.onPaste = [this, layout, kind](const bool withModulation)
    {
        const auto copied = PluginClipboard::getInstance().get(kind);

        if (! copied.isValid())
            return;

        StateTransfer::applySettings(copied.getChildWithName(StateTransfer::settingsNode), layout, registry, domainState);

        if (withModulation)
            StateTransfer::applyModulation(copied.getChildWithName(StateTransfer::modulationNode), layout,
                                           modulation.getRouter(), domainState);
    };

    copyPasteMenu.toggleFor(header, header.getLocalBounds());
}

std::unique_ptr<PanelComponent> ModulatorRackComponent::makeCard(const ModulationSourceId source)
{
    std::unique_ptr<PanelComponent> panel;

    if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
        panel = std::make_unique<LfoComponent>(ConfigKeys::Lfo, lfo, registry, domainState, watcher, floatingLayer, &modulation);
    else if (const int envelope = ModulationTargets::envelopeInstanceOf(source); envelope >= 0)
        panel = std::make_unique<AhdsrComponent>(ConfigKeys::Envelope, AhdsrBinding::envelope(envelope), registry, &modulation);
    else
        panel = std::make_unique<ModWheelComponent>(ConfigKeys::ModWheel, ModulationTargets::modWheelInstanceOf(source), registry,
                                                    domainState, watcher);

    // Load-bearing, because the panel's default close deletes the panel.
    if (auto* header = panel->getHeader())
    {
        header->onClose = [this, source] { requestRemove(source); };

        header->onContextClick = [this, source, header](juce::Point<int>) { openCardMenu(source, *header); };
    }

    return panel;
}

void ModulatorRackComponent::requestRemove(const ModulationSourceId source)
{
    if (roster.assignmentCount(source) == 0)
    {
        roster.remove(source);
        return;
    }

    removeConfirm = std::make_unique<ConfirmPopupComponent>(ConfigKeys::ConfirmPopup,
                                                            "Remove " + ModulatorRoster::nameOf(source) + " and its assignments?",
                                                            "Remove");

    removeConfirm->onConfirm = [this, source] { roster.remove(source); };
    removeConfirm->onCancel = [] {};

    if (! removeConfirm->showOver(*this))
        removeConfirm.reset();
}
