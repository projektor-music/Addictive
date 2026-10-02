/*
  ==============================================================================

    ConsoleController.cpp
    Created: 2 Oct 2026 9:23:53pm
    Author:  Projektor

  ==============================================================================
*/

#include "ConsoleController.h"

#include "Core/FileHandling/UserFolders.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Components/Relayout.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    const juce::String consoleTitle = "Console";
}

//==============================================================================

ConsoleController::ConsoleController(LogHistory& logToShow, juce::StringArray& commandHistoryStorage,
                                     FloatingLayerComponent& layer, std::function<void()> relayoutEditorToUse,
                                     std::function<void()> persistSettingsToUse)
    : floatingLayer(layer),
      relayoutEditor(std::move(relayoutEditorToUse)),
      persistSettings(std::move(persistSettingsToUse)),
      log(logToShow),
      history(commandHistoryStorage),
      interpreter({ &logToShow, [this] { relayoutAll(); }, persistSettings, UserFolders::skins(), UserFolders::logs() })
{
}

ConsoleController::~ConsoleController()
{
    cancelPendingUpdate();
    closeHosts();
}

void ConsoleController::open()
{
    if (osWindow != nullptr)
        osWindow->toFront(true);
    else if (floatingLayer.getWindow(floatingWindowId) != nullptr)
        floatingLayer.bringToFront(floatingWindowId);
    else if (UserSettingsManager::getInstance().isConsoleInOsWindow())
        openInOsWindow();
    else
        openInFloatingLayer();

    recordOpen(true);
}

void ConsoleController::close()
{
    closeHosts();
    recordOpen(false);
}

void ConsoleController::toggle()
{
    if (isOpen())
        close();
    else
        open();
}

bool ConsoleController::isOpen() const
{
    return osWindow != nullptr || floatingLayer.getWindow(floatingWindowId) != nullptr;
}

void ConsoleController::requestSwap()
{
    pending = Pending::Swap;
    triggerAsyncUpdate();
}

void ConsoleController::handleAsyncUpdate()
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
        settings.setConsoleInOsWindow(! settings.isConsoleInOsWindow());
        open();
    }
}

std::unique_ptr<ConsoleComponent> ConsoleController::buildContent(const bool detached)
{
    auto content = std::make_unique<ConsoleComponent>(ConfigKeys::ConsoleComponent, log, interpreter, history);
    content->setDetached(detached);
    content->onDetachToggled = [this] { requestSwap(); };
    return content;
}

void ConsoleController::openInOsWindow()
{
    const auto& config = ConfigFactory::getInstance().getConsoleConfig(ConfigKeys::ConsoleComponent);

    osWindow = std::make_unique<OsWindowComponent>(consoleTitle, buildContent(true),
                                                   config.getOsWindowWidth(), config.getOsWindowHeight());

    // Deferred, because the close button that asks is part of the window being destroyed.
    osWindow->onCloseRequested = [this]
    {
        pending = Pending::Close;
        triggerAsyncUpdate();
    };
}

void ConsoleController::openInFloatingLayer()
{
    floatingWindowId = floatingLayer.open(buildContent(false), consoleTitle, nullptr, [this]
    {
        floatingWindowId = FloatingLayerComponent::invalidWindowId;

        if (! closingInternally)
            recordOpen(false);
    });
}

void ConsoleController::closeHosts()
{
    const juce::ScopedValueSetter<bool> internal(closingInternally, true);

    osWindow.reset();

    if (floatingWindowId != FloatingLayerComponent::invalidWindowId)
    {
        floatingLayer.close(floatingWindowId);
        floatingWindowId = FloatingLayerComponent::invalidWindowId;
    }
}

void ConsoleController::relayoutAll()
{
    if (relayoutEditor)
        relayoutEditor();

    if (osWindow != nullptr)
        Relayout::wholeTree(*osWindow);
}

void ConsoleController::recordOpen(bool open)
{
    UserSettingsManager::getInstance().setConsoleOpen(open);

    if (persistSettings)
        persistSettings();
}
