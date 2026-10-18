/*
  ==============================================================================

    ConsoleController.h
    Created: 2 Oct 2026 9:23:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Console/CommandHistory.h"
#include "Console/CommandInterpreter.h"
#include "Console/ConsoleComponent.h"
#include "Core/Logging/LogHistory.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"

//==============================================================================

/**
    Decides where the console lives and keeps that choice and whether it is open in settings.json.

    Owned by the editor and declared after its floating layer, so it closes its window before the layer is
    destroyed. The layer hosts the console in a floating window or, detached, in its own OS window.
*/
class ConsoleController
{
public:
    /**
        @param log                   this instance's log.
        @param commandHistoryStorage the processor's command history list.
        @param floatingLayer         the editor's layer, for the in-editor host.
        @param relayoutEditor        re-lays out the editor; the controller adds the layer's detached windows to it.
        @param persistSettings       writes settings.json.
    */
    ConsoleController(LogHistory& log, juce::StringArray& commandHistoryStorage,
                      FloatingLayerComponent& floatingLayer, std::function<void()> relayoutEditor,
                      std::function<void()> persistSettings);

    /** Closes whichever host is open without recording it as closed, so the next editor reopens it. */
    ~ConsoleController();

    /** Opens the console in the remembered host, or brings an open one to the front; records it as open. */
    void open();

    /** Closes the console and records it as closed. */
    void close();

    /** close() when open, open() otherwise. */
    void toggle();

    /** Whether the layer shows the console, floating or detached. */
    [[nodiscard]] bool isOpen() const;

private:
    /** A new console wired to this controller's log, interpreter and history. */
    [[nodiscard]] std::unique_ptr<ConsoleComponent> buildContent();

    /** Opens the console in a floating window owned by nothing, detaching it at the config's OS window size when that host is remembered. */
    void openInFloatingLayer();

    /** Closes the console's window, touching no setting. */
    void closeHosts();

    /** The relayout the interpreter's repaint and every skin load call. */
    void relayoutAll();

    /** Records whether the console is open, then persists the settings. */
    void recordOpen(bool open);

    FloatingLayerComponent& floatingLayer;
    std::function<void()> relayoutEditor;
    std::function<void()> persistSettings;

    LogHistory& log;
    CommandHistory history;
    CommandInterpreter interpreter;

    FloatingLayerComponent::WindowId floatingWindowId = FloatingLayerComponent::invalidWindowId;

    // Set while closeHosts() or the destructor runs, so the floating window's onClosed does not record a user close.
    bool closingInternally = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleController)
};
