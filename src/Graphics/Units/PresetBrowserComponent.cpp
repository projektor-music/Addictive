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
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

namespace
{
    // Phosphor (regular) private-use-area codepoints -- see res/Fonts/Icon.otf.
    constexpr juce::juce_wchar iconCaretLeft  = 0xE138;
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
    constexpr juce::juce_wchar iconList       = 0xE2F0;

    /** Builds `count` throwaway leaves, for seeing what a genuinely large folder does. */
    std::vector<MenuNode> makeStubBulkFolder(const juce::String& prefix, int count)
    {
        std::vector<MenuNode> leaves;
        leaves.reserve((size_t) count);

        for (int i = 1; i <= count; ++i)
            leaves.push_back({ prefix + " " + juce::String(i),
                               prefix.toLowerCase() + "/" + juce::String(i), {} });

        return leaves;
    }

    // The hamburger menu's entry ids. Ids rather than bare label matches, for the same reason the
    // waveform display uses them: adding an entry above one of these must not silently reassign what
    // it does.
    const juce::String initPresetId = "init-preset";
    const juce::String resetInterfaceSizeId = "reset-interface-size";
    const juce::String openConsoleId = "open-console";
    const juce::String openManualId = "open-manual";
    const juce::String manualLevelIdPrefix = "manual-level-";
    const juce::String toggleKeyboardNavigationId = "toggle-keyboard-navigation";

    /**
        Placeholder menu content, replacing an earlier hardcoded flat list of three names.

        THIS IS A STUB, and deliberately so. No preset browsing exists: nothing scans a directory,
        nothing loads a preset file at runtime, and these ids name nothing. It exists to give the
        nested menu real content to render, so folders and submenus can be seen and measured before
        a preset system is designed.

        When a real preset source arrives it should REPLACE this function outright rather than grow
        from it -- a filesystem scan produces its own tree, and nothing here is worth keeping. The
        ids are shaped like paths purely because that reads as plausible, not because anything
        resolves them.

        "Default" stays first so the trigger's initial text is unchanged from the flat list this
        replaced, which is what keeps the browser's screenshot baselines still.
    */
    std::vector<MenuNode> makeStubPresetMenu()
    {
        return {
            { "Default", "default", {} },
            // Deliberately larger than any window can show, so the menu's behaviour at scale is
            // visible in the plugin rather than only in a measurement.
            { "Many",  {}, makeStubBulkFolder("Many",  100) },
            { "Loads", {}, makeStubBulkFolder("Loads", 400) },
            { "Bass", {}, { { "Deep Sub",  "bass/deep-sub",  {} },
                            { "Reese",     "bass/reese",     {} } } },
            { "Lead", {}, { { "Supersaw",  "lead/supersaw",  {} },
                            { "Plucks", {}, { { "Short", "lead/plucks/short", {} },
                                              { "Long",  "lead/plucks/long",  {} } } } } },
            { "Init", "init", {} }
        };
    }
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

    presetDropdown = std::make_unique<MenuDropdownComponent>(config.getMenuDropdownKey(),
        makeStubPresetMenu(), "default");
    presetDropdown->setTitle("Preset");
    ManualAnchor::set(*presetDropdown, ManualAnchors::presetBrowserPreset);
    addAndMakeVisible(presetDropdown.get());
    presetDropdown->onSelect = [this](const juce::String& id) { if (onPresetSelected) onPresetSelected(id); };

    applyFixedSizeFromConfig();
}

void PresetBrowserComponent::rebuildMenu()
{
    std::vector<MenuNode> nodes { { "Init Preset", initPresetId, {} } };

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

    menu->setNodes(nodes, [this](const juce::String& id, bool)
    {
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
    });
}

void PresetBrowserComponent::setKeyboardNavigationChecked(const bool checked)
{
    keyboardNavigationChecked = checked;
    menu->setLeafChecked(toggleKeyboardNavigationId, checked);
}

void PresetBrowserComponent::setManualLevel(const ManualLevel level)
{
    manualLevel = level;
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
    if (menu->showFor(*menuButton, menuButton->getLocalBounds()) && Navigable::isKeyboardActivationInProgress())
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
    if (manualButton != nullptr)
        manualButton->setBounds(bounds.removeFromRight(side + manualButton->getTotalMarginWidth()));
    menuButton->setBounds(bounds.removeFromRight(side + menuButton->getTotalMarginWidth()));

    presetDropdown->setBounds(bounds);
}
