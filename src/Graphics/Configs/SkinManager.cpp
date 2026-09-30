/*
  ==============================================================================

    SkinManager.cpp
    Created: 30 Sep 2026 10:38:38pm
    Author:  Projektor

  ==============================================================================
*/

#include "SkinManager.h"

#include "Core/FileHandling/JsonFileLoader.h"
#include "Core/Logging/LogHistory.h"
#include "Graphics/Configs/ConfigRegistry.h"

//==============================================================================

namespace
{
    /** The child object of `parent` named `name`, created empty when it does not exist yet. */
    juce::DynamicObject& childObject(juce::DynamicObject& parent, const juce::String& name)
    {
        if (auto* existing = parent.getProperty(name).getDynamicObject())
            return *existing;

        auto* created = new juce::DynamicObject();
        parent.setProperty(name, juce::var(created));
        return *created;
    }

    /** The current value at `text`, or std::nullopt when the path no longer names anything. */
    std::optional<juce::String> currentValue(const juce::String& text)
    {
        auto& registry = ConfigRegistry::getInstance();
        const auto path = registry.parsePath(text).path;
        return path.has_value() ? registry.get(*path) : std::nullopt;
    }
}

//==============================================================================

SkinManager& SkinManager::getInstance()
{
    static SkinManager instance;
    return instance;
}

void SkinManager::initialiseOnce(const juce::File& skinsFolder, const juce::String& activeName)
{
    if (initialised)
        return;

    initialised = true;

    applyJson(juce::JSON::parse(juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize)));
    captureDefaults();
    activeSkinName.clear();

    if (activeName.isEmpty())
        return;

    const auto file = skinsFolder.getChildFile(activeName + ".json");
    const auto result = load(file);

    if (! result.readable)
    {
        LogHistory::broadcast(LogLevel::Warning, "Skin '" + activeName + "' could not be read from "
                                                 + file.getFullPathName() + "; using the defaults");
        return;
    }

    for (const auto& line : result.rejected)
        LogHistory::broadcast(LogLevel::Warning, "Skin '" + activeName + "': " + line);
}

void SkinManager::captureDefaults()
{
    defaults.clear();

    for (const auto& path : ConfigRegistry::getInstance().getAllPaths())
        if (const auto value = currentValue(path))
            defaults[path] = *value;
}

void SkinManager::resetToDefaults()
{
    auto& registry = ConfigRegistry::getInstance();

    for (const auto& [text, value] : defaults)
    {
        const auto path = registry.parsePath(text).path;

        if (path.has_value() && registry.get(*path) != value)
            registry.set(*path, value);
    }
}

SkinManager::LoadResult SkinManager::load(const juce::File& file)
{
    const auto data = JsonFileLoader::loadObject(file);

    if (! data.has_value())
        return {};

    resetToDefaults();
    auto result = applyJson(*data);
    activeSkinName = file.getFileNameWithoutExtension();
    return result;
}

SkinManager::LoadResult SkinManager::applyJson(const juce::var& skin)
{
    LoadResult result;

    if (! skin.isObject())
        return result;

    result.readable = true;
    const auto graphics = skin["Graphics"];

    if (auto* colours = graphics["Colours"].getDynamicObject())
        for (const auto& property : colours->getProperties())
        {
            const auto name = property.name.toString();
            applyEntry(result, "Colours." + name, "Color." + name, property.value);
        }

    auto* configs = graphics["Configs"].getDynamicObject();

    if (configs == nullptr)
        return result;

    for (const auto& family : configs->getProperties())
    {
        const auto familyLabel = "Configs." + family.name.toString();
        auto* keys = family.value.getDynamicObject();

        if (keys == nullptr)
        {
            result.rejected.add(familyLabel + ": not an object");
            continue;
        }

        for (const auto& key : keys->getProperties())
        {
            const auto keyLabel = familyLabel + "." + key.name.toString();
            auto* fields = key.value.getDynamicObject();

            if (fields == nullptr)
            {
                result.rejected.add(keyLabel + ": not an object");
                continue;
            }

            for (const auto& field : fields->getProperties())
            {
                const auto path = family.name.toString() + "." + key.name.toString() + "." + field.name.toString();
                applyEntry(result, keyLabel + "." + field.name.toString(), path, field.value);
            }
        }
    }

    return result;
}

bool SkinManager::save(const juce::File& file)
{
    file.getParentDirectory().createDirectory();

    if (! file.replaceWithText(juce::JSON::toString(buildDiff())))
        return false;

    activeSkinName = file.getFileNameWithoutExtension();
    return true;
}

juce::var SkinManager::buildDiff() const
{
    auto* root = new juce::DynamicObject();
    const juce::var skin(root);
    auto& graphics = childObject(*root, "Graphics");
    auto& registry = ConfigRegistry::getInstance();

    for (const auto& [text, value] : defaults)
    {
        const auto path = registry.parsePath(text).path;

        if (! path.has_value())
            continue;

        const auto current = registry.get(*path);

        if (! current.has_value() || *current == value)
            continue;

        if (path->field.isEmpty())
            childObject(graphics, "Colours").setProperty(path->key, *current);
        else
            childObject(childObject(childObject(graphics, "Configs"), path->family), path->key)
                .setProperty(path->field, *current);
    }

    return skin;
}

int SkinManager::countChangedValues() const
{
    int count = 0;

    for (const auto& [text, value] : defaults)
        if (currentValue(text) != value)
            ++count;

    return count;
}

void SkinManager::setActiveSkinName(const juce::String& name)
{
    activeSkinName = name;
}

juce::StringArray SkinManager::listSkinNames(const juce::File& skinsFolder)
{
    juce::StringArray names;

    for (const auto& file : skinsFolder.findChildFiles(juce::File::findFiles, false, "*.json"))
        names.add(file.getFileNameWithoutExtension());

    names.sort(true);
    return names;
}

void SkinManager::applyEntry(LoadResult& result, const juce::String& label, const juce::String& path,
                             const juce::var& value)
{
    auto& registry = ConfigRegistry::getInstance();
    const auto parsed = registry.parsePath(path);

    if (! parsed.path.has_value())
    {
        result.rejected.add(label + ": " + parsed.error);
        return;
    }

    const auto outcome = registry.set(*parsed.path, value.toString());

    if (outcome.ok)
        ++result.appliedCount;
    else
        result.rejected.add(label + ": " + outcome.error);
}
