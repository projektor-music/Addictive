/*
  ==============================================================================

    ManualViewerController.cpp
    Created: 4 Oct 2026 10:36:08pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualViewerController.h"

#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Components/General/FloatingWindowComponent.h"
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
    cancelPendingUpdate();
    closeHosts();
}

void ManualViewerController::open(const juce::String& anchor, const juce::String& scope)
{
    lastScope = scope;

    if (osWindow != nullptr)
        osWindow->toFront(true);
    else if (floatingLayer.getWindow(floatingWindowId) != nullptr)
        floatingLayer.bringToFront(floatingWindowId);
    else if (UserSettingsManager::getInstance().isManualViewerInOsWindow())
        openInOsWindow();
    else
        openInFloatingLayer();

    lastAnchor = anchor;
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
    return osWindow != nullptr || floatingLayer.getWindow(floatingWindowId) != nullptr;
}

void ManualViewerController::setLevel(ManualLevel newLevel)
{
    level = newLevel;

    if (auto* viewer = currentViewer())
        viewer->setLevel(level);
}

void ManualViewerController::requestSwap()
{
    pending = Pending::Swap;
    triggerAsyncUpdate();
}

void ManualViewerController::handleAsyncUpdate()
{
    const auto request = pending;
    pending = Pending::None;

    if (request == Pending::Close)
    {
        close();
    }
    else if (request == Pending::Swap)
    {
        auto& settings = UserSettingsManager::getInstance();
        closeHosts();
        settings.setManualViewerInOsWindow(! settings.isManualViewerInOsWindow());

        if (persistSettings)
            persistSettings();

        open(lastAnchor, lastScope);
    }
}

std::unique_ptr<ManualViewerComponent> ManualViewerController::buildContent(const bool detached)
{
    auto content = std::make_unique<ManualViewerComponent>(ConfigKeys::Manual, library, level, lastScope);
    content->setDetached(detached);
    content->onDetachToggled = [this] { requestSwap(); };
    return content;
}

void ManualViewerController::openInOsWindow()
{
    const auto& config = ConfigFactory::getInstance().getManualConfig(ConfigKeys::Manual);

    osWindow = std::make_unique<OsWindowComponent>(viewerTitle, buildContent(true),
                                                   config.getViewerOsWindowWidth(), config.getViewerOsWindowHeight());

    // Deferred, because the close button that asks is part of the window being destroyed.
    osWindow->onCloseRequested = [this]
    {
        pending = Pending::Close;
        triggerAsyncUpdate();
    };
}

void ManualViewerController::openInFloatingLayer()
{
    auto content = buildContent(false);
    auto& detachButton = content->getDetachButton();

    floatingWindowId = floatingLayer.open(std::move(content), viewerTitle, nullptr, [this]
    {
        floatingWindowId = FloatingLayerComponent::invalidWindowId;
    });

    if (auto* window = floatingLayer.getWindow(floatingWindowId))
        window->setTitleBarAccessories({ &detachButton },
                                       ConfigFactory::getInstance().getManualConfig(ConfigKeys::Manual).getViewerDetachButtonWidth());
}

void ManualViewerController::closeHosts()
{
    osWindow.reset();

    if (floatingWindowId != FloatingLayerComponent::invalidWindowId)
    {
        floatingLayer.close(floatingWindowId);
        floatingWindowId = FloatingLayerComponent::invalidWindowId;
    }
}

ManualViewerComponent* ManualViewerController::currentViewer() const
{
    if (osWindow != nullptr)
        return dynamic_cast<ManualViewerComponent*>(osWindow->getContentComponent());

    if (auto* window = floatingLayer.getWindow(floatingWindowId))
        return dynamic_cast<ManualViewerComponent*>(window->getContent());

    return nullptr;
}
