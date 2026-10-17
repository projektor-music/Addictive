/*
  ==============================================================================

    NodePopupComponent.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Canvas/NodePopupConfig.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include <functional>
#include <memory>
#include <vector>

//==============================================================================
/**
    The cables on one node: per cable a gain knob (this end's), mute, solo and delete, in rows.

    Opens beside its node on the node's own side.
*/
class NodePopupComponent final : public PanelComponent
{
public:
    /** Builds one row per cable on `node`; `context` must outlive it. */
    NodePopupComponent(ConfigKeys::NodePopupType key, EffectsPatch::NodeRef node, bool isOutput, EffectUiContext& context);

    /** Unregisters every watch. */
    ~NodePopupComponent() override;

    void resized() override;

    /** How tall the rows need: rowHeight per cable. */
    [[nodiscard]] int getPreferredHeight() const;

    /** The popup's configured width. */
    [[nodiscard]] int getPreferredWidth() const;

    /** Leaves for the face: Escape, or the arrow back toward the face from the popup or a row's face-side control. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** Called when the keyboard leaves the popup back toward its face. */
    std::function<void()> onBackToFace;

    /** Fired from a watcher tick when the node's last cable goes, so the owner can close this popup; never fired during construction. */
    std::function<void()> onEmptied;

    [[nodiscard]] EffectsPatch::NodeRef getNode() const noexcept { return node; }
    [[nodiscard]] bool isOutputNode() const noexcept { return isOutput; }

private:
    /** One cable's controls. */
    struct Row
    {
        int cableIndex = -1;
        /** The other end's instance name. */
        std::unique_ptr<TextLabelStaticComponent> label;
        /** This end's cable-gain parameter. */
        std::unique_ptr<KnobComponent> gain;
        std::unique_ptr<ButtonTextComponent> mute, solo;
        std::unique_ptr<ButtonIconComponent> remove;
    };

    /** Watcher callback on fx_cables, fx_cable_mute and fx_cable_solo. */
    void rebuildRows();

    const NodePopupConfig& config;
    EffectsPatch::NodeRef node;
    bool isOutput;
    EffectUiContext& context;
    std::vector<Row> rows;
};
