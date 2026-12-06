/*
  ==============================================================================

    ManualModeController.cpp
    Created: 4 Oct 2026 11:02:55pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualModeController.h"

#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"

//==============================================================================

ManualModeController::ManualModeController(juce::Component& editorToCover, ManualLibrary& libraryToShow,
                                           std::function<void(const juce::String& anchor)> openInViewerToUse)
    : editor(editorToCover),
      library(libraryToShow),
      openInViewer(std::move(openInViewerToUse)),
      level(manualLevelFromIndex(UserSettingsManager::getInstance().getManualLevel()))
{
    overlay = std::make_unique<ManualModeOverlayComponent>(*this, editor);
    overlay->setInterceptsMouseClicks(true, true);
    editor.addChildComponent(*overlay);

    library.addChangeListener(this);
}

ManualModeController::~ManualModeController()
{
    library.removeChangeListener(this);
    tooltip.reset();
    editor.removeChildComponent(overlay.get());
}

void ManualModeController::setArmed(bool shouldBeArmed)
{
    if (shouldBeArmed == armed)
        return;

    armed = shouldBeArmed;

    if (! armed)
        closeTooltip();

    overlay->setVisible(armed);
    overlay->setRefreshing(armed);

    if (onArmedChanged)
        onArmedChanged(armed);
}

void ManualModeController::setLevel(ManualLevel newLevel)
{
    level = newLevel;
    overlay->refreshOutlines();

    if (tooltip == nullptr)
        return;

    if (tooltipTarget != nullptr)
        showEntryFor(*tooltipTarget);
    else
        closeTooltip();
}

juce::String ManualModeController::resolveAnchor(juce::Component& component) const
{
    for (auto* c = &component; c != nullptr; c = c->getParentComponent())
    {
        if (const auto anchor = ManualAnchor::of(*c); anchor.isNotEmpty() && library.isDocumented(anchor, level))
            return anchor;

        if (c == &editor)
            break;
    }
    return {};
}

bool ManualModeController::showEntryFor(juce::Component& component)
{
    const auto anchor = resolveAnchor(component);
    const auto* entry = anchor.isNotEmpty() ? library.find(anchor) : nullptr;

    if (entry == nullptr)
    {
        closeTooltip();
        return false;
    }

    const auto& config = ConfigFactory::getInstance().getManualConfig(ConfigKeys::Manual);

    tooltip = std::make_unique<ManualTooltipComponent>(ConfigKeys::Manual, library, ManualLibrary::render(*entry, level));
    tooltip->onOpenInManual = [this] { openInViewer(tooltipAnchor); };
    tooltip->onLinkClicked = [this](const juce::String& target) { openInViewer(target); };

    const juce::Rectangle<int> size { config.getTooltipWidth(), tooltip->getPreferredHeight() };
    const auto area = editor.getLocalArea(&component, component.getLocalBounds());
    tooltip->setBounds(ManualTooltipComponent::placeBeside(area, size, editor.getLocalBounds(), config.getTooltipGap()));
    overlay->addAndMakeVisible(*tooltip);

    tooltipAnchor = anchor;
    tooltipTarget = &component;
    return true;
}

bool ManualModeController::activateFromKeyboard(juce::Component& component, bool alternative)
{
    // Plain Return or Space on chrome keeps working, so the keyboard can still switch tabs.
    if (! alternative && ManualAnchor::isWithinChrome(&component))
        return false;

    const auto anchor = resolveAnchor(component);

    // A second press on a stop whose tooltip already shows opens the entry in the full manual.
    if (tooltip != nullptr && anchor.isNotEmpty() && anchor == tooltipAnchor && tooltipTarget == &component)
    {
        openInViewer(anchor);
        return true;
    }

    showEntryFor(component);
    return true;
}

void ManualModeController::toggleEntryFor(juce::Component& component)
{
    if (tooltip != nullptr && resolveAnchor(component) == tooltipAnchor)
    {
        closeTooltip();
        return;
    }

    showEntryFor(component);
}

bool ManualModeController::closeTooltip()
{
    const bool wasOpen = tooltip != nullptr;

    tooltip.reset();
    tooltipAnchor.clear();
    tooltipTarget = nullptr;

    return wasOpen;
}

void ManualModeController::changeListenerCallback(juce::ChangeBroadcaster*)
{
    overlay->refreshOutlines();

    if (tooltip == nullptr)
        return;

    if (tooltipTarget != nullptr && library.find(tooltipAnchor) != nullptr)
        showEntryFor(*tooltipTarget);
    else
        closeTooltip();
}
