/*
  ==============================================================================

    ModulationRowComponent.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationRowComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The icon typeface's cross glyph, which is what a delete button draws. */
    constexpr juce::juce_wchar iconCross = 0x0058;

    /**
        How often the row polls the assignment entry, as a divisor of the watcher's tick.

        The same divisor every other settings watch in the plugin uses. What it costs is latency
        between an armed drag elsewhere and this row's toggle reseeding, which nobody is watching
        for -- a depth being dragged is already the field's own repaint.
    */
    constexpr int watchRateDivisor = 4;

    /** How many decimal places the depth reads to, in either of its two readings. */
    constexpr int depthDecimals = 1;

    /** The widest a depth can be, and what a percentage reading is a fraction of. */
    constexpr float depthExtent = 1.0f;
    constexpr float percentScale = 100.0f;
}

//==============================================================================

ModulationRowComponent::ModulationRowComponent(const ConfigKeys::ModulationRowType key,
                                               ModulationUiState& stateToUse,
                                               const ModulationSourceId sourceToEdit,
                                               const ModTarget targetToEdit,
                                               const int occurrenceToEdit)
    : config(ConfigFactory::getInstance().getModulationRowConfig(key)),
      state(stateToUse),
      source(sourceToEdit),
      target(targetToEdit),
      occurrence(occurrenceToEdit)
{
    ManualAnchor::set(*this, ManualAnchors::modulationRow);

    auto& router = state.getRouter();
    auto& domainState = router.getDomainStateRegistry();

    const auto assignmentEntry = domainState.resolve(DomainStateConfigs::modAssignmentID);

    // The index is fixed at construction and the popup rebuilds this row whenever the assignment
    // list moves, which is what keeps the two agreeing -- a removal anywhere shuffles every index
    // above it, and a row that refreshed in place would then be editing its neighbour.
    const int index = router.findAssignment(source, target, occurrence);

    depthEditable = std::make_unique<DomainStateEditableParameter>(
        domainState, state.getWatcher(), assignmentEntry, index, "Depth",
        ParameterFormats::Unit::Normalised, depthDecimals,
        DomainStateConfigs::modAssignmentDepthLane);

    // The entry declares a range as wide as the largest target number, because one of its lanes has
    // to hold one. A depth's range is -1..1, and a field offered the entry's would travel four
    // thousand units to cross two.
    depthEditable->setDisplayRange({ -depthExtent, depthExtent });

    depthEditable->setTextFormatter([this](const float plain) { return depthText(plain); });

    const auto* description = ModulationUiState::findSource(source);

    // A copy after the first is numbered, so two rows of one modulator can be told apart.
    const auto name = (description != nullptr ? description->name : juce::String())
                    + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : juce::String());

    sourceName = std::make_unique<TextLabelStaticComponent>(config.getSourceNameKey(), name);

    // The label does not take clicks, so a press on the name reaches this row -- which is what makes
    // the reading switch reachable without spending a gesture the depth field already owns.
    sourceName->setInterceptsMouseClicks(false, false);

    depthField = std::make_unique<TextLabelDraggableComponent>(config.getDepthFieldKey(), *depthEditable);
    ManualAnchor::set(*depthField, ManualAnchors::modulationRowDepth);

    // Only an assignment onto a real value has a modulatable depth, as an amount's own amount is plain.
    if (! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target))
        depthField->wireModulation(state, ModulationTargets::depthTargetFor(source, target, occurrence));

    bipolarToggle = std::make_unique<ButtonTextComponent>(config.getBipolarKey(), "\xc2\xb1");
    ManualAnchor::set(*bipolarToggle, ManualAnchors::modulationRowBipolar);
    bipolarToggle->onToggle = [this](const bool on)
    {
        state.getRouter().setAssignmentBipolar(state.getRouter().findAssignment(source, target, occurrence), on);
    };

    removeButton = std::make_unique<ButtonIconComponent>(config.getRemoveKey(),
                                                          juce::String::charToString(iconCross));
    ManualAnchor::set(*removeButton, ManualAnchors::modulationRowRemove);
    removeButton->onClick = [this] { removeAssignment(); };
    removeButton->setTitle("Remove Assignment");

    addAndMakeVisible(sourceName.get());
    addAndMakeVisible(depthField.get());
    addAndMakeVisible(bipolarToggle.get());
    addAndMakeVisible(removeButton.get());

    // Watched rather than pushed to, so an armed drag on the control underneath moves this row's
    // toggle without either surface knowing the other exists.
    state.getWatcher().watch(this, assignmentEntry, watchRateDivisor, [this] { reloadFromState(); });

    reloadFromState();
}

