/*
  ==============================================================================

    CommandInterpreter.cpp
    Created: 2 Oct 2026 8:44:42pm
    Author:  Projektor

  ==============================================================================
*/

#include "CommandInterpreter.h"

#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Configs/ConfigRegistry.h"
#include "Graphics/Configs/SkinManager.h"
#include "Manual/ManualLibrary.h"

//==============================================================================

namespace
{
    const juce::String configPrefix = "config.";

    /** The commands whose completion ends in a space, because they take an argument. */
    const juce::StringArray commandsTakingArgument { "config.get", "config.list", "log.save", "skin.load", "skin.save" };

    /** `text` without one pair of surrounding double quotes. */
    juce::String unquote(const juce::String& text)
    {
        if (text.length() >= 2 && text.startsWithChar('"') && text.endsWithChar('"'))
            return text.substring(1, text.length() - 1);

        return text;
    }

    /** The longest prefix every one of `words` shares. */
    juce::String commonPrefix(const juce::StringArray& words)
    {
        auto prefix = words[0];

        for (const auto& word : words)
            while (! word.startsWith(prefix))
                prefix = prefix.dropLastCharacters(1);

        return prefix;
    }

    /** "<path> = <value> (<type>)", or the reason the path names nothing. */
    juce::String describePath(const juce::String& text)
    {
        auto& registry = ConfigRegistry::getInstance();
        const auto parsed = registry.parsePath(text);

        if (! parsed.path.has_value())
            return text + ": " + parsed.error;

        return parsed.path->toString() + " = " + registry.get(*parsed.path).value_or(juce::String())
               + " (" + registry.getTypeName(*parsed.path) + ")";
    }

    /** Completes `partial` after `before` against `candidates`, appending `suffix` when exactly one is left. */
    CommandInterpreter::Completion completeWord(const juce::String& before, const juce::String& partial,
                                                const juce::StringArray& candidates, const juce::String& suffix)
    {
        CommandInterpreter::Completion completion { before + partial, {}, before };

        if (candidates.size() == 1)
        {
            completion.line = before + candidates[0] + suffix;
        }
        else if (candidates.size() > 1)
        {
            completion.line = before + commonPrefix(candidates);
            completion.candidates = candidates;
        }

        return completion;
    }
}

//==============================================================================

CommandInterpreter::CommandInterpreter(Context contextToUse)
    : context(std::move(contextToUse))
{
}

void CommandInterpreter::execute(const juce::String& line)
{
    const auto trimmed = line.trim();

    if (trimmed.isEmpty())
        return;

    log(LogLevel::Info, "> " + trimmed);

    if (trimmed.startsWith(configPrefix))
    {
        const auto rest = trimmed.substring(configPrefix.length());
        const auto end = rest.indexOfAnyOf(". \t=");
        const auto segment = end < 0 ? rest : rest.substring(0, end);

        if (segment != "get" && segment != "list")
        {
            runWrite(trimmed);
            return;
        }
    }

    const auto split = trimmed.indexOfAnyOf(" \t");
    const auto command = split < 0 ? trimmed : trimmed.substring(0, split);
    const auto argument = split < 0 ? juce::String() : unquote(trimmed.substring(split).trim());

    if      (command == "config.get")    runGet(argument);
    else if (command == "config.list")   runList(argument);
    else if (command == "repaint")       runRepaint();
    else if (command == "skin.load")     runSkinLoad(argument);
    else if (command == "skin.save")     runSkinSave(argument);
    else if (command == "skin.reload")   runSkinReload();
    else if (command == "log.save")      runLogSave(argument);
    else if (command == "manual.reload") runManualReload();
    else if (command == "help")          runHelp();
    else
        log(LogLevel::Error, "Unknown command '" + command + "'; type help");
}

CommandInterpreter::Completion CommandInterpreter::complete(const juce::String& line) const
{
    auto& registry = ConfigRegistry::getInstance();

    if (const auto equals = line.indexOfChar('='); line.startsWith(configPrefix) && equals >= 0)
    {
        const auto pathText = line.substring(configPrefix.length(), equals).trim();
        const auto partial = line.substring(equals + 1).trimStart();
        const auto parsed = registry.parsePath(pathText);

        if (! parsed.path.has_value())
            return { line, {}, {} };

        juce::StringArray matching;

        for (const auto& choice : registry.getValueChoices(*parsed.path))
            if (choice.startsWith(partial))
                matching.add(choice);

        return completeWord(configPrefix + pathText + " = ", partial, matching, {});
    }

    const auto split = line.indexOfAnyOf(" \t");

    if (split >= 0)
    {
        const auto command = line.substring(0, split);
        const auto before = command + " ";
        const auto argument = line.substring(split).trimStart();

        if (command == "config.get" || command == "config.list")
        {
            const auto paths = registry.complete(argument);
            return completeWord(before, argument, paths.candidates, paths.leaf ? "" : ".");
        }

        if (command == "skin.load" || command == "skin.save")
        {
            auto names = SkinManager::listSkinNames(context.skinsFolder);

            if (command == "skin.load")
                names.addIfNotAlreadyThere(SkinManager::defaultSkinName);

            juce::StringArray matching;

            for (const auto& name : names)
                if (name.startsWith(argument))
                    matching.add(name);

            return completeWord(before, argument, matching, {});
        }

        return { line, {}, {} };
    }

    if (line.startsWith(configPrefix) && juce::CharacterFunctions::isUpperCase(line[configPrefix.length()]))
    {
        const auto partial = line.substring(configPrefix.length());
        const auto paths = registry.complete(partial);
        return completeWord(configPrefix, partial, paths.candidates, paths.leaf ? " = " : ".");
    }

    juce::StringArray matching;

    for (const auto& name : getCommandNames())
        if (name.startsWith(line))
            matching.add(name);

    const bool takesArgument = matching.size() == 1 && commandsTakingArgument.contains(matching[0]);
    return completeWord({}, line, matching, takesArgument ? " " : "");
}

