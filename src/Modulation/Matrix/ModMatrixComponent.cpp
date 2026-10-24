/*
  ==============================================================================

    ModMatrixComponent.cpp
    Created: 24 Oct 2026 6:27:04pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModMatrixComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** How often the tab polls the assignment and strip entries, as a divisor of the watcher's tick; the plugin-wide settings rate. */
    constexpr int watchRateDivisor = 4;
}

//==============================================================================

/** The viewed row: owns nothing, and paints each group's accent band under its label. */
class ModMatrixComponent::Content final : public BaseComponent
{
public:
    explicit Content(ModMatrixComponent& ownerToDraw) : owner(ownerToDraw) {}

    void paint(juce::Graphics& g) override
    {
        for (const auto& span : owner.groupSpans)
        {
            g.setColour(owner.state.getAccent(span.source));
            g.fillRect(span.x, owner.config.getContentInset() + owner.config.getGroupLabelHeight(),
                       span.width, owner.config.getGroupAccentHeight());
        }
    }

private:
    ModMatrixComponent& owner;
};

//==============================================================================

ModMatrixComponent::ModMatrixComponent(const ConfigKeys::ModMatrixType key, ModulationUiState& stateToUse)
    : config(ConfigFactory::getInstance().getModMatrixConfig(key)),
      state(stateToUse)
{
    setNavigationRole(Role::Level);
    setTitle("Mod Matrix");
    ManualAnchor::set(*this, ManualAnchors::modMatrix);

    content = std::make_unique<Content>(*this);

    viewport = std::make_unique<ViewportHorizontalComponent>(config.getViewportKey());
    viewport->setViewedComponent(content.get(), false);
    viewport->setScrollBarsShown(false, true);

    emptyLabel = std::make_unique<TextLabelStaticComponent>(
        config.getEmptyLabelKey(), "Nothing is modulated yet: arm a modulator in the bar, then drag a control.");
    emptyLabel->setInterceptsMouseClicks(false, false);

    addAndMakeVisible(viewport.get());
    addChildComponent(emptyLabel.get());

    auto& domainState = state.getRouter().getDomainStateRegistry();

    state.getWatcher().watch(this, domainState.resolve(DomainStateConfigs::modAssignmentID), watchRateDivisor,
                             [this] { refreshFromState(); });
    state.getWatcher().watch(this, domainState.resolve(DomainStateConfigs::modStripID), watchRateDivisor,
                             [this] { refreshFromState(); });

    refreshFromState();

    // Set here as well, because an empty first answer equals the empty model and rebuilds nothing.
    emptyLabel->setVisible(model.empty());
}

ModMatrixComponent::~ModMatrixComponent()
{
    // Required rather than tidy: the watcher stores a bare owner pointer and would call into freed memory on the next tick.
    state.getWatcher().unwatchAll(this);
}

//==============================================================================

void ModMatrixComponent::refreshFromState()
{
    std::vector<ModulationSourceId> barOrder;

    for (const auto& source : ModulationUiState::getSources())
        barOrder.push_back(source.id);

    auto fresh = state.getRouter().orderedStrips(barOrder);

    if (fresh == model)
        return;

    model = std::move(fresh);
    rebuildStrips();
    layoutContent();
}

void ModMatrixComponent::rebuildStrips()
{
    strips.clear();
    groupLabels.clear();

    for (size_t index = 0; index < model.size(); ++index)
    {
        const auto& entry = model[index];

        if (index == 0 || entry.group != model[index - 1].group)
        {
            const auto* description = ModulationUiState::findSource(entry.group);

            auto label = std::make_unique<TextLabelStaticComponent>(
                config.getGroupLabelKey(), description != nullptr ? description->name : juce::String());
            label->setInterceptsMouseClicks(false, false);

            content->addAndMakeVisible(label.get());
            groupLabels.push_back(std::move(label));
        }

        auto strip = std::make_unique<ModMatrixStripComponent>(config, state, entry);

        content->addAndMakeVisible(strip.get());
        strips.push_back(std::move(strip));
    }

    emptyLabel->setVisible(model.empty());
}

void ModMatrixComponent::layoutContent()
{
    const int inset = config.getContentInset();

    groupSpans.clear();

    // The x of every strip first, because whether the row scrolls decides how tall it can be.
    std::vector<int> stripX;
    int x = inset;

    for (size_t index = 0; index < model.size(); ++index)
    {
        if (index > 0)
            x += model[index].group != model[index - 1].group ? config.getGroupGap() : config.getStripGap();

        stripX.push_back(x);

        if (index == 0 || model[index].group != model[index - 1].group)
            groupSpans.push_back({ model[index].group, x, 0 });

        x += config.getStripWidth();
        groupSpans.back().width = x - groupSpans.back().x;
    }

    const int rowWidth = x + inset;
    const bool scrolls = rowWidth > viewport->getWidth();
    const int height = viewport->getHeight() - (scrolls ? viewport->getScrollBarThickness() : 0);

    const int top = inset + config.getGroupLabelHeight() + config.getGroupAccentHeight() + config.getStripGap();
    const int stripHeight = juce::jmax(0, height - inset - top);

    // Strips have no fixed axis, so setBounds() places them; the widgets inside are placed through layoutRow().
    for (size_t index = 0; index < strips.size() && index < stripX.size(); ++index)
        strips[index]->setBounds(stripX[index], top, config.getStripWidth(), stripHeight);

    for (size_t index = 0; index < groupLabels.size() && index < groupSpans.size(); ++index)
        groupLabels[index]->setBounds(groupSpans[index].x, inset, groupSpans[index].width, config.getGroupLabelHeight());

    content->setSize(juce::jmax(rowWidth, viewport->getWidth()), juce::jmax(0, height));
    content->repaint();
}

void ModMatrixComponent::resized()
{
    viewport->setBounds(getLocalBounds());
    emptyLabel->setBounds(getLocalBounds());
    layoutContent();
}
