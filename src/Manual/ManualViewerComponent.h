/*
  ==============================================================================

    ManualViewerComponent.h
    Created: 4 Oct 2026 10:36:08pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Manual/ManualDocumentComponent.h"
#include "Manual/ManualLevel.h"
#include "Manual/ManualLibrary.h"

//==============================================================================

/**
    The full manual: a contents sidebar beside the document scrolled to a requested anchor, with a strip carrying Attach only when detached into an OS window.

    Message thread only.
*/
class ManualViewerComponent  : public BaseComponent, private juce::ChangeListener
{
public:
    /** Builds every child from `key`'s config and renders the files under `scope` (empty = all) of `library` at `level`; `library` must outlive this. */
    ManualViewerComponent(ConfigKeys::ManualType key, ManualLibrary& library, ManualLevel level, juce::String scope);

    /** Stops listening to the library. */
    ~ManualViewerComponent() override;

    /** Scrolls the document so the heading carrying `anchor` is at the top; does nothing for an unknown anchor. */
    void scrollToAnchor(const juce::String& anchor);

    /** Re-renders at `level`, keeping the overview at the top of the view in place. */
    void setLevel(ManualLevel level);

    /** Shows the files under `newScope` (empty = all) from the top; does nothing when the scope is unchanged. */
    void setScope(const juce::String& newScope);

    /** The overview anchor this viewer is scoped to, or empty for the whole manual. */
    [[nodiscard]] const juce::String& getScope() const noexcept { return scope; }

    /** Shows the strip with "Attach" when detached; otherwise labels the button "Detach" for a host to place in its own title bar. */
    void setDetached(bool isDetached);

    /** The Detach/Attach button, so a floating host can put it in its title bar. */
    [[nodiscard]] ButtonTextComponent& getDetachButton() noexcept { return *detachButton; }

    /** Fired when the header button is pressed. */
    std::function<void()> onDetachToggled;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    /** Re-renders on a reload. */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    /** Rebuilds the sidebar rows and the document from the library's files under the scope, at the current level. */
    void rebuild();

    /** The strip's height: the config's when detached, 0 otherwise. */
    [[nodiscard]] int stripHeight() const;

    /** The overview anchor whose heading is nearest above the top of the view, or empty. */
    [[nodiscard]] juce::String overviewAtTopOfView() const;

    const ManualConfig& config;
    ManualLibrary& library;
    ManualLevel level;
    juce::String scope;
    bool detached = false;

    // One per sidebar row: its overview anchor and its depth below the scope's own file.
    // Anchors rather than ManualChapter pointers, because a reload replaces the library's files before rebuild() runs.
    std::vector<juce::String> shownOverviews;
    std::vector<int> sidebarDepths;

    std::unique_ptr<ButtonTextComponent> detachButton;
    std::unique_ptr<ViewportVerticalComponent> sidebarViewport;
    juce::Component sidebarHolder;
    std::vector<std::unique_ptr<ButtonTextComponent>> sidebarRows;
    std::unique_ptr<ViewportVerticalComponent> documentViewport;
    std::unique_ptr<ManualDocumentComponent> document;

    // An anchor asked for before the document had a width, applied by the next resized().
    juce::String pendingAnchor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualViewerComponent)
};
