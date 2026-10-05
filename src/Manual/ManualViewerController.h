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
#include "Graphics/Components/Window/OsWindowComponent.h"
#include "Manual/ManualLevel.h"
#include "Manual/ManualLibrary.h"
#include "Manual/ManualViewerComponent.h"

//==============================================================================

/**
    Decides where the manual viewer lives, remembers that in settings.json, and opens it at an anchor.

    Owned by the editor and declared after its floating layer, so it closes its window before the layer is
    destroyed. A swap asked from inside the viewer is deferred, because it destroys the component whose
    click is still on the stack. Message thread only.
*/
class ManualViewerController  : private juce::AsyncUpdater
{
public:
    /** `library` and `floatingLayer` must outlive this; `persistSettings` writes settings.json. */
    ManualViewerController(ManualLibrary& library, FloatingLayerComponent& floatingLayer,
                           std::function<void()> persistSettings);

    /** Closes whichever host is open. */
    ~ManualViewerController() override;

    /** Opens the viewer in the remembered host, or brings an open one forward, showing the files under `scope` (empty = all), then scrolls to `anchor` (empty = top). */
    void open(const juce::String& anchor, const juce::String& scope = {});

    /** Closes the viewer. */
    void close();

    /** Whether either host currently shows the viewer. */
    [[nodiscard]] bool isOpen() const;

    /** Re-renders an open viewer at `level`, and opens later ones at it. */
    void setLevel(ManualLevel level);

    /** Queues moving the viewer to its other host and recording that host. */
    void requestSwap();

private:
    void handleAsyncUpdate() override;

    /** A new viewer at the current level, told whether it is `detached` into its own OS window. */
    [[nodiscard]] std::unique_ptr<ManualViewerComponent> buildContent(bool detached);

    /** Opens the viewer in its own OS window at the config's size. */
    void openInOsWindow();

    /** Opens the viewer in a floating window owned by nothing. */
    void openInFloatingLayer();

    /** Closes both hosts, touching no setting. */
    void closeHosts();

    /** The viewer either host shows, or nullptr. */
    [[nodiscard]] ManualViewerComponent* currentViewer() const;

    enum class Pending { None, Close, Swap };

    ManualLibrary& library;
    FloatingLayerComponent& floatingLayer;
    std::function<void()> persistSettings;

    ManualLevel level;
    std::unique_ptr<OsWindowComponent> osWindow;
    FloatingLayerComponent::WindowId floatingWindowId = FloatingLayerComponent::invalidWindowId;
    Pending pending = Pending::None;

    // The anchor a swap reopens at, so moving hosts keeps the reader's place.
    juce::String lastAnchor;

    // The scope a swap reopens with.
    juce::String lastScope;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualViewerController)
};