juce::StringArray CommandInterpreter::getCommandNames()
{
    return { "config.get", "config.list", "help", "log.save", "manual.reload", "repaint", "skin.load", "skin.reload", "skin.save" };
}

void CommandInterpreter::runWrite(const juce::String& line)
{
    const auto equals = line.indexOfChar('=');

    if (equals < 0)
    {
        log(LogLevel::Error, "config writes are config.<path> = <value>");
        return;
    }

    const auto pathText = line.substring(configPrefix.length(), equals).trim();
    const auto value = line.substring(equals + 1).trim();
    auto& registry = ConfigRegistry::getInstance();
    const auto parsed = registry.parsePath(pathText);

    if (! parsed.path.has_value())
    {
        log(LogLevel::Error, configPrefix + pathText + ": " + parsed.error);
        return;
    }

    const auto outcome = registry.set(*parsed.path, value);
    const auto label = configPrefix + parsed.path->toString();

    if (outcome.ok)
        LogHistory::broadcast(LogLevel::Info, label + ": " + outcome.oldValue + " -> " + outcome.newValue, true);
    else
        log(LogLevel::Error, label + ": " + outcome.error);
}

void CommandInterpreter::runGet(const juce::String& argument)
{
    if (argument.isEmpty())
    {
        log(LogLevel::Error, "config.get needs a path");
        return;
    }

    auto& registry = ConfigRegistry::getInstance();

    // A key of a non-palette family names no single value, so every field is printed instead.
    const auto segments = juce::StringArray::fromTokens(argument, ".", "");
    const auto* family = registry.findFamily(segments[0]);

    if (segments.size() == 2 && family != nullptr && ! family->getFieldNames().isEmpty()
        && family->getKeyNames().contains(segments[1]))
    {
        for (const auto& field : family->getFieldNames())
            log(LogLevel::Info, describePath(argument + "." + field));

        return;
    }

    const bool valid = registry.parsePath(argument).path.has_value();
    log(valid ? LogLevel::Info : LogLevel::Error, describePath(argument));
}

void CommandInterpreter::runList(const juce::String& argument)
{
    auto& registry = ConfigRegistry::getInstance();

    if (! argument.containsChar('.'))
    {
        if (const auto* family = registry.findFamily(argument))
        {
            log(LogLevel::Info, family->getKeyNames().joinIntoString(", "));
            return;
        }

        bool any = false;

        for (const auto& name : registry.complete({}).candidates)
        {
            if (! name.startsWith(argument))
                continue;

            if (const auto* family = registry.findFamily(name))
            {
                log(LogLevel::Info, name + " (" + juce::String(family->getKeyNames().size()) + " keys)");
                any = true;
            }
        }

        if (! any)
            log(LogLevel::Warning, "No config families start with '" + argument + "'");

        return;
    }

    const auto familyName = argument.upToFirstOccurrenceOf(".", false, false);
    const auto partial = argument.fromFirstOccurrenceOf(".", false, false);
    const auto* family = registry.findFamily(familyName);

    if (family == nullptr)
    {
        log(LogLevel::Warning, "No config family is named '" + familyName + "'");
        return;
    }

    if (partial.containsChar('.'))
    {
        log(LogLevel::Warning, "config.list stops at keys; config.get <Family>.<Key> prints a key's fields");
        return;
    }

    juce::StringArray matching;

    for (const auto& key : family->getKeyNames())
        if (key.startsWith(partial))
            matching.add(key);

    if (matching.isEmpty())
        log(LogLevel::Warning, "No config keys start with '" + argument + "'");
    else
        log(LogLevel::Info, matching.joinIntoString(", "));
}

void CommandInterpreter::runRepaint()
{
    if (context.relayout)
        context.relayout();

    log(LogLevel::Info, "Repainted");
}

