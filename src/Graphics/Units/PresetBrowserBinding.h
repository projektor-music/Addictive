/*
  ==============================================================================

    PresetBrowserBinding.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Presets/PresetController.h"
#include "Graphics/Components/Interactive/MenuNode.h"

#include <memory>

class DomainStateWatcher;
class PresetBrowserComponent;

//==============================================================================
/** Wires one PresetBrowserComponent to one PresetController; the browser and watcher must outlive it. */
class PresetBrowserBinding
{
public:
    /** Sets every browser callback, fills the list and name, and polls the name on `watcher`'s shared timer. */
    PresetBrowserBinding(PresetBrowserComponent& browser, std::unique_ptr<PresetController> controller,
                         DomainStateWatcher& watcher);

    /** Unwatches and clears every browser callback it set. */
    ~PresetBrowserBinding();

    /** A menu tree from PresetLibrary::list() order: one folder node per sub-folder, one leaf per file. */
    [[nodiscard]] static std::vector<MenuNode> buildNodes(const juce::StringArray& relativePaths);

private:
    /** Rescans the library into the browser's list. */
    void refreshList();

    /** Pushes the current name and modified state, only when either changed since the last push. */
    void refreshName(bool force);

    PresetBrowserComponent& browser;
    std::unique_ptr<PresetController> controller;
    DomainStateWatcher& watcher;

    juce::String shownName;
    bool shownModified = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetBrowserBinding)
};
