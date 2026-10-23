/*
  ==============================================================================

    PresetBrowserBinding.cpp

  ==============================================================================
*/

#include "PresetBrowserBinding.h"

#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Units/PresetBrowserComponent.h"

//==============================================================================

PresetBrowserBinding::PresetBrowserBinding(PresetBrowserComponent& browserToBind,
                                           std::unique_ptr<PresetController> controllerToUse,
                                           DomainStateWatcher& watcherToUse)
    : browser(browserToBind), controller(std::move(controllerToUse)), watcher(watcherToUse)
{
    browser.onPresetSelected = [this](const juce::String& id)
    {
        if (id.isNotEmpty())
            controller->load(id);

        refreshName(true);
    };

    browser.onBack = [this] { controller->step(-1); refreshName(true); };
    browser.onForward = [this] { controller->step(1); refreshName(true); };
    browser.onInitPreset = [this] { controller->loadInit(); refreshName(true); };

    const auto beginSaveAs = [this]
    {
        browser.beginNameEntry(controller->getCurrent().displayName, [this](const juce::String& name)
        {
            controller->saveAs(name);
            refreshName(true);
        });
    };

    browser.onSaveAs = beginSaveAs;

    browser.onSave = [this, beginSaveAs]
    {
        if (! controller->save())
            beginSaveAs();

        refreshName(true);
    };

    browser.onRename = [this]
    {
        if (controller->getCurrent().relativePath.isNotEmpty())
            browser.beginNameEntry(controller->getCurrent().displayName, [this](const juce::String& name)
            {
                controller->rename(name);
                refreshName(true);
            });
    };

    browser.onDelete = [this] { controller->remove(); refreshName(true); };
    browser.onShowInFolder = [this] { controller->reveal(); refreshName(true); };
    browser.onListOpening = [this] { refreshList(); };

    refreshList();
    refreshName(true);

    watcher.watchTick(this, 6, [this] { refreshName(false); });
}

PresetBrowserBinding::~PresetBrowserBinding()
{
    watcher.unwatchAll(this);

    browser.onPresetSelected = nullptr;
    browser.onBack = nullptr;
    browser.onForward = nullptr;
    browser.onInitPreset = nullptr;
    browser.onSave = nullptr;
    browser.onSaveAs = nullptr;
    browser.onRename = nullptr;
    browser.onDelete = nullptr;
    browser.onShowInFolder = nullptr;
    browser.onListOpening = nullptr;
}

std::vector<MenuNode> PresetBrowserBinding::buildNodes(const juce::StringArray& relativePaths)
{
    if (relativePaths.isEmpty())
        return { { "No Presets Yet", {}, {} } };

    std::vector<MenuNode> roots;

    for (const auto& path : relativePaths)
    {
        auto* level = &roots;
        const auto folders = juce::StringArray::fromTokens(PresetLibrary::folderOf(path), "/", {});

        for (const auto& folder : folders)
        {
            if (folder.isEmpty())
                continue;

            // list() emits a folder's files contiguously, so its node is always the last one at this level.
            if (level->empty() || ! level->back().id.isEmpty() || level->back().label != folder)
                level->push_back({ folder, {}, {} });

            level = &level->back().children;
        }

        level->push_back({ PresetLibrary::displayNameOf(path), path, {} });
    }

    return roots;
}

void PresetBrowserBinding::refreshList()
{
    browser.setPresetNodes(buildNodes(controller->getLibrary().list()));
}

void PresetBrowserBinding::refreshName(const bool force)
{
    if (browser.isEditingName())
        return;

    const auto current = controller->getCurrent();
    const auto modified = controller->isModified();

    if (! force && current.displayName == shownName && modified == shownModified)
        return;

    browser.setCurrentPreset(current.relativePath, current.displayName, modified);
    shownName = current.displayName;
    shownModified = modified;
}
