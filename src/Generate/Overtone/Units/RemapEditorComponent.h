/*
  ==============================================================================

    RemapEditorComponent.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Graphics/Components/CurveEditorComponent.h"
#include "Graphics/Components/Window/TitleBarAccessoryProvider.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Units/WindowMenuComponent.h"

//==============================================================================
/**
    The remap insert's curve editor: a CurveEditorComponent whose axis means harmonics.

    It exists only to supply the two things the shared editor deliberately does not know -- that the X
    axis is logarithmic in harmonic index, and that the Y axis has three neutral levels because one
    curve feeds three targets whose neutral values differ. Both come from RemapInsert rather than being
    restated here, because a picture drawn on a different axis from the one the sound uses is worse
    than no picture.

    It carries no grid: this axis is harmonics, where an even division of the width means nothing.

    Everything else -- point drags, bends, add and remove, the grab radii, the watch -- is the base's.

    Its window's title bar carries its own menu, holding the block's Phase Cycles toggle and the
    window's Detach or Attach, so the toggle is reachable from the editor as well as from the slot.
*/
class RemapEditorComponent  : public CurveEditorComponent,
                              public TitleBarAccessoryProvider
{
public:
    /**
        Resolves `block`'s curve entry and hands it to the base with no grid binding.

        @param key         which CurveEditor style to draw with.
        @param domainState the registry holding the curve. Must outlive this component.
        @param watcher     polls the entry's version so an edit from elsewhere redraws.
        @param block       the 0-based insert block whose curve this edits.
        @param generator   the 0-based generator owning that block.
    */
    RemapEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                         DomainStateWatcher& watcher, int block, int generator = 0);

    /** The title-bar menu button. */
    [[nodiscard]] juce::Component* getTitleBarAccessory() override;

    /** 20, the title bar's height. */
    [[nodiscard]] int getTitleBarAccessoryWidth() const override;

    /** Carries the window's Detach or Attach after Phase Cycles in this editor's menu; an empty action withdraws it. */
    bool adoptWindowAction(const juce::String& label, std::function<void()> action) override;

protected:
    /** Appends one position per octave of harmonics -- 2, 4, 8 ... 256 -- through RemapInsert's own mapping. */
    void appendReferencePositions(std::vector<float>& positions) const override;

    /** Appends the three targets' neutral levels: volume at 1, phase at 0, ratio at 0.5. */
    void appendReferenceValues(std::vector<float>& values) const override;

private:
    /** Relabels Phase Cycles by its state and lists the adopted window action, if any. */
    void rebuildWindowMenu();

    // Held here as well as by the base, which keeps its own references private.
    DomainStateRegistry& state;

    std::unique_ptr<WindowMenuComponent> windowMenu;
    juce::String windowActionLabel;
    std::function<void()> windowAction;
    DomainStateRegistry::Handle phaseCyclesHandle;
    const int block;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RemapEditorComponent)
};
