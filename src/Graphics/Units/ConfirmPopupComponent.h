/*
  ==============================================================================

    ConfirmPopupComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/ConfirmPopupConfig.h"

//==============================================================================
/**
    A centred box asking the user to confirm one action, over a backdrop that dims and blocks the
    whole window beneath it.

    Generic: the message and the confirm button's label are constructor content, and what confirming
    MEANS leaves through onConfirm.

    Message thread only. Held by its raiser, which owns its lifetime; it removes itself from its
    parent when answered but never deletes itself.
*/
class ConfirmPopupComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config and builds the label and the confirm and Cancel buttons; throws if `key` was never registered. */
    ConfirmPopupComponent(ConfigKeys::ConfirmPopupType key, const juce::String& message,
                          const juce::String& confirmLabel);

    /** Fired after the popup has removed itself, when the user confirms; do not destroy the popup inside it. */
    std::function<void()> onConfirm;

    /** Fired after the popup has removed itself, when the user cancels; do not destroy the popup inside it. */
    std::function<void()> onCancel;

    /**
        Covers `anchor`'s NavigationHost, or its top-level component outside one, and takes keyboard focus.

        `anchor` may be the NavigationHost itself, as the editor is when it asks.

        @returns false and does nothing when `anchor` has no host and is its own top-level
                 component, which is the parentless case.
    */
    bool showOver(juce::Component& anchor);

    /** Removes the popup from its parent without firing anything; a no-op when it has none. */
    void dismiss();

    /** Dismisses, then fires onConfirm. */
    void confirm();

    /** Dismisses, then fires onCancel. */
    void cancel();

    /** Whether the popup is currently parented. */
    [[nodiscard]] bool isOpen() const noexcept { return getParentComponent() != nullptr; }

    /** The centred box, in this component's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getBoxBounds() const;

    /** Return confirms, Escape cancels, Tab is consumed; every other key is declined. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** A press outside the box cancels; a press inside it does nothing. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Keeps covering the parent when it resizes. */
    void parentSizeChanged() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ConfirmPopupConfig& config;

    std::unique_ptr<TextLabelStaticComponent> messageLabel;
    std::unique_ptr<ButtonTextComponent> confirmButton;
    std::unique_ptr<ButtonTextComponent> cancelButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConfirmPopupComponent)
};