void CommandInterpreter::runSkinLoad(const juce::String& name)
{
    if (name.isEmpty())
    {
        log(LogLevel::Error, "skin.load needs a name");
        return;
    }

    auto& skins = SkinManager::getInstance();

    if (name.equalsIgnoreCase(SkinManager::defaultSkinName))
    {
        const auto reset = skins.countChangedValues();
        skins.resetToDefaults();
        storeActiveSkin({});

        if (context.relayout)
            context.relayout();

        LogHistory::broadcast(LogLevel::Info, "Skin '" + juce::String(SkinManager::defaultSkinName) + "' loaded: "
                                              + juce::String(reset) + " values reset", true);
        return;
    }

    const auto file = resolveName(context.skinsFolder, name, ".json");

    if (file == juce::File())
    {
        log(LogLevel::Error, "a name cannot contain a path");
        return;
    }

    const auto result = skins.load(file);

    if (! result.readable)
    {
        log(LogLevel::Error, "Skin '" + name + "' could not be read from " + file.getFullPathName());
        return;
    }

    storeActiveSkin(file.getFileNameWithoutExtension());

    if (context.relayout)
        context.relayout();

    LogHistory::broadcast(LogLevel::Info, "Skin '" + name + "' loaded: " + juce::String(result.appliedCount) + " values", true);

    for (const auto& rejected : result.rejected)
        LogHistory::broadcast(LogLevel::Warning, "Skin '" + name + "': " + rejected);
}

void CommandInterpreter::runSkinSave(const juce::String& name)
{
    if (name.isEmpty())
    {
        log(LogLevel::Error, "skin.save needs a name");
        return;
    }

    if (name.equalsIgnoreCase(SkinManager::defaultSkinName))
    {
        log(LogLevel::Error, "Default is the built-in skin; save under another name");
        return;
    }

    const auto file = resolveName(context.skinsFolder, name, ".json");

    if (file == juce::File())
    {
        log(LogLevel::Error, "a name cannot contain a path");
        return;
    }

    auto& skins = SkinManager::getInstance();

    if (! skins.save(file))
    {
        log(LogLevel::Error, "Skin could not be saved to " + file.getFullPathName());
        return;
    }

    storeActiveSkin(file.getFileNameWithoutExtension());
    log(LogLevel::Info, "Skin saved to " + file.getFullPathName()
                        + " (" + juce::String(skins.countChangedValues()) + " values)");
}

void CommandInterpreter::runSkinReload()
{
    const auto active = SkinManager::getInstance().getActiveSkinName();
    runSkinLoad(active.isEmpty() ? juce::String(SkinManager::defaultSkinName) : active);
}

void CommandInterpreter::runLogSave(const juce::String& name)
{
    const auto fileName = name.isNotEmpty() ? name
                                            : "log-" + juce::Time::getCurrentTime().formatted("%Y-%m-%d_%H-%M-%S");
    const auto file = resolveName(context.logsFolder, fileName, ".txt");

    if (file == juce::File())
    {
        log(LogLevel::Error, "a name cannot contain a path");
        return;
    }

    if (context.log != nullptr && context.log->saveTo(file))
        log(LogLevel::Info, "Log saved to " + file.getFullPathName());
    else
        log(LogLevel::Error, "The log could not be saved to " + file.getFullPathName());
}

void CommandInterpreter::runManualReload()
{
    auto& library = ManualLibrary::getInstance();
    const auto folder = ManualLibrary::getSourceFolder();

    if (! library.loadFromFolder(folder))
    {
        log(LogLevel::Error, "No manual found at " + folder.getFullPathName());
        return;
    }

    log(LogLevel::Info, "Manual reloaded: " + juce::String(library.getFileCount()) + " files");
    for (const auto& problem : library.getProblems())
        log(LogLevel::Warning, problem);
}

void CommandInterpreter::runHelp()
{
    for (const auto* text : { "config.<Family>.<Key>.<field> = <value>  writes a config value",
                              "config.Color.<Name> = <RRGGBB>  writes a palette colour",
                              "config.get <path>  prints a value and its type, or every field of a key",
                              "config.list [prefix]  lists the families, or the keys of the family the prefix names",
                              "repaint  re-lays out and repaints the editor",
                              "skin.load <name>  loads a skin from the skins folder; Default resets to the defaults",
                              "skin.save <name>  saves every changed value as a skin",
                              "skin.reload  loads the active skin again",
                              "log.save [name]  writes this log to the logs folder",
                              "manual.reload  re-reads the manual from the source folder",
                              "help  prints this list" })
        log(LogLevel::Info, text);
}

void CommandInterpreter::storeActiveSkin(const juce::String& name)
{
    SkinManager::getInstance().setActiveSkinName(name);
    UserSettingsManager::getInstance().setActiveSkin(name);

    if (context.persistSettings)
        context.persistSettings();
}

void CommandInterpreter::log(LogLevel level, const juce::String& text) const
{
    if (context.log != nullptr)
        context.log->add(level, text);
}

juce::File CommandInterpreter::resolveName(const juce::File& folder, const juce::String& name,
                                           const juce::String& extension)
{
    if (name.containsAnyOf("/\\") || name.contains(".."))
        return {};

    const auto file = folder.getChildFile(name);
    return file.getFileExtension().isEmpty() ? folder.getChildFile(name + extension) : file;
}
