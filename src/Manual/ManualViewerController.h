/*
  ==============================================================================

    ManualViewerController.h
    Created: 4 Oct 2026 10:36:08pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>

#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Manual/ManualLevel.h"
#include "Manual/ManualLibrary.h"
#include "Manual/ManualViewerComponent.h"

//==============================================================================

/**
    Decides where the manual viewer lives, remembers that in settings.json, and opens it at an anchor.

    Owned by the editor and declared after its floating layer, so it closes its window before the layer is
    destroyed. The layer hosts the viewer in a floating window or, detached, in its own OS window. Message thread only.
*/
class ManualViewerController
{
public:
    /** `library` and `floatingLayer` must outlive this; `persistSettings` writes settings.json. */
    ManualViewerController(ManualLibrary& library, FloatingLayerComponent& floatingLayer,
                           std::function<void()> persistSettings);

    /** Closes whichever host is open. */
    ~ManualViewerController();

    /** Opens the viewer in the remembered host, or brings an open one forward, showing the files under `scope` (empty = all), then scrolls to `anchor` (empty = top). */
    void open(const juce::String& anchor, const juce::String& scope = {});

    /** Closes the viewer. */
    void close();

    /** Whether the layer shows the viewer, floating or detached. */
    [[nodiscard]] bool isOpen() const;

    /** Re-renders an open viewer at `level`, and opens later ones at it. */
    void setLevel(ManualLevel level);

private:
    /** A new viewer at the current level and scope. */
    [[nodiscard]] std::unique_ptr<ManualViewerComponent> buildContent();

    /** Opens the viewer in a floating window owned by nothing, detaching it at the config's OS window size when that host is remembered. */
    void openInFloatingLayer();

    /** Closes the viewer's window, touching no setting. */
    void closeHosts();

    /** The viewer the layer shows, or nullptr. */
    [[nodiscard]] ManualViewerComponent* currentViewer() const;

    ManualLibrary& library;
    FloatingLayerComponent& floatingLayer;
    std::function<void()> persistSettings;

    ManualLevel level;
    FloatingLayerComponent::WindowId floatingWindowId = FloatingLayerComponent::invalidWindowId;

    // The scope a new viewer is built with.
    juce::String lastScope;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualViewerController)
};
