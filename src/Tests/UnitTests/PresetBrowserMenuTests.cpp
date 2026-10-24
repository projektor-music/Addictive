/*
  ==============================================================================

    PresetBrowserMenuTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Units/ConfirmPopupComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"

//==============================================================================
/**
    The hamburger menu's entry set, which follows what the owner has wired rather than which browser
    this is.

    That rule is the whole reason the menu is rebuilt on every open instead of once in the
    constructor, and it is invisible in the code: a menu built at construction would look identical
    and would simply never see a callback assigned afterwards -- which is every callback, since an
    owner wires them after building the browser.

    Deliberately not covered: what the entries DO. The browser reports a choice and knows nothing
    about resetting anything, so that half belongs to InitPresetTests and to the editor. The delete
    confirmation's routing is covered; what Delete does to files is not.
*/
class PresetBrowserMenuTests  : public juce::UnitTest
{
public:
    PresetBrowserMenuTests() : juce::UnitTest("PresetBrowserMenu", "Graphics") {}

    void runTest() override
    {
        beginTest("the interface-size entry appears only when wired");
        {
            Fixture unwired;
            unwired.openMenu();

            expectEquals(rowCount(unwired.parent), 1,
                         "an unwired browser offered an entry nothing would answer");

            Fixture wired;
            wired.browser.onResetInterfaceSize = [] {};
            wired.openMenu();

            expectEquals(rowCount(wired.parent), 2, "the wired entry was not drawn");
        }

        beginTest("file actions appear only when wired, Delete as one row");
        {
            Fixture fixture;
            fixture.browser.onSave = [] {};
            fixture.browser.onDelete = [] {};
            fixture.openMenu();

            expectEquals(rowCount(fixture.parent), 3, "expected Init, Save and Delete");
        }

        beginTest("Delete opens a confirmation instead of deleting");
        {
            Fixture fixture;
            int deleted = 0;
            fixture.browser.onDelete = [&deleted] { ++deleted; };

            fixture.openMenu();
            chooseRow(fixture.parent, 1);

            expect(findMenu(fixture.parent) == nullptr, "the menu stayed open over the confirmation");
            expect(fixture.browser.getDeleteConfirm() != nullptr, "Delete raised no confirmation");
            expectEquals(deleted, 0, "Delete deleted before it was confirmed");
        }

        beginTest("the confirmation deletes once on confirm and never on cancel");
        {
            Fixture fixture;
            int deleted = 0;
            fixture.browser.onDelete = [&deleted] { ++deleted; };

            const auto raise = [&fixture]
            {
                fixture.openMenu();
                chooseRow(fixture.parent, 1);
                return fixture.browser.getDeleteConfirm();
            };

            if (auto* popup = raise())
                popup->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));

            expectEquals(deleted, 1, "Return did not confirm");
            expect(fixture.browser.getDeleteConfirm() == nullptr, "confirming left the popup open");

