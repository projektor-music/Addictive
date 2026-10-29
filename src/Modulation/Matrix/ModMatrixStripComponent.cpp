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
#include "Graphics/Components/BoxPainter.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The icon typeface's power glyph, which is what a bypass toggle draws. */
    constexpr juce::juce_wchar iconPower = 0xE3DA;

    /** The icon typeface's cross glyph, which is what a delete button draws. */
    constexpr juce::juce_wchar iconCross = 0x0058;

    /** How often the card polls the strip entry, as a divisor of the watcher's tick; the plugin-wide settings rate. */
    constexpr int watchRateDivisor = 4;

    /** What a percentage reading of the amount is a fraction of. */
    constexpr float percentScale = 100.0f;
}

//==============================================================================

ModMatrixStripComponent::ModMatrixStripComponent(const ModMatrixConfig& configToUse, ModulationUiState& stateToUse,
                                                 const ModulationRouter::OrderedStrip& strip,
                                                 const std::vector<LiveCable>& cables)
    : config(configToUse),
      state(stateToUse),
      target(strip.target)
{
    auto& router = state.getRouter();
    auto& domainState = router.getDomainStateRegistry();

    const auto name = ModTargetPath::cardLabel(target, state, cables);
    flatName = name.replace("\n", " ");
    const auto stripEntry = domainState.resolve(DomainStateConfigs::modStripID);

    setNavigationRole(Role::Level);
    setTitle(flatName);
    ManualAnchor::set(*this, ManualAnchors::modMatrixStrip);

    nameLabel = std::make_unique<TextLabelStaticComponent>(config.getStripNameKey(), name);
    nameLabel->setInterceptsMouseClicks(false, false);

    blockList = std::make_unique<juce::Component>();
    body = std::make_unique<ViewportVerticalComponent>(config.getBodyViewportKey());
    body->setViewedComponent(blockList.get(), false);

    analyzer = std::make_unique<ModMatrixAnalyzerComponent>(config, state, target);

    for (const int index : strip.assignmentIndices)
    {
        const auto source = router.getAssignment(index).source;
        auto block = std::make_unique<ModMatrixBlockComponent>(config, state, source, target, index);

        block->onHoverChanged = [this, index, source](const bool over)
        {
            const auto accent = state.getAccent(source).withAlpha(config.getHighlightOpacity());

            if (over)
                analyzer->setHighlightSource([this, index] { return std::optional { rangeOf(index) }; }, accent);
            else
                analyzer->setHighlightSource({}, accent);
        };

        blockList->addAndMakeVisible(block.get());
        blocks.push_back(std::move(block));
    }

    addModulatorMenu = std::make_unique<MenuDropdownComponent>(config.getAddMenuKey(), std::vector<MenuNode> {});
    addModulatorMenu->setTriggerText(juce::String("+"));
    addModulatorMenu->setTitle("Add Modulator");
    ManualAnchor::set(*addModulatorMenu, ManualAnchors::modMatrixAddModulator);
    addModulatorMenu->onBeforeOpen = [this] { addModulatorMenu->setNodes(addableModulators()); };
    addModulatorMenu->onSelect = [this](const juce::String& id)
    {
        // A fresh copy even when the modulator is already on the card; a drop and an armed press still go through addModulator().
        state.getRouter().addAssignment((ModulationSourceId) id.getIntValue(), target, 0.0f, false);
    };
    blockList->addChildComponent(addModulatorMenu.get());
    addModulatorMenu->setVisible(! addableModulators().empty());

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

    bypassToggle = std::make_unique<ButtonTextComponent>(config.getBypassKey(),
                                                         juce::String::charToString(iconPower).toStdString());
    bypassToggle->setTitle("Bypass");
    ManualAnchor::set(*bypassToggle, ManualAnchors::modMatrixStripBypass);
    bypassToggle->onToggle = [this](const bool on) { state.getRouter().setStripBypassed(target, on); };

    deleteButton = std::make_unique<ButtonIconComponent>(config.getDeleteKey(), juce::String::charToString(iconCross));
    deleteButton->setTitle("Delete");
    ManualAnchor::set(*deleteButton, ManualAnchors::modMatrixStripCloseAll);
    deleteButton->onClick = [this] { beginDelete(); };

    addAndMakeVisible(nameLabel.get());
    addAndMakeVisible(body.get());
    addAndMakeVisible(analyzer.get());
    addAndMakeVisible(amountLabel.get());
    addAndMakeVisible(bypassToggle.get());
    addAndMakeVisible(deleteButton.get());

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

void ModMatrixStripComponent::beginDelete()
{
    auto& router = state.getRouter();

    // An empty card has nothing to lose, so it goes without asking.
    if (! router.hasAssignments(target))
    {
        router.removeAllAssignmentsOn(target);
        return;
    }

    deleteConfirm = std::make_unique<ConfirmPopupComponent>(
        ConfigKeys::ConfirmPopup, "Delete \"" + flatName + "\" and its modulators?", "Delete");

    // The tab rebuilds from its own watch on the next tick, so this card is never destroyed inside the callback.
    deleteConfirm->onConfirm = [this] { state.getRouter().removeAllAssignmentsOn(target); };
    deleteConfirm->onCancel = [] {};

    if (! deleteConfirm->showOver(*this))
        deleteConfirm.reset();
}

std::vector<MenuNode> ModMatrixStripComponent::addableModulators() const
{
    std::vector<MenuNode> nodes;

    for (const auto& source : ModulationUiState::getSources())
        if (state.getRouter().countAssignments(source.id, target) < ModulationTargets::maxAssignmentsPerPair)
            nodes.push_back({ source.name, juce::String((int) source.id), {} });

    return nodes;
}

juce::Range<float> ModMatrixStripComponent::rangeOf(const int assignmentIndex) const
{
    auto& router = state.getRouter();
    const auto assignment = router.getAssignment(assignmentIndex);

    const float base = router.baseNormalised(target);
    const float span = assignment.depth * router.getStrip(target).amount;

    const auto range = assignment.bipolar ? juce::Range<float>::between(base - span * 0.5f, base + span * 0.5f)
                                          : juce::Range<float>::between(base, base + span);

    return range.getIntersectionWith({ 0.0f, 1.0f });
}

void ModMatrixStripComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (onRowWheel)
        onRowWheel(event, wheel);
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

    // A modulator already on the card keeps its depth; the new block appears on the tab's next watch tick.
    if (source == ModulationSourceId::None || router.findAssignment(source, target) >= 0)
        return;

    router.assign(source, target, 0.0f, false);
}

