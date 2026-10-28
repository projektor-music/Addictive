/*
  ==============================================================================

    ModMatrixStripComponent.cpp
    Created: 24 Oct 2026 6:19:13pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModMatrixStripComponent.h"

#include <vector>

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterFormats.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The icon typeface's power glyph, which is what a bypass toggle draws. */
    constexpr juce::juce_wchar iconPower = 0xE3DA;

    /** The icon typeface's cross glyph, which is what a remove button draws. */
    constexpr juce::juce_wchar iconCross = 0x0058;

    /** How often the strip polls the strip entry, as a divisor of the watcher's tick; the plugin-wide settings rate. */
    constexpr int watchRateDivisor = 4;

    /** What a percentage reading of the amount is a fraction of. */
    constexpr float percentScale = 100.0f;
}

//==============================================================================

ModMatrixStripComponent::ModMatrixStripComponent(const ModMatrixConfig& configToUse, ModulationUiState& stateToUse,
                                                 const ModulationRouter::OrderedStrip& strip)
    : config(configToUse),
      state(stateToUse),
      target(strip.target)
{
    auto& router = state.getRouter();
    auto& domainState = router.getDomainStateRegistry();

    const auto name = state.targetLabel(target);
    const auto stripEntry = domainState.resolve(DomainStateConfigs::modStripID);

    setNavigationRole(Role::Level);
    setTitle(name);
    ManualAnchor::set(*this, ManualAnchors::modMatrixStrip);

    nameLabel = std::make_unique<TextLabelStaticComponent>(config.getStripNameKey(), name);
    nameLabel->setInterceptsMouseClicks(false, false);

    bypassToggle = std::make_unique<ButtonTextComponent>(config.getBypassKey(),
                                                         juce::String::charToString(iconPower).toStdString());
    bypassToggle->setTitle("Bypass");
    ManualAnchor::set(*bypassToggle, ManualAnchors::modMatrixStripBypass);
    bypassToggle->onToggle = [this](const bool on) { state.getRouter().setStripBypassed(target, on); };

    closeAllButton = std::make_unique<ButtonIconComponent>(config.getCloseAllKey(), juce::String::charToString(iconCross));
    closeAllButton->setTitle("Remove All");
    ManualAnchor::set(*closeAllButton, ManualAnchors::modMatrixStripCloseAll);
    closeAllButton->onClick = [this] { beginCloseAll(); };

    blockList = std::make_unique<juce::Component>();
    body = std::make_unique<ViewportVerticalComponent>(config.getBodyViewportKey());
    body->setViewedComponent(blockList.get(), false);

    for (const int index : strip.assignmentIndices)
    {
        auto block = std::make_unique<ModMatrixBlockComponent>(config, state, router.getAssignment(index).source,
                                                               target, index);

        blockList->addAndMakeVisible(block.get());
        blocks.push_back(std::move(block));
    }

    analyzer = std::make_unique<ModMatrixAnalyzerComponent>(config, state, target);
    addAndMakeVisible(analyzer.get());

    amountLabel = std::make_unique<TextLabelStaticComponent>(config.getAmountLabelKey(), "Amount");
    amountLabel->setInterceptsMouseClicks(false, false);

    // An older preset can leave a modulated target without a strip element, and an adapter needs an element to address.
    if (strip.stripElement >= 0)
    {
        amountEditable = std::make_unique<DomainStateEditableParameter>(
            domainState, state.getWatcher(), stripEntry, strip.stripElement, "Amount",
            ParameterFormats::Unit::Normalised, 0, DomainStateConfigs::modStripAmountLane);

        // The entry's declared range is as wide as a target number; an amount is 0..1.
        amountEditable->setDisplayRange({ 0.0f, 1.0f });
        amountEditable->setTextFormatter([](const float plain) { return juce::String(plain * percentScale, 0) + " %"; });

        amountField = std::make_unique<TextLabelDraggableComponent>(config.getAmountFieldKey(), *amountEditable);
        ManualAnchor::set(*amountField, ManualAnchors::modMatrixStripAmount);

        // An amount or depth strip's own amount is a plain value, since neither has an amount target.
        if (! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target))
            amountField->wireModulation(state, ModulationTargets::amountTargetFor(target));

        addAndMakeVisible(amountField.get());
    }

    addAndMakeVisible(nameLabel.get());
    addAndMakeVisible(bypassToggle.get());
    addAndMakeVisible(closeAllButton.get());
    addAndMakeVisible(body.get());
    addAndMakeVisible(amountLabel.get());

    state.getWatcher().watch(this, stripEntry, watchRateDivisor, [this] { reloadFromState(); });

    reloadFromState();
}

