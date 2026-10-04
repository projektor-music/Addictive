/*
  ==============================================================================

    CommandInterpreter.h
    Created: 2 Oct 2026 8:44:42pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Logging/LogHistory.h"

#include <functional>

//==============================================================================

/**
    Runs console command lines and completes partial ones.

    Writes its results to the log it is given; a config write or skin load is also broadcast to every
    instance's log, because ConfigFactory and ColorManager are process-global.

    Message thread only.
*/
class CommandInterpreter
{
public:
    /** Everything a command reaches outside the config system. */
    struct Context
    {
        // This instance's log; must outlive the interpreter.
        LogHistory* log = nullptr;

        // Re-lays out and repaints whatever shows configs; the repaint command and every skin load call it.
        std::function<void()> relayout;

        // Writes settings.json after the active skin changes.
        std::function<void()> persistSettings;

        juce::File skinsFolder;
        juce::File logsFolder;
    };

    /** What a Tab press produces. */
    struct Completion
    {
        // The line after completing; identical to the input when nothing could be added.
        juce::String line;

        // Every candidate when more than one remains, empty otherwise.
        juce::StringArray candidates;

        // The text a candidate follows to form its line; complete(candidatePrefix + candidate) adds its suffix.
        juce::String candidatePrefix;
    };

    /** @param context what the commands reach; its log must outlive this object. */
    explicit CommandInterpreter(Context context);

    /** Echoes, runs and logs one line; an empty line does nothing. */
    void execute(const juce::String& line);

    /** Completes the last word of `line` by one step: a command name, a config path, a value after `=`, or a skin name. */
    [[nodiscard]] Completion complete(const juce::String& line) const;

    /** "config.get", "config.list", "help", "log.save", "manual.reload", "repaint", "skin.load", "skin.reload", "skin.save". */
    [[nodiscard]] static juce::StringArray getCommandNames();

private:
    /** Runs `config.<path> = <value>`; `line` still holds the "config." prefix. */
    void runWrite(const juce::String& line);

    /** Runs `config.get`. */
    void runGet(const juce::String& argument);

    /** Runs `config.list`: the families, or the keys of the family the argument names, never fields. */
    void runList(const juce::String& argument);

    /** Runs `repaint`. */
    void runRepaint();

    /** Runs `skin.load`; "Default" resets to the defaults. */
    void runSkinLoad(const juce::String& name);

    /** Runs `skin.save`. */
    void runSkinSave(const juce::String& name);

    /** Runs `skin.reload`. */
    void runSkinReload();

    /** Runs `log.save`; an empty name gets a timestamped one. */
    void runLogSave(const juce::String& name);

    /** Runs manual.reload. */
    void runManualReload();

    /** Runs `help`. */
    void runHelp();

    /** Stores `name` as the active skin in both SkinManager and the settings, then persists the settings. */
    void storeActiveSkin(const juce::String& name);

    /** Adds one line to this instance's log. */
    void log(LogLevel level, const juce::String& text) const;

    /** `name` under `folder` with `extension` added when it has none, or an invalid File when the name holds a path. */
    [[nodiscard]] static juce::File resolveName(const juce::File& folder, const juce::String& name,
                                                const juce::String& extension);

    Context context;
};
