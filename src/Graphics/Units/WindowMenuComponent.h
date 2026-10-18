/*
  ==============================================================================

    WindowMenuComponent.h
    Created: 18 Oct 2026 10:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"
#include "Graphics/Configs/ConfigKeys.h"

#include <functional>
#include <memory>
#include <vector>

//==============================================================================
/** A menu button opening a one-level list of window actions, for a floating window's title bar or a detached window's strip. Message thread. */
class WindowMenuComponent final : public BaseComponent
{
public:
    /** Builds the button from `buttonKey` and the list from `menuKey`; the list starts empty. */
    WindowMenuComponent(ConfigKeys::ButtonIconType buttonKey, ConfigKeys::MenuDropdownType menuKey);

    /** Hides the list if it is open. */
    ~WindowMenuComponent() override;

    /** Replaces the entries; `chosen` gets the picked leaf's id after the list has hidden, so it may destroy this component. */
    void setEntries(std::vector<MenuNode> entries, std::function<void(const juce::String& id)> chosen);

    void resized() override;

private:
    /** Opens the list under the button, or hides it when open; onDismiss hides it. */
    void toggleMenu();

    std::unique_ptr<ButtonIconComponent> button;
    std::unique_ptr<MenuListComponent> menu;
    std::vector<MenuNode> entries;
    std::function<void(const juce::String&)> chosen;
};
