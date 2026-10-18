/*
  ==============================================================================

    ManualViewerController.cpp
    Created: 4 Oct 2026 10:36:08pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualViewerController.h"

#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    const juce::String viewerTitle = "Manual";
}

//==============================================================================

ManualViewerController::ManualViewerController(ManualLibrary& libraryToShow, FloatingLayerComponent& layer,
                                               std::function<void()> persistSettingsToUse)
    : library(libraryToShow),
      floatingLayer(layer),
      persistSettings(std::move(persistSettingsToUse)),
      level(manualLevelFromIndex(UserSettingsManager::getInstance().getManualLevel()))
{
}

ManualViewerController::~ManualViewerController()
{
    closeHosts();
}

void ManualViewerController::open(const juce::String& anchor, const juce::String& scope)
{
    lastScope = scope;

    if (floatingLayer.isOpen(floatingWindowId))
        floatingLayer.bringToFront(floatingWindowId);
    else
        openInFloatingLayer();

    if (auto* viewer = currentViewer())
    {
        viewer->setScope(scope);
        if (anchor.isNotEmpty())
            viewer->scrollToAnchor(anchor);
    }
}

void ManualViewerController::close()
{
    closeHosts();
}

bool ManualViewerController::isOpen() const
{
    return floatingLayer.isOpen(floatingWindowId);
}

void ManualViewerController::setLevel(ManualLevel newLevel)
{
    level = newLevel;

    if (auto* viewer = currentViewer())
        viewer->setLevel(level);
}

std::unique_ptr<ManualViewerComponent> ManualViewerController::buildContent()
{
    return std::make_unique<ManualViewerComponent>(ConfigKeys::Manual, library, level, lastScope);
}

void ManualViewerController::openInFloatingLayer()
{
    floatingWindowId = floatingLayer.open(buildContent(), viewerTitle, nullptr, [this]
    {
        floatingWindowId = FloatingLayerComponent::invalidWindowId;
    });

    floatingLayer.setDetachedChangedCallback(floatingWindowId, [this](const bool detached)
    {
        UserSettingsManager::getInstance().setManualViewerInOsWindow(detached);

        if (persistSettings)
            persistSettings();
    });

    if (UserSettingsManager::getInstance().isManualViewerInOsWindow())
    {
        // The OS window opens at the content's size, so the floating window is sized to the OS window's first.
        const auto& config = ConfigFactory::getInstance().getManualConfig(ConfigKeys::Manual);

        if (auto* window = floatingLayer.getWindow(floatingWindowId))
            window->setContentSize(config.getViewerOsWindowWidth(), config.getViewerOsWindowHeight());

        floatingLayer.detach(floatingWindowId);
    }
}

void ManualViewerController::closeHosts()
{
    if (floatingWindowId != FloatingLayerComponent::invalidWindowId)
    {
        floatingLayer.close(floatingWindowId);
        floatingWindowId = FloatingLayerComponent::invalidWindowId;
    }
}

ManualViewerComponent* ManualViewerController::currentViewer() const
{
    return dynamic_cast<ManualViewerComponent*>(floatingLayer.getContent(floatingWindowId));
}
