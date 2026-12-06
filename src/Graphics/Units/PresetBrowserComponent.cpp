/*
  ==============================================================================

    PresetBrowserComponent.cpp
    Created: 30 Jun 2026 7:41:37pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PresetBrowserComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/NavigationHost.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

namespace
{
    // Phosphor (regular) private-use-area codepoints -- see res/Fonts/Icon.otf.
    constexpr juce::juce_wchar iconCaretLeft  = 0xE138;
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
    constexpr juce::juce_wchar iconList       = 0xE2F0;

    // The hamburger menu's entry ids. Ids rather than bare label matches, for the same reason the
    // waveform display uses them: adding an entry above one of these must not silently reassign what
    // it does.
    const juce::String initPresetId = "init-preset";
    const juce::String resetInterfaceSizeId = "reset-interface-size";
    const juce::String openConsoleId = "open-console";
    const juce::String openManualId = "open-manual";
    const juce::String manualLevelIdPrefix = "manual-level-";
    const juce::String toggleKeyboardNavigationId = "toggle-keyboard-navigation";
    const juce::String saveId = "save";
    const juce::String saveAsId = "save-as";
    const juce::String renameId = "rename";
    const juce::String deleteId = "delete";
    const juce::String showInFolderId = "show-in-folder";
    const juce::String windowActionId = "window-action";
}

//==============================================================================

PresetBrowserComponent::PresetBrowserComponent(ConfigKeys::PresetType type)
    : config(ConfigFactory::getInstance().getPresetBrowserConfig(type))
{
    ManualAnchor::set(*this, ManualAnchors::presetBrowser);

    backButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconCaretLeft));
    backButton->setTitle("Previous Preset");
    ManualAnchor::set(*backButton, ManualAnchors::presetBrowserPrevious);
    addAndMakeVisible(backButton.get());
    backButton->onClick = [this]() { if (onBack) onBack(); };

    forwardButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconCaretRight));
    forwardButton->setTitle("Next Preset");
    ManualAnchor::set(*forwardButton, ManualAnchors::presetBrowserNext);
    addAndMakeVisible(forwardButton.get());
    forwardButton->onClick = [this]() { if (onForward) onForward(); };

    menuButton = std::make_unique<ButtonIconComponent>(config.getButtonIconKey(), juce::String::charToString(iconList));
    menuButton->setTitle("Menu");
    ManualAnchor::set(*menuButton, ManualAnchors::presetBrowserMenu);
    addAndMakeVisible(menuButton.get());
    menuButton->onClick = [this]()
    {
        toggleMenu();

        // After the menu, so an owner listening on this sees the state the click produced.
        if (onMenu)
            onMenu();
    };

    if (const auto manualKey = config.getManualButtonKey())
    {
        // Phosphor's "question" glyph.
        manualButton = std::make_unique<ButtonIconComponent>(*manualKey, juce::String::charToString((juce::juce_wchar) 0xE3E8));
        manualButton->setTitle("Manual");
        ManualAnchor::set(*manualButton, ManualAnchors::presetBrowserManual);

        // Opening or arming the manual changes the view, not the sound, so manual mode leaves it working.
        ManualAnchor::markChrome(*manualButton);
        addAndMakeVisible(manualButton.get());
        manualButton->onClick = [this] { if (onManualButtonClicked) onManualButtonClicked(); };
    }

    // Styled from the same config as the preset dropdown's own list. That is rule 7's co-location
    // case rather than laziness: the two lists are permanently part of one strip, and a skin edit
    // that restyled one and not the other would look like a bug.
    menu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuDropdownKey()));

    // The list reports the outside click and the owner decides what to do with it, so a list whose
    // owner assigns nothing here stays open until a row is chosen.
    menu->onDismiss = [this] { menu->hide(); };

    presetDropdown = std::make_unique<MenuDropdownComponent>(config.getMenuDropdownKey(), std::vector<MenuNode>{});
    presetDropdown->setTitle("Preset");
    presetDropdown->setTriggerText("Init");
    ManualAnchor::set(*presetDropdown, ManualAnchors::presetBrowserPreset);
    addAndMakeVisible(presetDropdown.get());
    presetDropdown->onSelect = [this](const juce::String& id) { if (onPresetSelected) onPresetSelected(id); };
    presetDropdown->onBeforeOpen = [this] { if (onListOpening) onListOpening(); };

    nameEntry = std::make_unique<TextEntryComponent>(ConfigKeys::TextEntry);
    nameEntry->setTitle("Preset Name");
    ManualAnchor::set(*nameEntry, ManualAnchors::presetBrowserName);
    addChildComponent(nameEntry.get());

    nameEntry->onReturnKey = [this]
    {
        const auto text = nameEntry->getText().trim();
        auto commit = std::move(nameCommit);
        endNameEntry();

        if (text.isNotEmpty() && commit)
            commit(text);
    };
    nameEntry->onEscapeKey = [this] { endNameEntry(); };
    nameEntry->onFocusLost = [this] { endNameEntry(); };

    applyFixedSizeFromConfig();
}

void PresetBrowserComponent::rebuildMenu()
{
    std::vector<MenuNode> nodes { { "Init Preset", initPresetId, {} } };

    if (onSave)
        nodes.push_back({ "Save", saveId, {} });

    if (onSaveAs)
        nodes.push_back({ "Save As", saveAsId, {} });

    if (onRename)
        nodes.push_back({ "Rename", renameId, {} });

    if (onDelete)
        nodes.push_back({ "Delete", deleteId, {} });

    if (onShowInFolder)
        nodes.push_back({ "Show in Folder", showInFolderId, {} });

    if (extraFolderBuilder)
    {
        extraFolder = extraFolderBuilder();
        nodes.push_back(extraFolder);
    }

    // Only the browser whose owner wired it, which today is the interface's own bar and neither
    // component header. Nothing branches on which browser this is -- the wiring IS the answer.
    if (onResetInterfaceSize)
        nodes.push_back({ "Reset Interface Size", resetInterfaceSizeId, {} });

    if (onOpenConsole)
        nodes.push_back({ "Console", openConsoleId, {} });

    if (onKeyboardNavigationToggled)
    {
        MenuNode toggle { "Keyboard Navigation", toggleKeyboardNavigationId, {} };

        // Stays open, so the tick it just changed is seen.
        toggle.keepOpenOnSelect = true;
        toggle.checked = keyboardNavigationChecked;
        nodes.push_back(toggle);
    }

    if (onOpenManual)
        nodes.push_back({ "Manual", openManualId, {} });

    if (onManualLevelChosen)
    {
        MenuNode folder { "Manual Level", {}, {} };
        for (int index = 0; index < manualLevelCount; ++index)
        {
            const auto level = manualLevelFromIndex(index);
            MenuNode leaf { manualLevelName(level), manualLevelIdPrefix + juce::String(index), {} };
            leaf.checked = level == manualLevel;
            folder.children.push_back(leaf);
        }
        nodes.push_back(folder);
    }

    if (windowAction)
    {
        nodes.push_back({ windowActionLabel, windowActionId, {} });
        nodes.back().enabled = windowActionEnabled;
    }

    menu->setNodes(nodes, [this](const juce::String& id, const bool keepOpen)
    {
        if (onExtraChosen && findLeafById(extraFolder.children, id) != nullptr)
        {
            if (! keepOpen)
                menu->hide();

            onExtraChosen(id);
            return;
        }

        if (id == toggleKeyboardNavigationId)
        {
            keyboardNavigationChecked = ! keyboardNavigationChecked;
            menu->setLeafChecked(id, keyboardNavigationChecked);

            if (onKeyboardNavigationToggled)
                onKeyboardNavigationToggled(keyboardNavigationChecked);

            return;
        }

        // Closed before the callback rather than after: a handler resets the whole plugin, and a
        // menu left open over a UI that has just been rebuilt underneath it reads as a hang.
        menu->hide();

        if (id == initPresetId && onInitPreset)
            onInitPreset();
        else if (id == saveId && onSave)
            onSave();
        else if (id == saveAsId && onSaveAs)
            onSaveAs();
        else if (id == renameId && onRename)
            onRename();
        else if (id == deleteId && onDelete)
            beginDeleteConfirm();
        else if (id == showInFolderId && onShowInFolder)
            onShowInFolder();
        else if (id == resetInterfaceSizeId && onResetInterfaceSize)
            onResetInterfaceSize();
        else if (id == openConsoleId && onOpenConsole)
            onOpenConsole();
        else if (id == openManualId && onOpenManual)
            onOpenManual();
        else if (id.startsWith(manualLevelIdPrefix))
        {
            manualLevel = manualLevelFromIndex(id.fromFirstOccurrenceOf(manualLevelIdPrefix, false, false).getIntValue());

            if (onManualLevelChosen)
                onManualLevelChosen(manualLevel);
        }
        else if (id == windowActionId && windowAction)
        {
            // A copy, since the action may destroy the window hosting this browser.
            const auto action = windowAction;
            action();
        }
    });
}

void PresetBrowserComponent::setExtraFolder(std::function<MenuNode()> builder, std::function<void(const juce::String& id)> onChosen)
{
    extraFolderBuilder = std::move(builder);
    onExtraChosen = std::move(onChosen);
}

void PresetBrowserComponent::setKeyboardNavigationChecked(const bool checked)
{
    keyboardNavigationChecked = checked;
    menu->setLeafChecked(toggleKeyboardNavigationId, checked);
}

void PresetBrowserComponent::setPresetNodes(std::vector<MenuNode> nodes)
{
    presetDropdown->setNodes(std::move(nodes));
}

void PresetBrowserComponent::setCurrentPreset(const juce::String& id, const juce::String& displayName,
                                              const bool modified)
{
    presetDropdown->setSelectedId(id);
    presetDropdown->setTriggerText(modified ? displayName + "*" : displayName);
    currentDisplayName = displayName;
}

ConfirmPopupComponent* PresetBrowserComponent::getDeleteConfirm() const noexcept
{
    return deleteConfirm != nullptr && deleteConfirm->isOpen() ? deleteConfirm.get() : nullptr;
}

void PresetBrowserComponent::beginDeleteConfirm()
{
    deleteConfirm = std::make_unique<ConfirmPopupComponent>(
        ConfigKeys::ConfirmPopup, "Delete \"" + currentDisplayName + "\"?", "Delete");

    deleteConfirm->onConfirm = [this]
    {
        endDeleteConfirm();

        if (onDelete)
            onDelete();
    };
    deleteConfirm->onCancel = [this] { endDeleteConfirm(); };

    if (! deleteConfirm->showOver(*this))
        deleteConfirm.reset();
}

void PresetBrowserComponent::endDeleteConfirm()
{
    if (auto* host = NavigationHost::findFor(*this); host != nullptr && host->isKeyboardNavigationEnabled())
        menuButton->grabKeyboardFocus();
}

void PresetBrowserComponent::beginNameEntry(const juce::String& initialText,
                                            std::function<void(const juce::String&)> onCommit)
{
    nameCommit = std::move(onCommit);
    nameEntry->setText(initialText, false);
    presetDropdown->setVisible(false);
    nameEntry->setVisible(true);
    nameEntry->selectAll();
}

bool PresetBrowserComponent::isEditingName() const noexcept
{
    return nameEntry->isVisible();
}

void PresetBrowserComponent::endNameEntry()
{
    // Hiding hands focus back, which fires onFocusLost and lands here a second time.
    if (! nameEntry->isVisible())
        return;

    nameCommit = nullptr;
    nameEntry->setVisible(false);
    presetDropdown->setVisible(true);
}

void PresetBrowserComponent::setManualLevel(const ManualLevel level)
{
    manualLevel = level;
}

void PresetBrowserComponent::setWindowAction(const juce::String& label, std::function<void()> action)
{
    windowActionLabel = label;
    windowAction = std::move(action);
}

void PresetBrowserComponent::toggleMenu()
{
    if (menu->isShowing())
    {
        menu->hide();
        return;
    }

    // Before every open, not once at construction: an owner wires its callbacks after building this,
    // so the entry set is only knowable here.
    rebuildMenu();

    // Anchored on the BUTTON rather than on the strip, so the list opens beneath the thing that was
    // clicked. showFor() handles reparenting, positioning and outside-click dismissal, and refuses
    // outright when the anchor has no parent -- the state during construction and in the headless
    // screenshot harness, where nothing clicks this anyway.
    if (menu->showBelow(*menuButton, menuButton->getLocalBounds()) && Navigable::isKeyboardActivationInProgress())
        menu->beginKeyboardNavigation();
}

void PresetBrowserComponent::paint (juce::Graphics& g)
{
    // One fill across the whole strip. Before this, the browser painted nothing at all and what
    // read as its background was each child filling its own bounds -- so the gaps resized() leaves
    // between the buttons and the dropdown showed the host straight through.
    //
    // fillRect(getBorderBounds()) rather than fillAll(): this component carries a margin, and
    // fillAll() would flood that band too.
    // Resolved the long way rather than through resolveColor(): that helper lives on
    // BaseInteractiveComponent, and this is a plain BaseComponent with no hover or press state to
    // resolve against -- the base color is the only one this strip ever draws.
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    g.setColour(ColorManager::getInstance().get(background.getBase()));
    g.fillRect(getBorderBounds());
}

void PresetBrowserComponent::resized()
{
    // Buttons are square, taking their side length from the bar's height, and are carved off the
    // ends first. The dropdown then takes whatever is left, so it absorbs the whole remainder
    // rather than having a width of its own.
    //
    // There is no spacing arithmetic here any more: every child carries its own margin and paints
    // inside it, so the slots handed out below are simply laid end to end and the gaps fall out of
    // the margins meeting. A slot is the square side length plus that child's own margin, because a
    // margin sits inside the child's bounds -- handing it exactly `side` would render `side` minus
    // the margin and shrink the button instead of spacing it.
    // getContentBounds(), not getLocalBounds(): this component's own margin is what keeps it clear of
    // the header strip hosting it. The host hands over a slot of its full height and the browser
    // declines to fill it, rather than the host shrinking the slot on the browser's behalf.
    auto bounds = getContentBounds();
    const int side = bounds.getHeight();

    backButton->setBounds(bounds.removeFromLeft(side + backButton->getTotalMarginWidth()));
    forwardButton->setBounds(bounds.removeFromLeft(side + forwardButton->getTotalMarginWidth()));
    menuButton->setBounds(bounds.removeFromRight(side + menuButton->getTotalMarginWidth()));
    if (manualButton != nullptr)
        manualButton->setBounds(bounds.removeFromRight(side + manualButton->getTotalMarginWidth()));

    presetDropdown->setBounds(bounds);
    nameEntry->setBounds(bounds);
}
