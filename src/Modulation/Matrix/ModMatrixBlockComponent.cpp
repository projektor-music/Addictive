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
#include "Graphics/Components/BoxPainter.h"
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
      state(stateToUse),
      source(sourceToEdit),
      target(targetToEdit),
      occurrence(stateToUse.getRouter().occurrenceOf(assignmentIndex))
{
    auto& router = state.getRouter();
    auto& domainState = router.getDomainStateRegistry();

    const auto assignmentEntry = domainState.resolve(DomainStateConfigs::modAssignmentID);
    const auto* description = ModulationUiState::findSource(source);
    // A copy after the first is numbered, so two blocks of one modulator can be told apart.
    const auto name = (description != nullptr ? description->name : juce::String())
                    + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : juce::String());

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

    sourceName = std::make_unique<TextLabelStaticComponent>(config.getBlockNameKey(), name);

    // The label does not take clicks, so a press on the name reaches this block, which focuses the modulator.
    sourceName->setInterceptsMouseClicks(false, false);

    depthField = std::make_unique<TextLabelDraggableComponent>(config.getBlockDepthKey(), *depthEditable);
    ManualAnchor::set(*depthField, ManualAnchors::modulationRowDepth);

    // Only an assignment onto a real value has a modulatable depth, as an amount's own amount is plain.
    if (! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target))
        depthField->wireModulation(state, ModulationTargets::depthTargetFor(source, target, occurrence));

    bipolarToggle = std::make_unique<ButtonTextComponent>(config.getBlockPolarityKey(), "\xc2\xb1");
    ManualAnchor::set(*bipolarToggle, ManualAnchors::modulationRowBipolar);
    bipolarToggle->onToggle = [this](const bool on)
    {
        state.getRouter().setAssignmentBipolar(state.getRouter().findAssignment(source, target, occurrence), on);
    };

    removeButton = std::make_unique<ButtonIconComponent>(config.getBlockRemoveKey(), juce::String::charToString(iconCross));
    ManualAnchor::set(*removeButton, ManualAnchors::modulationRowRemove);
    removeButton->setTitle("Remove Assignment");
    removeButton->onClick = [this]
    {
        // Through removeAssignment(), so the strip pruning and the amount cascade apply.
        const int index = state.getRouter().findAssignment(source, target, occurrence);

        if (index >= 0)
            state.getRouter().removeAssignment(index);
    };

    addAndMakeVisible(sourceName.get());
    addAndMakeVisible(depthField.get());
    addAndMakeVisible(bipolarToggle.get());
    addAndMakeVisible(removeButton.get());

    // The children's enters and exits too, so hovering the depth field still counts as hovering the block.
    addMouseListener(this, true);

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
    const int index = state.getRouter().findAssignment(source, target, occurrence);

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

void ModMatrixBlockComponent::mouseDown(const juce::MouseEvent& event)
{
    // Listening to the children as well, so only a press on the block itself is handled here.
    if (event.eventComponent != this)
        return;

    if (sourceName->getBounds().contains(event.getPosition()))
    {
        state.setFocused(source);

        return;
    }

    // The depth field's own clicks are spent already, so the reading switch lives on the block's background.
    showNativeDepth = ! showNativeDepth;

    depthField->repaint();
}

//==============================================================================

void ModMatrixBlockComponent::mouseEnter(const juce::MouseEvent&)
{
    updateHover();
}

void ModMatrixBlockComponent::mouseExit(const juce::MouseEvent&)
{
    updateHover();
}

void ModMatrixBlockComponent::updateHover()
{
    const bool over = isMouseOver(true);

    if (over == hovered)
        return;

    hovered = over;

    if (onHoverChanged)
        onHoverChanged(hovered);
}

//==============================================================================

void ModMatrixBlockComponent::paint(juce::Graphics& g)
{
    const auto accent = state.getAccent(source);

    BoxPainter::paint(g, getLocalBounds().toFloat(), accent.withAlpha(config.getBlockFillOpacity()), accent,
                      config.getOutlineWidth(), 0.0f);
}

void ModMatrixBlockComponent::resized()
{
    auto content = getContentBounds();

    auto top = content.removeFromTop(config.getControlHeight());
    content.removeFromTop(config.getSectionGap());
    auto bottom = content.removeFromTop(config.getControlHeight());

    const auto removeArea = top.removeFromRight(config.getControlHeight());
    top.removeFromRight(config.getSectionGap());

    const auto bipolarArea = bottom.removeFromRight(config.getControlHeight());
    bottom.removeFromRight(config.getSectionGap());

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
