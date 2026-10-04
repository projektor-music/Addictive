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
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** The Log Level submenu's rows, in LogLevel order, so a row's index is its level. */
    const std::vector<juce::String> levelNames { "Debug", "Info", "Warning", "Error" };

    /** Prefixes a Log Level row's id, so the leaf handler tells it from the Detach entry. */
    const juce::String levelIdPrefix = "level/";

    const juce::String detachId = "detach";

    /** The list glyph the preset browser's menu button already uses. */
    constexpr juce::juce_wchar iconList = 0xE2F0;

    /** The caret-right glyph the preset browser's forward button already uses. */
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
}

//==============================================================================

ConsoleComponent::ConsoleComponent(ConfigKeys::ConsoleType key, LogHistory& logToShow,
                                   CommandInterpreter& interpreterToUse, CommandHistory& historyToUse)
    : config(ConfigFactory::getInstance().getConsoleConfig(key)),
      log(logToShow), interpreter(interpreterToUse), history(historyToUse)
{
    ManualAnchor::set(*this, ManualAnchors::console);

    menuButton = std::make_unique<ButtonIconComponent>(config.getMenuButtonKey(), juce::String::charToString(iconList));
    ManualAnchor::set(*menuButton, ManualAnchors::consoleMenu);
    menuButton->onClick = [this] { toggleMenu(); };
    menuButton->setTitle("Menu");

    menu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuDropdownKey()));
    menu->onDismiss = [this] { menu->hide(); };

    completionMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getCompletionDropdownKey()));
    completionMenu->setMaxVisibleRows(config.getCompletionRows());
    completionMenu->onDismiss = [this] { completionMenu->hide(); };

    terminal = std::make_unique<TextTerminalComponent>(config.getTerminalKey());
    ManualAnchor::set(*terminal, ManualAnchors::consoleTerminal);

    entry = std::make_unique<TextEntryComponent>(config.getEntryKey());
    ManualAnchor::set(*entry, ManualAnchors::consoleEntry);
    entry->onReturnKey = [this] { submit(); };
    entry->addKeyListener(this);

    // Off, so a chosen completion leaves the caret at the end of the line rather than selecting it all.
    entry->setSelectAllWhenFocused(false);

    sendButton = std::make_unique<ButtonIconComponent>(config.getSendButtonKey(), juce::String::charToString(iconCaretRight));
    ManualAnchor::set(*sendButton, ManualAnchors::consoleSend);
    sendButton->onClick = [this] { submit(); };
    sendButton->setTitle("Send");

    addAndMakeVisible(menuButton.get());
    addAndMakeVisible(terminal.get());
    addAndMakeVisible(entry.get());
    addAndMakeVisible(sendButton.get());

    rebuildTerminal();
    startTimer(pollIntervalMs);
}

ConsoleComponent::~ConsoleComponent()
{
    stopTimer();
    entry->removeKeyListener(this);
}

void ConsoleComponent::setDetached(const bool isDetached)
{
    detached = isDetached;
}

//==============================================================================

void ConsoleComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    g.fillAll(colours.get(factory.getStateColorConfig(config.getBackgroundKey()).getBase()));

    g.setColour(colours.get(factory.getStateColorConfig(config.getHeaderBackgroundKey()).getBase()));
    g.fillRect(getHeaderBounds());
}

void ConsoleComponent::resized()
{
    auto bounds = getContentBounds();

    auto header = bounds.removeFromTop(config.getHeaderHeight());
    menuButton->setBounds(header.removeFromRight(header.getHeight() + menuButton->getTotalMarginWidth()));

    // Square send button: as wide as the row is tall, plus its own margin.
    auto row = bounds.removeFromBottom(config.getRowHeight());
    sendButton->setBounds(row.removeFromRight(row.getHeight() + sendButton->getTotalMarginWidth()));
    entry->setBounds(row);

    terminal->setBounds(bounds);
}

juce::Rectangle<int> ConsoleComponent::getHeaderBounds() const
{
    return getContentBounds().removeFromTop(config.getHeaderHeight());
}

//==============================================================================

void ConsoleComponent::toggleMenu()
{
    if (menu->isShowing())
    {
        menu->hide();
        return;
    }

    rebuildMenu();
    menu->showFor(*menuButton, menuButton->getLocalBounds());
}

