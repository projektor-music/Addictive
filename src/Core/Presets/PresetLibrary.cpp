/*
  ==============================================================================

    PresetLibrary.cpp

  ==============================================================================
*/

#include "PresetLibrary.h"

#include "Core/Serialization/PresetSerializer.h"

//==============================================================================

namespace
{
    /** Appends every preset file under `directory` to `out`, sub-folders first, relative to `base`. */
    void collect(const juce::File& directory, const juce::File& base, juce::StringArray& out)
    {
        juce::StringArray folders, files;

        for (const auto& child : directory.findChildFiles(juce::File::findDirectories, false))
            folders.add(child.getFileName());

        for (const auto& child : directory.findChildFiles(juce::File::findFiles, false,
                                                          "*" + PresetLibrary::extension))
            files.add(child.getFileName());

        folders.sort(true);
        files.sort(true);

        for (const auto& name : folders)
            collect(directory.getChildFile(name), base, out);

        for (const auto& name : files)
            out.add(directory.getChildFile(name).getRelativePathFrom(base).replaceCharacter('\\', '/'));
    }
}

//==============================================================================

juce::File PresetLibrary::userRoot()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Addictive/Presets");
}

PresetLibrary::PresetLibrary(juce::File root, const juce::String& folderPath)
    : folder(root.getChildFile(folderPath))
{
}

juce::File PresetLibrary::getFolder() const
{
    return folder;
}

juce::StringArray PresetLibrary::list() const
{
    juce::StringArray paths;

    if (folder.isDirectory())
        collect(folder, folder, paths);

    return paths;
}

juce::File PresetLibrary::fileFor(const juce::String& relativePath) const
{
    return folder.getChildFile(relativePath);
}

juce::String PresetLibrary::relativePathOf(const juce::File& file) const
{
    return file.getRelativePathFrom(folder).replaceCharacter('\\', '/');
}

juce::String PresetLibrary::displayNameOf(const juce::String& relativePath)
{
    return relativePath.fromLastOccurrenceOf("/", false, false).upToLastOccurrenceOf(extension, false, true);
}

juce::String PresetLibrary::uniquePath(const juce::String& subFolder, const juce::String& name) const
{
    auto legal = juce::File::createLegalFileName(name.trim()).trim();

    if (legal.isEmpty())
        legal = "Untitled";

    const auto prefix = subFolder.isEmpty() ? juce::String() : subFolder + "/";
    auto candidate = prefix + legal + extension;

    for (int number = 2; fileFor(candidate).exists(); ++number)
        candidate = prefix + legal + " " + juce::String(number) + extension;

    return candidate;
}

juce::String PresetLibrary::folderOf(const juce::String& relativePath)
{
    return relativePath.containsChar('/') ? relativePath.upToLastOccurrenceOf("/", false, false) : juce::String();
}

juce::String PresetLibrary::step(const juce::String& current, const int direction) const
{
    const auto paths = list();

    if (paths.isEmpty())
        return {};

    const auto index = paths.indexOf(current);

    if (index < 0)
        return direction > 0 ? paths[0] : paths[paths.size() - 1];

    return paths[(index + direction % paths.size() + paths.size()) % paths.size()];
}

bool PresetLibrary::write(const juce::String& relativePath, const juce::ValueTree& state) const
{
    const auto file = fileFor(relativePath);

    if (! file.getParentDirectory().createDirectory())
        return false;

    const auto block = PresetSerializer::savePacked(state);
    return block.getSize() > 0 && file.replaceWithData(block.getData(), block.getSize());
}

juce::ValueTree PresetLibrary::read(const juce::String& relativePath) const
{
    juce::MemoryBlock block;

    if (! fileFor(relativePath).loadFileAsData(block))
        return {};

    return PresetSerializer::parsePacked(block.getData(), (int) block.getSize());
}

juce::String PresetLibrary::rename(const juce::String& relativePath, const juce::String& newName) const
{
    const auto source = fileFor(relativePath);

    if (! source.existsAsFile())
        return {};

    const auto destination = uniquePath(folderOf(relativePath), newName);
    return source.moveFileTo(fileFor(destination)) ? destination : juce::String();
}

bool PresetLibrary::remove(const juce::String& relativePath) const
{
    const auto file = fileFor(relativePath);
    return file.existsAsFile() && file.moveToTrash();
}

void PresetLibrary::reveal(const juce::String& relativePath) const
{
    const auto file = fileFor(relativePath);

    if (relativePath.isNotEmpty() && file.existsAsFile())
    {
        file.revealToUser();
        return;
    }

    folder.createDirectory();
    folder.revealToUser();
}
