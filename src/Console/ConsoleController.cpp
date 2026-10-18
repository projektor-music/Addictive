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
    closeHosts();
}

void ConsoleController::open()
{
    if (floatingLayer.isOpen(floatingWindowId))
        floatingLayer.bringToFront(floatingWindowId);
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
    return floatingLayer.isOpen(floatingWindowId);
}

std::unique_ptr<ConsoleComponent> ConsoleController::buildContent()
{
    return std::make_unique<ConsoleComponent>(ConfigKeys::ConsoleComponent, log, interpreter, history);
}

void ConsoleController::openInFloatingLayer()
{
    floatingWindowId = floatingLayer.open(buildContent(), consoleTitle, nullptr, [this]
    {
        floatingWindowId = FloatingLayerComponent::invalidWindowId;

        if (! closingInternally)
            recordOpen(false);
    });

    floatingLayer.setDetachedChangedCallback(floatingWindowId, [this](const bool detached)
    {
        UserSettingsManager::getInstance().setConsoleInOsWindow(detached);

        if (persistSettings)
            persistSettings();
    });

    if (UserSettingsManager::getInstance().isConsoleInOsWindow())
    {
        // The OS window opens at the content's size, so the floating window is sized to the OS window's first.
        const auto& config = ConfigFactory::getInstance().getConsoleConfig(ConfigKeys::ConsoleComponent);

        if (auto* window = floatingLayer.getWindow(floatingWindowId))
            window->setContentSize(config.getOsWindowWidth(), config.getOsWindowHeight());

        floatingLayer.detach(floatingWindowId);
    }
}

void ConsoleController::closeHosts()
{
    const juce::ScopedValueSetter<bool> internal(closingInternally, true);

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

    floatingLayer.relayoutDetachedWindows();
}

void ConsoleController::recordOpen(bool open)
{
    UserSettingsManager::getInstance().setConsoleOpen(open);

    if (persistSettings)
        persistSettings();
}