void ConsoleComponent::rebuildMenu()
{
    std::vector<MenuNode> levels;

    for (const auto& name : levelNames)
        levels.push_back({ name, levelIdPrefix + name, {} });

    const std::vector<MenuNode> nodes {
        { "Log Level", {}, levels },
        { detached ? "Attach" : "Detach", detachId, {} },
    };

    menu->setNodes(nodes, [this](const juce::String& id, bool)
    {
        // Hidden first, because Detach destroys this console along with its menu.
        menu->hide();

        if (id.startsWith(levelIdPrefix))
        {
            const auto name = id.fromFirstOccurrenceOf(levelIdPrefix, false, false);
            const auto index = (int) std::distance(levelNames.begin(), std::find(levelNames.begin(), levelNames.end(), name));

            if (index < (int) levelNames.size())
            {
                minimumLevel = (LogLevel) index;
                rebuildTerminal();
            }
        }
        else if (id == detachId && onDetachToggled)
        {
            onDetachToggled();
        }
    });

    menu->setSelectedId(levelIdPrefix + levelNames[(size_t) minimumLevel]);
}

//==============================================================================

void ConsoleComponent::timerCallback()
{
    syncTerminal();
}

bool ConsoleComponent::keyPressed(const juce::KeyPress& key, juce::Component*)
{
    if (completionMenu->isShowing())
    {
        if (key == juce::KeyPress::escapeKey)
        {
            completionMenu->hide();
            return true;
        }

        if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
        {
            completionMenu->moveHighlight(key == juce::KeyPress::upKey ? -1 : 1);
            return true;
        }

        if (key == juce::KeyPress::returnKey && completionMenu->chooseHighlighted())
            return true;

        if (key != juce::KeyPress::tabKey)
            completionMenu->hide();
    }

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

        if (completion.candidates.isEmpty())
            completionMenu->hide();
        else
            showCompletions(completion);

        return true;
    }

    return false;
}

void ConsoleComponent::showCompletions(const CommandInterpreter::Completion& completion)
{
    completionPrefix = completion.candidatePrefix;

    std::vector<MenuNode> nodes;

    for (const auto& candidate : completion.candidates)
        nodes.push_back({ candidate, candidate, {} });

    completionMenu->setNodes(nodes, [this](const juce::String& id, bool) { chooseCompletion(id); });

    const auto height = completionMenu->getHeightForRows(juce::jmin(completion.candidates.size(), config.getCompletionRows()));
    completionMenu->showFor(*entry, { 0, -height, entry->getWidth(), height });
}

void ConsoleComponent::chooseCompletion(const juce::String& candidate)
{
    completionMenu->hide();

    entry->setText(interpreter.complete(completionPrefix + candidate).line, false);
    entry->moveCaretToEnd();
    entry->grabKeyboardFocus();
}

void ConsoleComponent::submit()
{
    completionMenu->hide();

    const auto line = entry->getText();
    entry->setText({}, false);

    history.add(line);
    interpreter.execute(line);
    syncTerminal();
}

//==============================================================================

void ConsoleComponent::syncTerminal()
{
    const auto snapshot = log.getSnapshot();
    const auto moved = snapshot.sequence - shownSequence;

    if (moved == 0)
        return;

    // More new lines than the log keeps means the mirror cannot be lined up with it any more.
    if (moved > (juce::uint64) snapshot.entries.size())
    {
        rebuildTerminal();
        return;
    }

    const int added = (int) moved;
    const int dropped = juce::jlimit(0, (int) mirroredShown.size(),
                                     (int) mirroredShown.size() + added - (int) snapshot.entries.size());

    int droppedShown = 0;

    for (int index = 0; index < dropped; ++index)
    {
        if (mirroredShown.front())
            ++droppedShown;

        mirroredShown.pop_front();
    }

    terminal->removeLeadingLines(droppedShown);

    std::vector<TextTerminalComponent::Line> lines;

    for (auto it = snapshot.entries.end() - added; it != snapshot.entries.end(); ++it)
    {
        const bool shown = it->level >= minimumLevel;
        mirroredShown.push_back(shown);

        if (shown)
            lines.push_back({ LogHistory::format(*it), it->highlight });
    }

    terminal->appendLines(lines);
    shownSequence = snapshot.sequence;
}

void ConsoleComponent::rebuildTerminal()
{
    const auto snapshot = log.getSnapshot();

    terminal->clearLines();
    mirroredShown.clear();

    std::vector<TextTerminalComponent::Line> lines;

    for (const auto& logEntry : snapshot.entries)
    {
        const bool shown = logEntry.level >= minimumLevel;
        mirroredShown.push_back(shown);

        if (shown)
            lines.push_back({ LogHistory::format(logEntry), logEntry.highlight });
    }

    terminal->appendLines(lines);
    shownSequence = snapshot.sequence;
}