//==============================================================================

void ModMatrixStripComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    const auto outline = colours.get(factory.getStateColorConfig(config.getStripOutlineKey()).getBase());

    BoxPainter::paint(g, getLocalBounds().toFloat(),
                      colours.get(factory.getStateColorConfig(config.getStripBackgroundKey()).getBase()),
                      outline, config.getOutlineWidth(), 0.0f);

    g.setColour(outline);
    g.fillRect(dividerBounds);
}

void ModMatrixStripComponent::resized()
{
    const int gap = config.getSectionGap();
    const int control = config.getControlHeight();

    auto area = getLocalBounds().reduced(config.getStripInset());

    const auto nameArea = area.removeFromTop(config.getNameHeight());
    area.removeFromTop(gap);

    auto stage = area.removeFromBottom(config.getBottomStageHeight());
    area.removeFromBottom(gap);
    dividerBounds = area.removeFromBottom(juce::roundToInt(config.getOutlineWidth()));
    area.removeFromBottom(gap);

    analyzer->setBounds(stage.removeFromLeft(config.getAnalyzerWidth()));
    stage.removeFromLeft(gap);

    const auto amountLabelArea = stage.removeFromTop(config.getLabelHeight());
    const auto amountFieldArea = stage.removeFromTop(control);
    stage.removeFromTop(gap);

    auto buttons = stage.removeFromTop(control);
    const int buttonWidth = (buttons.getWidth() - gap) / 2;
    const auto bypassArea = buttons.removeFromLeft(buttonWidth);
    const auto deleteArea = buttons.removeFromRight(buttonWidth);

    std::vector<LayoutParticipant*> nameRow { nameLabel.get() };
    std::vector<LayoutParticipant*> amountLabelRow { amountLabel.get() };
    std::vector<LayoutParticipant*> bypassRow { bypassToggle.get() };
    std::vector<LayoutParticipant*> deleteRow { deleteButton.get() };

    // Through layoutRow() rather than setBounds(), because that call is where the editor-wide downscale applies.
    layoutRow(nameRow, nameArea);
    layoutRow(amountLabelRow, amountLabelArea);
    layoutRow(bypassRow, bypassArea);
    layoutRow(deleteRow, deleteArea);

    if (amountField != nullptr)
    {
        std::vector<LayoutParticipant*> amountRow { amountField.get() };
        layoutRow(amountRow, amountFieldArea);
    }

    body->setBounds(area);

    const int blockStep = config.getBlockHeight() + config.getBlockGap();
    const bool showsAdd = addModulatorMenu->isVisible();
    const int listHeight = (int) blocks.size() * blockStep + (showsAdd ? config.getAddCardHeight() : -config.getBlockGap());

    body->layOutContent(juce::jmax(0, listHeight));

    for (size_t index = 0; index < blocks.size(); ++index)
        blocks[index]->setBounds(0, (int) index * blockStep, blockList->getWidth(), config.getBlockHeight());

    std::vector<LayoutParticipant*> addRow { addModulatorMenu.get() };
    layoutRow(addRow, { 0, (int) blocks.size() * blockStep, blockList->getWidth(), config.getAddCardHeight() });
}