            if (auto* popup = raise())
                popup->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));

            expectEquals(deleted, 1, "Escape deleted");
            expect(fixture.browser.getDeleteConfirm() == nullptr, "Escape left the popup open");

            if (auto* popup = raise())
                pressAt(*popup, { 1.0f, 1.0f });

            expectEquals(deleted, 1, "a backdrop press deleted");
            expect(fixture.browser.getDeleteConfirm() == nullptr, "a backdrop press left the popup open");

            if (auto* popup = raise())
                for (auto* child : popup->getChildren())
                    if (auto* button = dynamic_cast<ButtonTextComponent*>(child))
                        if (button->getLabel() == "Delete" && button->onClick)
                            button->onClick();

            expectEquals(deleted, 2, "the Delete button did not confirm");
            expect(fixture.browser.getDeleteConfirm() == nullptr, "the Delete button left the popup open");
        }

        beginTest("the menu is rebuilt on each open");
        {
            // The behaviour the lazy build exists for: an owner wires its callbacks after building
            // the browser, so the entry set is only knowable at open time.
            Fixture fixture;

            fixture.openMenu();
            expectEquals(rowCount(fixture.parent), 1);
            fixture.closeMenu();

            fixture.browser.onResetInterfaceSize = [] {};
            fixture.openMenu();

            expectEquals(rowCount(fixture.parent), 2,
                         "the second open showed the menu the first open had built");
        }

        beginTest("choosing an entry reports it and closes the menu");
        {
            // Driven through the row rather than by calling the callback, because a selection is
            // where the menu destroys the objects the click is still running inside of.
            Fixture fixture;
            int initFired = 0;
            int sizeFired = 0;

            fixture.browser.onInitPreset = [&initFired] { ++initFired; };
            fixture.browser.onResetInterfaceSize = [&sizeFired] { ++sizeFired; };

            fixture.openMenu();
            chooseRow(fixture.parent, 1);

            expectEquals(sizeFired, 1, "the interface-size entry did not report");
            expectEquals(initFired, 0, "the wrong entry fired");
            expect(findMenu(fixture.parent) == nullptr, "the menu stayed open over its own handler");

            fixture.openMenu();
            chooseRow(fixture.parent, 0);

            expectEquals(initFired, 1, "the init entry did not report");
            expectEquals(sizeFired, 1);
        }

        beginTest("a window action is the last entry and fires after the menu hides");
        {
            Fixture fixture;
            int fired = 0;

            fixture.browser.onResetInterfaceSize = [] {};
            fixture.browser.setWindowAction("Detach", [&fired] { ++fired; });

            fixture.openMenu();
            expectEquals(rowCount(fixture.parent), 3);
            chooseRow(fixture.parent, 2);

            expectEquals(fired, 1, "the window action did not fire");
            expect(findMenu(fixture.parent) == nullptr, "the menu stayed open over the window action");

            fixture.browser.setWindowAction({}, nullptr);
            fixture.openMenu();
            expectEquals(rowCount(fixture.parent), 2, "a withdrawn window action is still listed");
        }

        beginTest("keys choose the highlighted entry");
        {
            Fixture fixture;
            int initFired = 0;
            int sizeFired = 0;

            fixture.browser.onInitPreset = [&initFired] { ++initFired; };
            fixture.browser.onResetInterfaceSize = [&sizeFired] { ++sizeFired; };

            fixture.openMenu();

            auto* menu = findMenu(fixture.parent);
            expect(menu != nullptr, "the menu did not open");

            if (menu != nullptr)
            {
                menu->beginKeyboardNavigation();
                menu->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
                menu->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
            }

            expectEquals(sizeFired, 1, "the highlighted entry did not report");
            expectEquals(initFired, 0, "the wrong entry fired");
            expect(findMenu(fixture.parent) == nullptr, "the menu stayed open over its own handler");
        }

        beginTest("Escape closes the menu without choosing");
        {
            Fixture fixture;
            int fired = 0;

            fixture.browser.onInitPreset = [&fired] { ++fired; };
            fixture.browser.onResetInterfaceSize = [&fired] { ++fired; };

            fixture.openMenu();

            if (auto* menu = findMenu(fixture.parent))
            {
                menu->beginKeyboardNavigation();
                expect(menu->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)));
            }

            expectEquals(fired, 0, "Escape chose an entry");
            expect(findMenu(fixture.parent) == nullptr, "Escape left the menu open");
        }
    }

private:
    /**
        A browser inside a parent, which is what lets its menu open at all.

        MenuListComponent::showFor() reparents onto the top-level component and refuses outright when
        its anchor has none, so a browser tested bare could never open its menu.
    */
    struct Fixture
    {
        Fixture() : browser(ConfigKeys::PresetBrowserComponentMain)
        {
            parent.setSize(800, 600);
            parent.addAndMakeVisible(browser);
            browser.setTopLeftPosition(0, 0);
        }

        /** Clicks the menu button, the same surface a pointer reaches. */
        void openMenu()
        {
            if (auto* button = menuButton())
                if (button->onClick)
                    button->onClick();
        }

        void closeMenu() { openMenu(); }

        /**
            The browser's menu button.

            Found by its title rather than its position, because a browser whose config names a manual
            button carries that one left of the menu button.
        */
        [[nodiscard]] ButtonIconComponent* menuButton() const
        {
            for (auto* child : browser.getChildren())
                if (auto* button = dynamic_cast<ButtonIconComponent*>(child))
                    if (button->getTitle() == "Menu")
                        return button;

            return nullptr;
        }

        juce::Component parent;
        PresetBrowserComponent browser;
    };

    /** The open menu list somewhere under `parent`, or nullptr if none is showing. */
    static MenuListComponent* findMenu(juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* menu = dynamic_cast<MenuListComponent*>(child))
                if (menu->isShowing())
                    return menu;

            if (auto* found = findMenu(*child))
                return found;
        }

        return nullptr;
    }

    /** How many rows the open menu holds. 0 when nothing is open, which is itself an answer. */
    static int rowCount(juce::Component& parent)
    {
        auto* menu = findMenu(parent);

        if (menu == nullptr)
            return 0;

        int count = 0;

        while (menu->rowAt(count) != nullptr)
            ++count;

        return count;
    }

    /** Sends a synthetic press to `target` at `position`, in its own coordinates. */
    static void pressAt(juce::Component& target, juce::Point<float> position)
    {
        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     position, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &target, &target, juce::Time::getCurrentTime(),
                                     position, juce::Time::getCurrentTime(), 1, false);

        target.mouseDown(event);
    }

    /** Presses and releases row `index` of whatever menu is open, with synthetic mouse events. */
    static void chooseRow(juce::Component& parent, int index)
    {
        auto* menu = findMenu(parent);

        if (menu == nullptr)
            return;

        auto* row = dynamic_cast<MenuItemComponent*>(menu->rowAt(index));

        if (row == nullptr)
            return;

        const auto centre = row->getLocalBounds().getCentre().toFloat();

        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     row, row, juce::Time::getCurrentTime(),
                                     centre, juce::Time::getCurrentTime(), 1, false);

        row->mouseDown(event);
        row->mouseUp(event);
    }
};

static PresetBrowserMenuTests presetBrowserMenuTests;
