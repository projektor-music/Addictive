/*
  ==============================================================================

    ParameterEditable.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterEditable.h"

#include "Core/Timing/TempoSource.h"
#include "Graphics/Navigation/NavigationHost.h"
#include "Graphics/Units/ParameterPopupComponent.h"
#include "Modulation/Modulatable.h"

//==============================================================================

namespace
{
    // How far below the anchor the popup sits. Enough to clear the control without floating free of
    // it -- a popup flush against its anchor reads as part of the control rather than over it.
    constexpr int anchorGap = 4;
}

ParameterEditable::ParameterEditable() = default;
ParameterEditable::~ParameterEditable() = default;

bool ParameterEditable::raiseParameterPopup()
{
    auto* component = asEditableComponent();
    auto* editable = getEditableParameter();

    if (component == nullptr || editable == nullptr)
        return false;

    // Inside the navigation host when there is one: a host window or plugin wrapper above the
    // editor never passes keys down to it, so a popup parented there would be out of navigation's reach.
    auto* host = NavigationHost::findFor(*component);
    auto* top = host != nullptr ? &host->asNavigationHostComponent() : component->getTopLevelComponent();

    // A component rendered in isolation is its own top-level component, and parenting a popup to
    // the very thing it is raised from would nest it inside the control. Returning false rather
    // than asserting: the screenshot harness renders exactly that way on purpose.
    if (top == nullptr || top == component)
        return false;

    // Replaced rather than reused, so nothing carries over from the previous raise. Cheap: the
    // popup is four child components and lives for one interaction.
    dismissParameterPopup();

    // Asked of the WIDGET rather than of this mixin, because the two mixins cannot see each other:
    // both sit on the same component, and that component is the only thing that knows it has both.
    // A widget that implements neither, or one that was never wired, answers nothing and the popup
    // is exactly what it was before the modulator list existed.
    auto* modulatable = dynamic_cast<Modulatable*>(component);

    popup = std::make_unique<ParameterPopupComponent>(
        ConfigKeys::ParameterPopup, *editable, getEditableTempo(),
        modulatable != nullptr ? modulatable->getModulationState() : nullptr,
        modulatable != nullptr ? modulatable->getModulationTarget() : ModTarget::None);

    // Positioned below-left of the anchor, converted into the top-level component's coordinates and
    // then clamped to it -- the same escape-the-clipping-then-fit-inside shape MenuListComponent
    // uses, and for the same reason: a control near an edge must not push its popup off-window.
    const auto anchorArea = top->getLocalArea(component, component->getLocalBounds());
    const int width = popup->getFixedWidth().value_or(anchorArea.getWidth());
    const int height = popup->getFixedHeight().value_or(anchorArea.getHeight());

    juce::Rectangle<int> area(anchorArea.getX(), anchorArea.getBottom() + anchorGap, width, height);

    area.setX(juce::jlimit(0, juce::jmax(0, top->getWidth() - width), area.getX()));
    area.setY(juce::jlimit(0, juce::jmax(0, top->getHeight() - height), area.getY()));

    popup->setBounds(area);

    // In keyboard navigation mode the popup opens as a level to step into rather than straight into typing.
    const bool keyboardMode = host != nullptr && host->isKeyboardNavigationEnabled();
    popup->setKeyboardMode(keyboardMode);

    // Hopped rather than destroyed inline: onDismiss fires from inside the popup's own handlers, so
    // deleting it here would be deleting an object that is still executing.
    //
    // The SafePointer is on the raising *component* rather than on this mixin, which is not a
    // juce::Component and so cannot be tracked directly. It guards the case the hop opens up: the
    // widget being destroyed between a dismissal and the message loop getting to it.
    juce::Component::SafePointer<juce::Component> safeAnchor(component);

    popup->onCommitted = [safeAnchor]
    {
        if (safeAnchor != nullptr)
            safeAnchor->repaint();
    };

    popup->onDismiss = [this, safeAnchor, keyboardMode]
    {
        juce::MessageManager::callAsync([this, safeAnchor, keyboardMode]
        {
            if (safeAnchor == nullptr)
                return;

            // Escape or Enter leaves focus inside the popup; a press outside leaves it wherever that press put it.
            const bool focusWasInPopup = popup != nullptr && popup->hasKeyboardFocus(true);

            dismissParameterPopup();

            // The selection returns to the control that raised the popup.
            if (keyboardMode && focusWasInPopup && safeAnchor->isShowing())
                safeAnchor->grabKeyboardFocus();
        });
    };

    if (host != nullptr)
    {
        host->addNavigablePopup(*popup);
    }
    else
    {
        top->addAndMakeVisible(popup.get());
        popup->toFront(false);
    }

    // Focus on the popup as a whole, so navigation selects it as a level.
    if (keyboardMode)
        popup->grabKeyboardFocus();

    return true;
}

void ParameterEditable::dismissParameterPopup()
{
    if (popup == nullptr)
        return;

    if (auto* parent = popup->getParentComponent())
        parent->removeChildComponent(popup.get());

    popup.reset();
}

bool ParameterEditable::handleParameterPopupClick(const juce::MouseEvent& e)
{
    // isPopupMenu() rather than a raw button test: it is the cross-platform answer, and on macOS it
    // is also true for Ctrl+click, which is the same gesture there.
    if (! e.mods.isPopupMenu())
        return false;

    if (popup != nullptr)
    {
        dismissParameterPopup();
        return true;
    }

    raiseParameterPopup();

    // True whether or not a popup actually opened. The gesture was a right-click either way, and
    // letting it fall through to a drag would be worse than doing nothing.
    return true;
}
