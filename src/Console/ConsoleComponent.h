/*
  ==============================================================================

    ConsoleComponent.h
    Created: 2 Oct 2026 9:23:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <optional>

#include "Console/CommandHistory.h"
#include "Console/CommandInterpreter.h"
#include "Console/ConsoleConfig.h"
#include "Core/Logging/LogHistory.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/TextEditor/TextTerminalComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"

//==============================================================================

/**
    The logging and command window's content: the terminal, then a row of level filter, command field,
    send button and swap-window button.

    Polls its log every pollIntervalMs and rebuilds the terminal only when the log's sequence moved or the
    level filter changed. Enter and the send button both run the field's line; Up and Down browse the
    history; Tab completes, and a Tab that changes nothing lists the candidates in the log.
*/
class ConsoleComponent  : public BaseComponent,
                          private juce::Timer,
                          private juce::KeyListener
{
public:
    /** Resolves `key`'s config and builds the five children; `log`, `interpreter` and `history` must outlive it. */
    ConsoleComponent(ConfigKeys::ConsoleType key, LogHistory& log, CommandInterpreter& interpreter,
                     CommandHistory& history);

    ~ConsoleComponent() override;

    /** Fired when the swap-window button is clicked; the owner moves the console to its other host. */
    std::function<void()> onSwapHost;

    void paint(juce::Graphics& g) override;

    /** The row comes off the bottom at rowHeight and is laid out with layoutRow(); the terminal takes the rest. */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** How often the log is checked for new lines. */
    static constexpr int pollIntervalMs = 100;

private:
    void timerCallback() override;

    /** Handles Up, Down and Tab pressed in the command field; every other key passes through. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    /** Runs the field's line, records it in the history and clears the field. */
    void submit();

    /** Rebuilds the terminal from the log entries at or above the chosen level. */
    void refreshTerminal();

    const ConsoleConfig& config;
    LogHistory& log;
    CommandInterpreter& interpreter;
    CommandHistory& history;

    std::unique_ptr<TextTerminalComponent> terminal;
    std::unique_ptr<MenuDropdownComponent> levelDropdown;
    std::unique_ptr<TextEntryComponent> entry;
    std::unique_ptr<ButtonIconComponent> sendButton;
    std::unique_ptr<ButtonTextComponent> swapButton;

    LogLevel minimumLevel = LogLevel::Info;
    juce::uint64 shownSequence = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleComponent)
};
