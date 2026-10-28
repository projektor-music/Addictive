/*
  ==============================================================================

    PresetController.cpp

  ==============================================================================
*/

#include "PresetController.h"

#include "Core/Logging/LogHistory.h"
#include "Core/Presets/PresetFormat.h"
#include "Core/Presets/PresetTarget.h"

//==============================================================================

PresetController::PresetController(PresetTarget& targetToUse, PresetLibrary libraryToUse,
                                   PresetSession& sessionToUse, juce::String sessionKeyToUse)
    : target(targetToUse), library(std::move(libraryToUse)), session(sessionToUse),
      sessionKey(std::move(sessionKeyToUse))
{
}

const PresetLibrary& PresetController::getLibrary() const noexcept
{
    return library;
}

PresetSession::Entry PresetController::getCurrent() const
{
    return session.get(sessionKey);
}

bool PresetController::isModified()
{
    // A file entry's clean values are unknown without rereading the file, so its snapshot stays empty.
    if (! session.hasSnapshot(sessionKey))
    {
        std::vector<float> clean;

        if (getCurrent().relativePath.isEmpty())
            target.readDefaultValues(clean);

        session.setSnapshot(sessionKey, std::move(clean));
    }

    target.readOwnedValues(scratch);
    return ! session.matchesSnapshot(sessionKey, scratch);
}

bool PresetController::load(const juce::String& relativePath)
{
    const auto state = library.read(relativePath);

    if (const auto verdict = PresetFormat::check(state, target.getComponentId());
        verdict != PresetFormat::Verdict::Loadable)
    {
        LogHistory::broadcast(LogLevel::Warning, PresetFormat::describe(verdict));
        return false;
    }

    // Apply before markClean(): a global file restores every other browser's entry, and only this one is then overwritten.
    target.apply(state);
    markClean({ relativePath, PresetLibrary::displayNameOf(relativePath) });
    return true;
}

void PresetController::loadInit()
{
    target.resetToDefault();
    markClean({});

    LogHistory::broadcast(LogLevel::Info, "Init preset loaded");
}

bool PresetController::step(const int direction)
{
    const auto next = library.step(getCurrent().relativePath, direction);
    return next.isNotEmpty() && load(next);
}

bool PresetController::save()
{
    const auto current = getCurrent();

    if (current.relativePath.isEmpty())
        return false;

    if (! library.write(current.relativePath, target.capture()))
    {
        LogHistory::broadcast(LogLevel::Error, "Preset could not be saved to " + current.relativePath);
        return false;
    }

    markClean(current);
    return true;
}

bool PresetController::saveAs(const juce::String& name)
{
    const auto path = library.uniquePath(PresetLibrary::folderOf(getCurrent().relativePath), name);

    if (! library.write(path, target.capture()))
    {
        LogHistory::broadcast(LogLevel::Error, "Preset could not be saved to " + path);
        return false;
    }

    markClean({ path, PresetLibrary::displayNameOf(path) });
    return true;
}

bool PresetController::rename(const juce::String& newName)
{
    const auto current = getCurrent();

    if (current.relativePath.isEmpty())
        return false;

    const auto wasModified = isModified();
    const auto newPath = library.rename(current.relativePath, newName);

    if (newPath.isEmpty())
    {
        LogHistory::broadcast(LogLevel::Error, "Preset could not be renamed: " + current.relativePath);
        return false;
    }

    if (! wasModified)
    {
        markClean({ newPath, PresetLibrary::displayNameOf(newPath) });
        return true;
    }

    // set() drops the snapshot and the session offers no way to keep it, so an empty one holds the
    // browser modified until the next save or load.
    session.set(sessionKey, { newPath, PresetLibrary::displayNameOf(newPath) });
    session.setSnapshot(sessionKey, {});
    return true;
}

bool PresetController::remove()
{
    const auto current = getCurrent();

    if (current.relativePath.isEmpty())
        return false;

    if (! library.remove(current.relativePath))
    {
        LogHistory::broadcast(LogLevel::Error, "Preset could not be deleted: " + current.relativePath);
        return false;
    }

    markClean({ {}, "Untitled" });
    return true;
}

void PresetController::reveal() const
{
    library.reveal(getCurrent().relativePath);
}

void PresetController::markClean(PresetSession::Entry entry)
{
    session.set(sessionKey, std::move(entry));
    target.readOwnedValues(scratch);
    session.setSnapshot(sessionKey, scratch);
}