ModMatrixStripComponent::~ModMatrixStripComponent()
{
    // Required rather than tidy: the watcher stores a bare owner pointer and would call into freed memory on the next tick.
    state.getWatcher().unwatchAll(this);
}

//==============================================================================

void ModMatrixStripComponent::reloadFromState()
{
    const bool bypassed = state.getRouter().getStrip(target).bypassed;

    bypassToggle->setToggleState(bypassed, juce::dontSendNotification);
    setAlpha(bypassed ? config.getBypassedAlpha() : 1.0f);
}

void ModMatrixStripComponent::beginCloseAll()
{
    closeAllConfirm = std::make_unique<ConfirmPopupComponent>(
        ConfigKeys::ConfirmPopup, "Remove every modulator from \"" + state.targetLabel(target) + "\"?",
        "Remove All");

    // The tab rebuilds from its own watch on the next tick, so this strip is never destroyed inside the callback.
    closeAllConfirm->onConfirm = [this] { state.getRouter().removeAllAssignmentsOn(target); };
    closeAllConfirm->onCancel = [] {};

    if (! closeAllConfirm->showOver(*this))
        closeAllConfirm.reset();
}

bool ModMatrixStripComponent::isInterestedInDragSource(const SourceDetails& details)
{
    return ModulationUiState::sourceFromDragDescription(details.description) != ModulationSourceId::None;
}

void ModMatrixStripComponent::itemDropped(const SourceDetails& details)
{
    addModulator(ModulationUiState::sourceFromDragDescription(details.description));
}

bool ModMatrixStripComponent::activate()
{
    const auto armed = state.getArmed();

    if (armed == ModulationSourceId::None)
        return false;

    addModulator(armed);

    return true;
}

void ModMatrixStripComponent::addModulator(const ModulationSourceId source)
{
    auto& router = state.getRouter();

    // A modulator already on the strip keeps its depth; the new block appears on the tab's next watch tick.
    if (source == ModulationSourceId::None || router.findAssignment(source, target) >= 0)
        return;

    router.assign(source, target, 0.0f, false);
}

//==============================================================================

juce::Rectangle<int> ModMatrixStripComponent::getAnalyzerBounds() const
{
    auto area = getLocalBounds().reduced((int) config.getOutlineWidth());

    area.removeFromTop(config.getHeaderHeight());
    area.removeFromBottom(config.getFooterHeight());

    return area.removeFromRight(config.getAnalyzerWidth());
}

void ModMatrixStripComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    g.setColour(colours.get(factory.getStateColorConfig(config.getStripBackgroundKey()).getBase()));
    g.fillRect(getLocalBounds());

    g.setColour(colours.get(factory.getStateColorConfig(config.getHeaderBackgroundKey()).getBase()));
    g.fillRect(getLocalBounds().removeFromTop(config.getHeaderHeight()));

    g.setColour(colours.get(factory.getStateColorConfig(config.getStripOutlineKey()).getBase()));
    g.drawRect(getLocalBounds().toFloat(), config.getOutlineWidth());
}

void ModMatrixStripComponent::resized()
{
    auto area = getLocalBounds().reduced((int) config.getOutlineWidth());

    auto header = area.removeFromTop(config.getHeaderHeight());
    const auto closeAllArea = header.removeFromRight(config.getHeaderHeight());
    const auto bypassArea = header.removeFromRight(config.getHeaderHeight());

    auto footer = area.removeFromBottom(config.getFooterHeight());

    if (amountField != nullptr)
    {
        std::vector<LayoutParticipant*> amountRow { amountField.get() };
        layoutRow(amountRow, footer.removeFromRight(config.getAmountFieldWidth()));
    }

    std::vector<LayoutParticipant*> closeAllRow { closeAllButton.get() };
    std::vector<LayoutParticipant*> bypassRow { bypassToggle.get() };
    std::vector<LayoutParticipant*> nameRow { nameLabel.get() };
    std::vector<LayoutParticipant*> amountLabelRow { amountLabel.get() };

    // Through layoutRow() rather than setBounds(), because that call is where the editor-wide downscale applies.
    layoutRow(closeAllRow, closeAllArea);
    layoutRow(bypassRow, bypassArea);
    layoutRow(nameRow, header);
    layoutRow(amountLabelRow, footer);

    analyzer->setBounds(getAnalyzerBounds());

    area.removeFromRight(config.getAnalyzerWidth() + config.getAnalyzerGap());

    body->setBounds(area);
    body->layOutContent((int) blocks.size() * config.getBlockHeight());

    for (size_t index = 0; index < blocks.size(); ++index)
        blocks[index]->setBounds(0, (int) index * config.getBlockHeight(), blockList->getWidth(), config.getBlockHeight());
}
