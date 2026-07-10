/*
  ==============================================================================

    PanelComponent.h
    Created: 26 Oct 2025 5:54:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <string.h>
#include <set>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/PanelConfig.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================
/*
*/

class PanelComponent  : public BaseComponent
{
public:
    explicit PanelComponent(ConfigKeys::PanelType key);
    ~PanelComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    // Config-declared fixed size when present; otherwise BaseComponent's memoizing
    // first-observed-size default. Lives here rather than on each fixed subclass so any
    // future fixed panel only needs its PanelConfig entry to carry fixedWidth/fixedHeight.
    [[nodiscard]] int getFixedWidth() const override
    { return config.getFixedWidth().has_value() ? *config.getFixedWidth() : BaseComponent::getFixedWidth(); }
    [[nodiscard]] int getFixedHeight() const override
    { return config.getFixedHeight().has_value() ? *config.getFixedHeight() : BaseComponent::getFixedHeight(); }

    void close();
    void minimize();

    // The panel is the single source of truth for floating state; setFloating
    // forwards it to the header (when present) so the header restyles its bars.
    [[nodiscard]] bool isFloating() const { return floating; }
    void setFloating(bool shouldFloat);

protected:
    const PanelConfig& config;

    // Y at which child content should start: below the header strip (0 height when
    // headerless) plus lowerOffset. This is the same threshold updateChildVisibility()
    // uses, so a subclass laying out its own children must place them at this Y or
    // lower, otherwise they get hidden as "inside the header".
    int getContentTop() const;

private:
    int lowerOffset = 3;
    int oldHeight;

    bool minimized = false;
    bool floating = false;

    std::unique_ptr<HeaderComponent> header;

    // Header strip height (textOffset + textHeight), or 0 when headerless. The panel only
    // holds the header key, so this resolves the HeaderConfig from the ConfigFactory.
    int headerStripHeight() const;

    // force = true applies visibility authoritatively (used by minimize/restore, an
    // explicit action); force = false leaves already-hidden children alone unless this
    // panel is the one that hid them (childrenHiddenBySelf), so a routine resize doesn't
    // resurrect children hidden by external logic (e.g. inactive tab panels managed by
    // their parent) but does re-show a child this panel itself starved on an earlier pass
    // once its bounds become valid again.
    void updateChildVisibility(bool force = false);

    // Children this panel's own updateChildVisibility() pass has hidden (as opposed to
    // hidden by external logic) — re-evaluated on every pass regardless of the `force`
    // guard above, so a transient starvation never permanently swallows a child.
    std::set<juce::Component*> childrenHiddenBySelf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelComponent)
};
