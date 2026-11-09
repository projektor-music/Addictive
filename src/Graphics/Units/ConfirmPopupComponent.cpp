/*
  ==============================================================================

    ConfirmPopupComponent.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ConfirmPopupComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/NavigationHost.h"

//==============================================================================

ConfirmPopupComponent::ConfirmPopupComponent(const ConfigKeys::ConfirmPopupType key, const juce::String& message,
                                             const juce::String& confirmLabel)
    : config(ConfigFactory::getInstance().getConfirmPopupConfig(key))
{
    // A navigation level, so the keyboard lands inside the box rather than behind the backdrop.
    setNavigationRole(Role::Level);
    setTitle("Confirm");

    messageLabel = std::make_unique<TextLabelStaticComponent>(config.getMessageKey(), message);
    confirmButton = std::make_unique<ButtonTextComponent>(config.getButtonKey(), confirmLabel.toStdString());
    cancelButton = std::make_unique<ButtonTextComponent>(config.getButtonKey(), "Cancel");

    confirmButton->onClick = [this] { confirm(); };
    cancelButton->onClick = [this] { cancel(); };

    addAndMakeVisible(messageLabel.get());
    addAndMakeVisible(confirmButton.get());
    addAndMakeVisible(cancelButton.get());
}

bool ConfirmPopupComponent::showOver(juce::Component& anchor)
{
    // Inside the navigation host when there is one, for the reason ParameterEditable gives: keys
    // never reach a popup parented above it.
    auto* host = NavigationHost::findFor(anchor);
    auto* top = host != nullptr ? &host->asNavigationHostComponent() : anchor.getTopLevelComponent();

    if (top == nullptr || (host == nullptr && top == &anchor))
        return false;

    setBounds(top->getLocalBounds());

    if (host != nullptr)
    {
        host->addNavigablePopup(*this);
    }
    else
    {
        top->addAndMakeVisible(this);
        toFront(false);
    }

    grabKeyboardFocus();
    return true;
}

void ConfirmPopupComponent::dismiss()
{
    if (auto* parent = getParentComponent())
        parent->removeChildComponent(this);
}

void ConfirmPopupComponent::confirm()
{
    // Copied first because the raiser may reassign it while handling it.
    auto callback = onConfirm;
    dismiss();

    if (callback)
        callback();
}

void ConfirmPopupComponent::cancel()
{
    // Copied first because the raiser may reassign it while handling it.
    auto callback = onCancel;
    dismiss();

    if (callback)
        callback();
}

juce::Rectangle<int> ConfirmPopupComponent::getBoxBounds() const
{
    return getLocalBounds().withSizeKeepingCentre(config.getBoxWidth(), config.getBoxHeight());
}

bool ConfirmPopupComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey)
    {
        confirm();
        return true;
    }

    if (key == juce::KeyPress::escapeKey)
    {
        cancel();
        return true;
    }

    // Consumed so focus cannot leave the box for the window it is blocking.
    return key.getKeyCode() == juce::KeyPress::tabKey;
}

void ConfirmPopupComponent::mouseDown(const juce::MouseEvent& e)
{
    if (! getBoxBounds().contains(e.getPosition()))
        cancel();
}

void ConfirmPopupComponent::parentSizeChanged()
{
    if (auto* parent = getParentComponent())
        setBounds(parent->getLocalBounds());
}

void ConfirmPopupComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colors = ColorManager::getInstance();
    const auto box = getBoxBounds();

    g.fillAll(colors.get(factory.getStateColorConfig(config.getBackdropKey()).getBase())
                  .withAlpha(config.getBackdropOpacity()));

    g.setColour(colors.get(factory.getStateColorConfig(config.getBackgroundKey()).getBase()));
    g.fillRect(box);

    g.setColour(colors.get(factory.getStateColorConfig(config.getOutlineKey()).getBase()));
    g.drawRect(box, (int) config.getOutlineWidth());
}

void ConfirmPopupComponent::resized()
{
    auto content = getBoxBounds();

    if (const auto key = config.getPaddingKey())
    {
        const auto& padding = ConfigFactory::getInstance().getEdgeConfig(*key);
        content = content.withTrimmedTop(padding.getTop()).withTrimmedRight(padding.getRight())
                         .withTrimmedBottom(padding.getBottom()).withTrimmedLeft(padding.getLeft());
    }

    // Placed with setBounds() rather than layoutRow(), like ParameterPopupComponent, because a
    // floating popup is not scaled.
    auto buttons = content.removeFromBottom(config.getButtonHeight());
    content.removeFromBottom(config.getButtonGap());
    messageLabel->setBounds(content);

    cancelButton->setBounds(buttons.removeFromRight(config.getButtonWidth()));
    buttons.removeFromRight(config.getButtonGap());
    confirmButton->setBounds(buttons.removeFromRight(config.getButtonWidth()));
}
