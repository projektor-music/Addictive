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
#include "Modulation/Matrix/ModMatrixTargetMenu.h"
#include "Graphics/Util/CardShadow.h"

//==============================================================================

namespace
{
    /** How often the tab polls the assignment and strip entries, as a divisor of the watcher's tick; the plugin-wide settings rate. */
    constexpr int watchRateDivisor = 4;
}

//==============================================================================

/** The viewed row: owns nothing, and hands a wheel over its empty space to the row. */
class ModMatrixComponent::Content final : public BaseComponent
{
public:
    explicit Content(ModMatrixComponent& ownerToScroll) : owner(ownerToScroll) {}

    void paint(juce::Graphics& g) override
    {
        CardShadow::paintBehindChildren(g, *this);
    }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override
    {
        owner.scrollRow(event, wheel);
    }

private:
    ModMatrixComponent& owner;
};

//==============================================================================

ModMatrixComponent::ModMatrixComponent(const ConfigKeys::ModMatrixType key, ModulationUiState& stateToUse,
                                       std::function<std::vector<LiveCable>()> liveCablesToUse)
    : config(ConfigFactory::getInstance().getModMatrixConfig(key)),
      state(stateToUse),
      liveCables(std::move(liveCablesToUse))
{
    setNavigationRole(Role::Level);
    setTitle("Mod Matrix");
    ManualAnchor::set(*this, ManualAnchors::modMatrix);

    content = std::make_unique<Content>(*this);

    viewport = std::make_unique<ViewportHorizontalComponent>(config.getViewportKey());
    viewport->setViewedComponent(content.get(), false);
    viewport->setScrollBarsShown(false, true);

    emptyLabel = std::make_unique<TextLabelStaticComponent>(
        config.getEmptyLabelKey(), "Nothing is modulated yet: press + or arm a modulator and drag a control.");
    emptyLabel->setInterceptsMouseClicks(false, false);

    addParameterMenu = std::make_unique<MenuDropdownComponent>(config.getAddMenuKey(), std::vector<MenuNode> {});
    addParameterMenu->setTriggerText(juce::String("+"));
    addParameterMenu->setTitle("Add Parameter");
    ManualAnchor::set(*addParameterMenu, ManualAnchors::modMatrixAddParameter);
    addParameterMenu->onBeforeOpen = [this]
    {
        addParameterMenu->setNodes(ModMatrixTargetMenu::build(state, isEffectSlotOccupied, currentCables(), isGeneratorHeld));
    };
    addParameterMenu->onSelect = [this](const juce::String& id)
    {
        // A disabled empty folder has no id and adds nothing.
        if (id.isEmpty())
            return;

        state.getRouter().addStrip((ModTarget) id.getIntValue());
        scrollToEnd = true;
        refreshFromState();
    };
    content->addAndMakeVisible(addParameterMenu.get());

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

    for (const auto& source : state.getPresentSources())
        barOrder.push_back(source.id);

    // An older preset can leave an assigned target without an element, and a card without one has no amount.
    state.getRouter().ensureStripsForAssignments();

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

    const auto cables = currentCables();

    for (const auto& entry : model)
    {
        auto strip = std::make_unique<ModMatrixStripComponent>(config, state, entry, cables);
        strip->onRowWheel = [this](const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
        {
            scrollRow(event, wheel);
        };

        content->addAndMakeVisible(strip.get());
        CardShadow::setCasting(*strip, true);
        strips.push_back(std::move(strip));
    }

    emptyLabel->setVisible(model.empty());
}

void ModMatrixComponent::scrollRow(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    viewport->mouseWheelMove(event.getEventRelativeTo(viewport.get()), wheel);
}

void ModMatrixComponent::layoutContent()
{
    const int inset = config.getContentInset();
    const int step = config.getStripWidth() + inset;

    // The row's width first, because whether it scrolls decides how tall the cards can be.
    const int addX = inset + (int) strips.size() * step;
    const int rowWidth = addX + config.getAddParameterSize() + inset;
    const bool scrolls = rowWidth > viewport->getWidth();
    const int height = viewport->getHeight() - (scrolls ? viewport->getScrollBarThickness() : 0);
    const int cardHeight = juce::jmax(0, height - 2 * inset);

    // Cards have no fixed axis, so setBounds() places them; the widgets inside are placed through layoutRow().
    for (size_t index = 0; index < strips.size(); ++index)
        strips[index]->setBounds(inset + (int) index * step, inset, config.getStripWidth(), cardHeight);

    std::vector<LayoutParticipant*> addRow { addParameterMenu.get() };
    layoutRow(addRow, { addX, inset, config.getAddParameterSize(), config.getAddParameterSize() });

    content->setSize(juce::jmax(rowWidth, viewport->getWidth()), juce::jmax(0, height));

    if (scrollToEnd)
    {
        scrollToEnd = false;
        viewport->setViewPosition(juce::jmax(0, content->getWidth() - viewport->getWidth()), 0);
    }
}

void ModMatrixComponent::resized()
{
    viewport->setBounds(getLocalBounds());
    emptyLabel->setBounds(getLocalBounds());
    layoutContent();
}
