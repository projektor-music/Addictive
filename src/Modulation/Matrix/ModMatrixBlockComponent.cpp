/*
  ==============================================================================

    ModMatrixBlockComponent.cpp
    Created: 24 Oct 2026 6:30:05pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModMatrixBlockComponent.h"

#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The icon typeface's cross glyph, which is what a delete button draws. */
    constexpr juce::juce_wchar iconCross = 0x0058;

    /** How often the block polls the assignment entry, as a divisor of the watcher's tick; the popup row's rate. */
    constexpr int watchRateDivisor = 4;

    /** How many decimal places the depth reads to, in either of its two readings. */
    constexpr int depthDecimals = 1;

    /** The widest a depth can be, and what a percentage reading is a fraction of. */
    constexpr float depthExtent = 1.0f;
    constexpr float percentScale = 100.0f;
}

//==============================================================================

ModMatrixBlockComponent::ModMatrixBlockComponent(const ModMatrixConfig& configToUse, ModulationUiState& stateToUse,
                                                 const ModulationSourceId sourceToEdit, const ModTarget targetToEdit,
                                                 const int assignmentIndex)
    : config(configToUse),
      rowConfig(ConfigFactory::getInstance().getModulationRowConfig(configToUse.getBlockRowKey())),
      state(stateToUse),
      source(sourceToEdit),
      target(targetToEdit)
{
    auto& router = state.getRouter();
    auto& domainState = router.getDomainStateRegistry();

    const auto assignmentEntry = domainState.resolve(DomainStateConfigs::modAssignmentID);
    const auto* description = ModulationUiState::findSource(source);
    const auto name = description != nullptr ? description->name : juce::String();

    setNavigationRole(Role::Level);
    setTitle(name);
    ManualAnchor::set(*this, ManualAnchors::modulationRow);

    depthEditable = std::make_unique<DomainStateEditableParameter>(
        domainState, state.getWatcher(), assignmentEntry, assignmentIndex, "Depth",
        ParameterFormats::Unit::Normalised, depthDecimals,
        DomainStateConfigs::modAssignmentDepthLane);

    // The entry's declared range is as wide as a target number; a depth is -1..1.
    depthEditable->setDisplayRange({ -depthExtent, depthExtent });
    depthEditable->setTextFormatter([this](const float plain) { return depthText(plain); });

    sourceName = std::make_unique<TextLabelStaticComponent>(rowConfig.getSourceNameKey(), name);

    // The label does not take clicks, so a press on the name reaches this block's reading switch.
    sourceName->setInterceptsMouseClicks(false, false);

    depthField = std::make_unique<TextLabelDraggableComponent>(rowConfig.getDepthFieldKey(), *depthEditable);
    ManualAnchor::set(*depthField, ManualAnchors::modulationRowDepth);

    // Only an assignment onto a real value has a modulatable depth, as an amount's own amount is plain.
    if (! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target))
        depthField->wireModulation(state, ModulationTargets::depthTargetFor(source, target));

    bipolarToggle = std::make_unique<ButtonTextComponent>(rowConfig.getBipolarKey(), "\xc2\xb1");
    ManualAnchor::set(*bipolarToggle, ManualAnchors::modulationRowBipolar);
    bipolarToggle->onToggle = [this](const bool on)
    {
        // Re-assigning the same pair rather than writing the lane, so polarity goes through the one call that knows what an assignment is.
        const int current = state.getRouter().findAssignment(source, target);

        if (current >= 0)
            state.getRouter().assign(source, target, state.getRouter().getAssignment(current).depth, on);
    };

    removeButton = std::make_unique<ButtonIconComponent>(rowConfig.getRemoveKey(), juce::String::charToString(iconCross));
    ManualAnchor::set(*removeButton, ManualAnchors::modulationRowRemove);
    removeButton->setTitle("Remove Assignment");
    removeButton->onClick = [this]
    {
        // Through removeAssignment(), so the strip pruning and the amount cascade apply.
        const int index = state.getRouter().findAssignment(source, target);

        if (index >= 0)
            state.getRouter().removeAssignment(index);
    };

    addAndMakeVisible(sourceName.get());
    addAndMakeVisible(depthField.get());
    addAndMakeVisible(bipolarToggle.get());
    addAndMakeVisible(removeButton.get());

    state.getWatcher().watch(this, assignmentEntry, watchRateDivisor, [this] { reloadFromState(); });

    reloadFromState();
}

ModMatrixBlockComponent::~ModMatrixBlockComponent()
{
    // Required rather than tidy: the watcher stores a bare owner pointer and would call into freed memory on the next tick.
    state.getWatcher().unwatchAll(this);
}

//==============================================================================

void ModMatrixBlockComponent::reloadFromState()
{
    const int index = state.getRouter().findAssignment(source, target);

    if (index >= 0)
        bipolarToggle->setToggleState(state.getRouter().getAssignment(index).bipolar, juce::dontSendNotification);

    repaint();
}

juce::String ModMatrixBlockComponent::depthText(const float depth) const
{
    if (! showNativeDepth)
        return juce::String(depth * percentScale, depthDecimals) + " %";

    return state.getRouter().nativeDepthText(target, depth);
}

//==============================================================================

juce::Rectangle<int> ModMatrixBlockComponent::getAccentBounds() const
{
    return getLocalBounds().withWidth(rowConfig.getAccentWidth());
}

void ModMatrixBlockComponent::mouseDown(const juce::MouseEvent& event)
{
    if (getAccentBounds().contains(event.getPosition()))
    {
        state.setFocused(source);

        return;
    }

    // The depth field's own clicks are spent already, so the reading switch lives on the block's background.
    showNativeDepth = ! showNativeDepth;

    depthField->repaint();
}

//==============================================================================

void ModMatrixBlockComponent::paint(juce::Graphics& g)
{
    g.setColour(state.getAccent(source));
    g.fillRect(getAccentBounds());
}

void ModMatrixBlockComponent::resized()
{
    auto content = getContentBounds();

    // The strip is measured from the block's own edge rather than the padded content box, as the popup row's is.
    content.removeFromLeft(juce::jmax(0, rowConfig.getAccentWidth() - content.getX()));

    const auto top = content.removeFromTop(content.getHeight() / 2);
    auto bottom = content;

    const auto removeArea = bottom.removeFromRight(rowConfig.getRemoveWidth());
    const auto bipolarArea = bottom.removeFromRight(rowConfig.getBipolarWidth());

    std::vector<LayoutParticipant*> nameRow { sourceName.get() };
    std::vector<LayoutParticipant*> removeRow { removeButton.get() };
    std::vector<LayoutParticipant*> bipolarRow { bipolarToggle.get() };
    std::vector<LayoutParticipant*> depthRow { depthField.get() };

    // Through layoutRow() rather than setBounds(), because that call is where the editor-wide downscale applies.
    layoutRow(nameRow, top);
    layoutRow(removeRow, removeArea);
    layoutRow(bipolarRow, bipolarArea);
    layoutRow(depthRow, bottom);
}
