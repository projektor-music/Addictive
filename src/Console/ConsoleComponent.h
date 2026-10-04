/*
  ==============================================================================

    ConsoleComponent.h
    Created: 2 Oct 2026 9:23:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <deque>
#include <functional>
#include <memory>
#include <optional>

#include "Console/CommandHistory.h"
#include "Console/CommandInterpreter.h"
#include "Console/ConsoleConfig.h"
#include "Core/Logging/LogHistory.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Components/TextEditor/TextTerminalComponent.h"

//==============================================================================

/**
    The logging and command window's content: a header strip with a menu button, the terminal, and a
    command field with a square send button.

    Polls its log every pollIntervalMs and mirrors it into the terminal incrementally: new entries are
    appended and entries the log trimmed are removed, so a selection or a scrolled-back view survives.
    The header menu holds the Log Level filter and the Detach or Attach entry. Enter and the send button
    both run the field's line; Up and Down browse the history; Tab completes, floating several candidates
    in a list just above the field, which Up, Down and Enter then drive.
*/
class ConsoleComponent  : public BaseComponent,
                          private juce::Timer,
                          private juce::KeyListener
{
public:
    /** Resolves `key`'s config and builds the children; `log`, `interpreter` and `history` must outlive it. */
    ConsoleComponent(ConfigKeys::ConsoleType key, LogHistory& log, CommandInterpreter& interpreter,
                     CommandHistory& history);

    ~ConsoleComponent() override;

    /** Fired when the menu's Detach or Attach entry is chosen; the owner moves the console to its other host. */
    std::function<void()> onDetachToggled;

    /** Whether the console is in its own OS window, which names the menu entry Attach rather than Detach. */
    void setDetached(bool isDetached);

    void paint(juce::Graphics& g) override;

    /** The header comes off the top, the row off the bottom with a square send button on its right, and the terminal takes the rest. */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** How often the log is checked for new lines. */
    static constexpr int pollIntervalMs = 100;

private:
    void timerCallback() override;

    /** Handles Up, Down and Tab pressed in the command field, and Escape, Up, Down and Enter while the completion list shows; every other key passes through. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    /** Runs the field's line, records it in the history and clears the field. */
    void submit();

    /** Floats the candidates in a list just above the command field, replacing any list already shown. */
    void showCompletions(const CommandInterpreter::Completion& completion);

    /** Replaces the field with the chosen candidate's completed line and hides the list. */
    void chooseCompletion(const juce::String& candidate);

    /** Opens the header menu under its button, or closes it when open. */
    void toggleMenu();

    /** Fills the header menu: the Log Level folder with the current level selected, then Detach or Attach. */
    void rebuildMenu();

    /** Appends the log's new entries and removes the ones it trimmed, or rebuilds when too much moved to tell. */
    void syncTerminal();

    /** Clears the terminal and mirrors every kept entry again, for a filter change. */
    void rebuildTerminal();

    /** The header strip, in local coordinates. */
    [[nodiscard]] juce::Rectangle<int> getHeaderBounds() const;

    const ConsoleConfig& config;
    LogHistory& log;
    CommandInterpreter& interpreter;
    CommandHistory& history;

    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<MenuListComponent> menu;
    std::unique_ptr<MenuListComponent> completionMenu;
    std::unique_ptr<TextTerminalComponent> terminal;
    std::unique_ptr<TextEntryComponent> entry;
    std::unique_ptr<ButtonIconComponent> sendButton;

    LogLevel minimumLevel = LogLevel::Info;
    bool detached = false;

    // The candidatePrefix of the completion the list is showing.
    juce::String completionPrefix;
    juce::uint64 shownSequence = 0;

    // One flag per log entry the terminal mirrors, oldest first: whether that entry passed the filter.
    std::deque<bool> mirroredShown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleComponent)
};
