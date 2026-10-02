/*
  ==============================================================================

    ConsoleComponent.cpp
    Created: 2 Oct 2026 9:23:53pm
    Author:  Projektor

  ==============================================================================
*/

#include "ConsoleComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <algorithm>
#include <vector>

//==============================================================================

namespace
{
    /** The level filter's rows, in LogLevel order, so a row's index is its level. */
    const std::vector<juce::String> levelNames { "Debug", "Info", "Warning", "Error" };

    /** The caret-right glyph the preset browser's forward button already uses. */
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
}

//==============================================================================

ConsoleComponent::ConsoleComponent(ConfigKeys::ConsoleType key, LogHistory& logToShow,
                                   CommandInterpreter& interpreterToUse, CommandHistory& historyToUse)
    : config(ConfigFactory::getInstance().getConsoleConfig(key)),
      log(logToShow), interpreter(interpreterToUse), history(historyToUse)
{
    terminal = std::make_unique<TextTerminalComponent>(config.getTerminalKey());

    levelDropdown = std::make_unique<MenuDropdownComponent>(config.getLevelDropdownKey(), levelNames,
                                                            (int) LogLevel::Info);
    levelDropdown->onSelect = [this](const juce::String& id)
    {
        if (const auto index = (int) std::distance(levelNames.begin(), std::find(levelNames.begin(), levelNames.end(), id));
            index < (int) levelNames.size())
        {
            minimumLevel = (LogLevel) index;
            refreshTerminal();
        }
    };

    entry = std::make_unique<TextEntryComponent>(config.getEntryKey());
    entry->onReturnKey = [this] { submit(); };
    entry->addKeyListener(this);

    sendButton = std::make_unique<ButtonIconComponent>(config.getSendButtonKey(), juce::String::charToString(iconCaretRight));
    sendButton->onClick = [this] { submit(); };

    swapButton = std::make_unique<ButtonTextComponent>(config.getSwapButtonKey(), "Swap Window");
    swapButton->onClick = [this]
    {
        if (onSwapHost)
            onSwapHost();
    };

    addAndMakeVisible(terminal.get());
    addAndMakeVisible(levelDropdown.get());
    addAndMakeVisible(entry.get());
    addAndMakeVisible(sendButton.get());
    addAndMakeVisible(swapButton.get());

    refreshTerminal();
    startTimer(pollIntervalMs);
}

ConsoleComponent::~ConsoleComponent()
{
    stopTimer();
    entry->removeKeyListener(this);
}

void ConsoleComponent::paint(juce::Graphics& g)
{
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    g.fillAll(ColorManager::getInstance().get(background.getBase()));
}

void ConsoleComponent::resized()
{
    auto bounds = getContentBounds();
    const auto row = bounds.removeFromBottom(config.getRowHeight());

    // Through layoutRow() even for the terminal alone, because that call is the one place the
    // editor-wide downscale is applied.
    layoutRow({ terminal.get() }, bounds);
    layoutRow({ levelDropdown.get(), entry.get(), sendButton.get(), swapButton.get() }, row);
}

void ConsoleComponent::timerCallback()
{
    if (log.getSequence() != shownSequence)
        refreshTerminal();
}

bool ConsoleComponent::keyPressed(const juce::KeyPress& key, juce::Component*)
{
    if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
    {
        const auto line = key == juce::KeyPress::upKey ? history.previous(entry->getText()) : history.next();

        if (line.has_value())
        {
            entry->setText(*line, false);
            entry->moveCaretToEnd();
        }

        return true;
    }

    if (key == juce::KeyPress::tabKey)
    {
        const auto current = entry->getText();
        const auto completion = interpreter.complete(current);

        if (completion.line != current)
        {
            entry->setText(completion.line, false);
            entry->moveCaretToEnd();
        }
        else if (! completion.candidates.isEmpty())
        {
            log.add(LogLevel::Info, completion.candidates.joinIntoString("  "));
        }

        return true;
    }

    return false;
}

void ConsoleComponent::submit()
{
    const auto line = entry->getText();
    entry->setText({}, false);

    history.add(line);
    interpreter.execute(line);
    refreshTerminal();
}

void ConsoleComponent::refreshTerminal()
{
    // Read before the entries, so a line added in between moves the sequence again and the next poll shows it.
    shownSequence = log.getSequence();

    std::vector<TextTerminalComponent::Line> lines;

    for (const auto& logEntry : log.getEntries())
        if (logEntry.level >= minimumLevel)
            lines.push_back({ LogHistory::format(logEntry), logEntry.highlight });

    terminal->clearLines();
    terminal->appendLines(lines);
}
