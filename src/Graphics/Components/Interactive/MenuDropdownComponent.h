/*
  ==============================================================================

    MenuDropdownComponent.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/MenuDropdownConfig.h"

#include "Graphics/Components/Interactive/MenuItemComponent.h"

//==============================================================================
/*
*/

class MenuDropdownComponent  : public juce::Component
{
public:
    // items is per-instance content (e.g. placeholder preset names); initialSelectedIndex
    // picks what's shown before the user opens the list (use 0 rather than -1 so the trigger
    // isn't blank on first paint).
    MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items,
                          int initialSelectedIndex = 0);
    ~MenuDropdownComponent() override;

    std::function<void(int index)> onSelect;

    void setItems(std::vector<juce::String> newItems);
    [[nodiscard]] int getSelectedIndex() const { return selectedIndex; }
    [[nodiscard]] juce::String getSelectedText() const;

    [[nodiscard]] bool isOpened() const { return opened; }
    void open();
    void close();

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void moved() override;   // keeps the open list positioned correctly if the trigger itself moves

private:
    // Holds the row components while the list is open. Owned for the whole lifetime of the
    // MenuDropdownComponent; only its *parentage* changes on open()/close() (added as a child of
    // getTopLevelComponent() while open, removed when closed) — see MenuDropdownComponent.cpp for
    // why this escapes clipping and why it's never left dangling.
    class ListHolder  : public juce::Component
    {
    public:
        explicit ListHolder(const MenuDropdownConfig& dropdownConfig);
        ~ListHolder() override;

        // Rebuilds row components to match items; rowClicked(i) fires when row i is clicked.
        void rebuildRows(const std::vector<juce::String>& items, const std::function<void(int)>& rowClicked);

        [[nodiscard]] int getPreferredHeight() const;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        const MenuDropdownConfig& dropdownConfig;
        const MenuItemConfig& itemConfig;
        std::vector<std::unique_ptr<MenuItemComponent>> rows;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ListHolder)
    };

    // Detects clicks outside the trigger/list to close the dropdown. A separate MouseListener
    // (not MenuDropdownComponent itself) because Component already IS-A MouseListener, so
    // registering `this` globally would make Component::mouseDown fire for every click anywhere,
    // colliding with its use for the trigger's own local click handling.
    class OutsideClickWatcher  : private juce::MouseListener
    {
    public:
        explicit OutsideClickWatcher(MenuDropdownComponent& owner);
        ~OutsideClickWatcher() override;   // calls stop()

        void start();   // Desktop::getInstance().addGlobalMouseListener(this)
        void stop();    // Desktop::getInstance().removeGlobalMouseListener(this)

    private:
        void mouseDown(const juce::MouseEvent& event) override;

        MenuDropdownComponent& owner;
        bool listening = false;

        JUCE_DECLARE_NON_COPYABLE (OutsideClickWatcher)
    };

    const MenuDropdownConfig& config;
    std::vector<juce::String> items;
    int selectedIndex;
    bool opened = false;

    bool hovering = false;
    bool pressed = false;

    enum class State { Base, Hover, Select };
    [[nodiscard]] State currentState() const { return pressed ? State::Select : (hovering ? State::Hover : State::Base); }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

    std::unique_ptr<ListHolder> list;
    OutsideClickWatcher outsideClickWatcher;

    void toggle();
    void selectItem(int index);
    void updateListBounds();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuDropdownComponent)
};