ModulationRowComponent::~ModulationRowComponent()
{
    // Required rather than tidy: the watcher stores a bare owner pointer and would call into freed
    // memory on the next tick.
    state.getWatcher().unwatchAll(this);
}

//==============================================================================

void ModulationRowComponent::reloadFromState()
{
    const int index = state.getRouter().findAssignment(source, target, occurrence);

    if (index >= 0)
        bipolarToggle->setToggleState(state.getRouter().getAssignment(index).bipolar,
                                      juce::dontSendNotification);

    // dontSendNotification above, deliberately: this is the entry being read back, and notifying
    // would turn every outside write into a write of our own straight back at it.
    repaint();
}

void ModulationRowComponent::removeAssignment()
{
    // Resolved at the moment of the click rather than held, because a removal anywhere else shifts
    // every index above it and this row may have been sitting open across one.
    const int index = state.getRouter().findAssignment(source, target, occurrence);

    if (index >= 0)
        state.getRouter().removeAssignment(index);
}

void ModulationRowComponent::setRemovable(const bool canRemove)
{
    if (removable == canRemove)
        return;

    removable = canRemove;

    removeButton->setVisible(removable);
    resized();
}

juce::String ModulationRowComponent::depthText(const float depth) const
{
    if (! showNativeDepth)
        return juce::String(depth * percentScale, depthDecimals) + " %";

    return state.getRouter().nativeDepthText(target, depth);
}

//==============================================================================

juce::Rectangle<int> ModulationRowComponent::getAccentBounds() const
{
    return getLocalBounds().withWidth(config.getAccentWidth());
}

void ModulationRowComponent::mouseDown(const juce::MouseEvent& event)
{
    // The strip is the modulator's identity here, so pressing it is the natural way to say "show me
    // this one" -- which is the whole of this row's contribution to focus.
    if (getAccentBounds().contains(event.getPosition()))
    {
        state.setFocused(source);

        return;
    }

    // Anywhere else on the row's OWN background, which is the name's band: the two readings swap.
    // The depth field's own clicks are spent already -- drag adjusts, double-click resets,
    // right-click raises -- so the switch cannot live on the number it switches.
    showNativeDepth = ! showNativeDepth;

    depthField->repaint();
}

//==============================================================================

void ModulationRowComponent::paint(juce::Graphics& g)
{
    g.setColour(state.getAccent(source));
    g.fillRect(getAccentBounds());
}

void ModulationRowComponent::resized()
{
    auto content = getContentBounds();

    // The strip first, because it is measured from the row's own edge rather than from the padded
    // content box -- it is the row's identity mark, not one of its controls.
    content.removeFromLeft(juce::jmax(0, config.getAccentWidth() - content.getX()));

    // Taken off the right in the order they read: the delete icon last, the toggle inside it, the
    // depth field inside that, and the name keeps whatever is left.
    if (removable)
    {
        const auto removeArea = content.removeFromRight(config.getRemoveWidth());

        std::vector<LayoutParticipant*> removeRow { removeButton.get() };
        layoutRow(removeRow, removeArea);
    }

    const auto bipolarArea = content.removeFromRight(config.getBipolarWidth());
    const auto depthArea = content.removeFromRight(config.getDepthWidth());

    std::vector<LayoutParticipant*> bipolarRow { bipolarToggle.get() };
    std::vector<LayoutParticipant*> depthRow { depthField.get() };
    std::vector<LayoutParticipant*> nameRow { sourceName.get() };

    // Through layoutRow() rather than setBounds(), because that call is the one place the
    // editor-wide downscale step is applied.
    layoutRow(bipolarRow, bipolarArea);
    layoutRow(depthRow, depthArea);
    layoutRow(nameRow, content);
}
