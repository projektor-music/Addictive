/*
  ==============================================================================

    EditorLayoutTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Generate/GeneratorAddSlotComponent.h"
#include "Generate/GeneratorListComponent.h"
#include "Generate/Routing/RoutingStripComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Navigation/NavigationRegionComponent.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Generate/Overtone/OvertoneConfig.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Modulation/Ahdsr/AhdsrConfig.h"
#include "Modulation/Lfo/LfoConfig.h"
#include "Modulation/ModulationUiState.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    The editor's own vertical arithmetic: the removal order that divides the window, the floor the
    generator is held at, and whether the dock can hold what is stacked in it.

    Every screenshot entry renders one component in isolation, so nothing here is visible to the
    baselines -- which is how the editor once shipped a 26px panel overlap, a 30px dead strip, and a
    constant 125px band of nothing beneath the generator, all while every component render stayed
    green.

    generatorMinHeight is authored in Constants rather than computed, because the four numbers it
    comes from live in a runtime config singleton that no constexpr path reaches. The first case here
    is what keeps that authored number honest: it re-derives the floor from the factory, using the
    component's own divide-then-multiply form rather than a closed-form restatement of it, and fails
    the moment the split or either unit's fixed height moves.

    The region cases run against AddictiveAudioProcessorEditor's own pure statics rather than a live
    editor: constructing one loads the developer's saved window size off disk, which would make a
    layout assertion depend on whatever size they last dragged to.

    The last case is the exception, and has to be: what it pins is that CONSTRUCTION alone leaves the
    generate tab laid out. That is unobservable from the arithmetic, because the arithmetic was right
    the whole time -- what was wrong was when it ran. It restores the saved size afterwards, since
    every resize pass persists it.

    Not covered: whether the resulting proportions look right -- that is feel, and only the developer
    can judge it.
*/
class EditorLayoutTests : public juce::UnitTest
{
public:
    EditorLayoutTests() : juce::UnitTest("Editor layout", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();

        beginTest("generatorMinHeight matches its derivation");
        {
            const auto& overtoneConfig = factory.getOvertoneConfig(ConfigKeys::OvertoneComponent);
            const int numerator   = overtoneConfig.getTopRowNumerator();
            const int denominator = overtoneConfig.getTopRowDenominator();

            const auto& panelConfig = factory.getPanelConfig(overtoneConfig.getPanelKey());
            const int headerStrip = panelConfig.hasHeader()
                ? factory.getHeaderConfig(panelConfig.getHeaderKey()).getHeight()
                : 0;
            const int paddingTop = panelConfig.getPaddingKey().has_value()
                ? factory.getEdgeConfig(*panelConfig.getPaddingKey()).getTop()
                : 0;

            // The top row's two fixed-height units stack vertically in the tuning column, so the row
            // cannot be shorter than both of them together.
            const int topRowFloor = factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent).getFixedHeight().value_or(0)
                                  + factory.getTuningConfig(ConfigKeys::TuningComponent).getFixedHeight().value_or(0);

            // 76 is the shortest slot the strip's own configs are authored against -- an authored
            // number there too, which is why it is restated rather than resolved.
            const int stripPadding = factory.getEdgeConfig(ConfigKeys::EffectsStripComponent_Padding).getTop();
            const int stripFloor = 76 + 2 * stripPadding;

            // Searched rather than solved, using OvertoneComponent::resized()'s own
            // divide-then-multiply expression: a closed-form ceiling differs from it by up to a
            // pixel under integer truncation, which would make this derivation agree with the
            // constant while disagreeing with the layout.
            int contentFloor = 0;

            for (int content = 1; content <= 1000; ++content)
            {
                const int topRow = (content / denominator) * numerator;

                if (topRow >= topRowFloor && content - topRow >= stripFloor)
                {
                    contentFloor = content;
                    break;
                }
            }

            expect(contentFloor > 0, "no content height satisfies both floors below 1000px");
            expectEquals(contentFloor + headerStrip + paddingTop, Constants::generatorMinHeight);
        }

        beginTest("minHeight leaves exactly minTabAreaHeight for the tab area");
        {
            // Written as PluginEditor::resized() takes them, one removal at a time, rather than as
            // minHeight's own sum -- so the two formulas are stated independently and a term missing
            // from either shows up here. The 1px separator is exactly what the old formula omitted.
            int remaining = Constants::minHeight;
            remaining -= Constants::headerHeight;
            remaining -= Constants::keyboardStripHeight;
            remaining -= Constants::editorSeparatorHeight;
            remaining -= Constants::modulatorPanelHeight;

            expectEquals(remaining, Constants::minTabAreaHeight);
        }

        beginTest("the dock's contents fit its height");
        {
            const auto& panelConfig = factory.getPanelConfig(ConfigKeys::ModulationPanel);
            const int headerStrip = panelConfig.hasHeader()
                ? factory.getHeaderConfig(panelConfig.getHeaderKey()).getHeight()
                : 0;

            // The panel's top padding counts: layoutModulatorDock() starts at getContentTop(), which
            // is the header strip plus that band, and a child placed inside it is hidden rather than
            // merely overlapped.
            const auto& padding = factory.getEdgeConfig(*panelConfig.getPaddingKey());

            const int stack = headerStrip
                            + padding.getTop()
                            + Constants::modulatorAssignBarHeight
                            + Constants::modulatorAssignBarGap
                            + Constants::modulatorRackInset
                            + factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedHeight().value_or(0)
                            + Constants::modulatorCardBottomGap;

            // Equality rather than a fit: the cards hang from the dock's bottom, so a shorter stack
            // widens the gap under the assign bar and a taller one clips the card silently.
            expectEquals(stack, Constants::modulatorPanelHeight,
                         "dock stack " + juce::String(stack) + "px differs from modulatorPanelHeight "
                             + juce::String(Constants::modulatorPanelHeight) + "px");

            // Aligned tops only imply aligned bottoms while the two heights match, and the dock's
            // arithmetic above is stated for the anchor card alone.
            expectEquals(factory.getLfoConfig(ConfigKeys::Lfo).getFixedHeight().value_or(0),
                         factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedHeight().value_or(0),
                         "the LFO card's authored height no longer matches the anchor card's");
        }

        beginTest("the rack is wide enough for one card at the reference width");
        {
            const int anchorSpan = Constants::ahdsrCardOffsetX
                                 + factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedWidth().value_or(0)
                                 + Constants::ahdsrCardOffsetX;

            // The same removals layoutModulatorDock() makes: the anchor card and its two insets off
            // the left, one more inset off the right.
            const int rackWidth = Constants::width - anchorSpan - Constants::ahdsrCardOffsetX;

            const int cardSpan = Constants::modulatorRackInset
                               + factory.getLfoConfig(ConfigKeys::Lfo).getFixedWidth().value_or(0);

            // Not a margin-of-safety check, for the same reason the dock's height case is not: at
            // exactly this width the card's last column of pixels is the rack's last, and one pixel
            // less clips it with nothing to report the clipping.
            expect(cardSpan <= rackWidth,
                   "rack card span " + juce::String(cardSpan) + "px exceeds the rack's "
                       + juce::String(rackWidth) + "px at the reference width");

            const int cardHeight = factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedHeight().value_or(0);

            // The same arithmetic layoutModulatorDock() does, against an arbitrary dock height: the
            // rack starts one inset above the anchor card's top and ends at its own bottom gap.
            const int dockHeight = 270;
            const int cardTop = dockHeight - Constants::modulatorCardBottomGap - cardHeight;
            const int rackHeight = (dockHeight - Constants::modulatorRackBottomGap)
                                 - (cardTop - Constants::modulatorRackInset);

            // The card is placed at the inset and the strip must fill the rest exactly, or the LFO's
            // bottom edge sits off the envelope's with nothing on screen saying by how much.
            expectEquals(rackHeight, Constants::modulatorRackInset + cardHeight + Constants::modulatorRackScrollStrip,
                         "the rack no longer holds the inset, the card and the scrollbar's strip, so "
                         "the two cards' top and bottom edges cannot be level");
        }

        beginTest("the authored generator height clears its derived floor");
        {
            // generatorMinHeight stopped being what the editor lays out against when the generator
            // went fixed-height, but it did not stop being true: below it the top row cannot hold the
            // tuning stack and the strip cannot hold a slot. This is what stops the authored number
            // being lowered past the point where the generator breaks.
            expect(generatorHeight() >= Constants::generatorMinHeight,
                   "authored generator height " + juce::String(generatorHeight())
                       + "px is below its derived floor of "
                       + juce::String(Constants::generatorMinHeight) + "px");
        }

        beginTest("the generator is the same height at every window size");
        {
            // The point of it being fixed. Swept below minHeight too: a programmatic setSize()
            // bypasses the resize constrainer, which governs user drags alone.
            for (int editorHeight = 0; editorHeight <= Constants::maxHeight; ++editorHeight)
            {
                const auto generator = Editor::generatorBoundsIn({ 0, 0, 1200, tabPanelHeightAt(editorHeight) },
                                                                  generatorHeight());

                expectEquals(generator.getHeight(), generatorHeight());
                expectEquals(generator.getY(), Constants::generatorMargin);
            }
        }

        beginTest("the tab area scrolls rather than cropping the generator");
        {
            // Below the threshold the panel is taller than the viewport, which is the viewport doing
            // its job; at and above it the panel is exactly the tab area. The generator's own height
            // never changes across that boundary -- only whether all of it is on screen.
            const int floorHeight = generatorHeight() + 2 * Constants::generatorMargin;

            for (int editorHeight = Constants::minHeight; editorHeight <= Constants::maxHeight; ++editorHeight)
            {
                const auto regions = Editor::verticalRegionsFor(editorHeight, Constants::modulatorPanelHeight);
                const auto panelHeight = tabPanelHeightAt(editorHeight);

                if (regions.tabArea < floorHeight)
                    expectEquals(panelHeight, floorHeight);
                else
                    expectEquals(panelHeight, regions.tabArea);
            }
        }

        beginTest("at the reference window size the tab area scrolls");
        {
            // The reason the height was authored above the tab area it gets at 1300x746: a viewport
            // that only ever fires in a 33px band between two window sizes is a viewport nobody sees.
            const auto regions = Editor::verticalRegionsFor(Constants::height, Constants::modulatorPanelHeight);

            expect(regions.tabArea < generatorHeight() + 2 * Constants::generatorMargin,
                   "tab area is " + juce::String(regions.tabArea)
                       + "px at the reference height, which the generator already fits inside");
        }

        beginTest("the assignment bar's chips fit the strip reserved for them");
        {
            const auto& barConfig = factory.getModulationBarConfig(ConfigKeys::ModulationBar);
            const auto& chipConfig = factory.getModulationChipConfig(ConfigKeys::ModulationChip);
            const auto& padding = factory.getEdgeConfig(*barConfig.getPaddingKey());

            const int chipHeight = chipConfig.getFixedHeight().value_or(0);
            const int stack = padding.getTop() + chipHeight + padding.getBottom();

            // Not a margin-of-safety check, for the reason the dock's own height case is not: at
            // exactly this height the chip's last row of pixels is the strip's last, and one pixel
            // less clips it with nothing to report the clipping.
            expect(stack <= Constants::modulatorAssignBarHeight,
                   "chip stack " + juce::String(stack) + "px exceeds modulatorAssignBarHeight "
                       + juce::String(Constants::modulatorAssignBarHeight) + "px");
        }

        beginTest("the keyboard strip takes its own height off the bottom");
        {
            const auto regions = Editor::verticalRegionsFor(Constants::height, Constants::modulatorPanelHeight);

            expectEquals(regions.keyboardStrip, Constants::keyboardStripHeight);
            expectEquals(regions.tabRow + regions.tabArea + regions.separator + regions.dock,
                         Constants::height - Constants::keyboardStripHeight);
        }

        beginTest("the dock keeps its bottom edge when minimized");
        {
            // The dock is taken off the BOTTOM, so a shorter dock keeps its bottom edge by the
            // layout's own shape rather than by a second rule agreeing with the config flag.
            const int minimizedDock = 20;

            const auto full = Editor::verticalRegionsFor(Constants::height, Constants::modulatorPanelHeight);
            const auto small = Editor::verticalRegionsFor(Constants::height, minimizedDock);

            expectEquals(small.dock, minimizedDock);
            expectEquals(small.tabArea - full.tabArea, Constants::modulatorPanelHeight - minimizedDock);

            // Both docks end at the same line: the editor's bottom, less the keyboard strip.
            expectEquals(Constants::height - small.keyboardStrip,
                         Constants::height - full.keyboardStrip);
        }

        beginTest("a minimized panel keeps the child it was told to keep");
        {
            PanelComponent panel(ConfigKeys::ModulationPanel);
            panel.setBounds(0, 0, 400, Constants::modulatorPanelHeight);

            juce::Component kept, other;
            panel.addAndMakeVisible(kept);
            panel.addAndMakeVisible(other);
            const int top = panel.getContentTop();
            kept.setBounds(0, top, 400, Constants::modulatorAssignBarHeight);
            other.setBounds(0, top + Constants::modulatorAssignBarHeight, 400, 100);
            panel.setKeptWhenMinimized(&kept, Constants::modulatorAssignBarHeight);

            panel.minimize();
            expect(kept.isVisible());
            expect(! other.isVisible());
            expectEquals(panel.getHeight(), top + Constants::modulatorAssignBarHeight);
            expectEquals(panel.getEffectiveHeight(Constants::modulatorPanelHeight), top + Constants::modulatorAssignBarHeight);

            panel.minimize();
            expect(kept.isVisible());
            expect(other.isVisible());
            expectEquals(panel.getEffectiveHeight(Constants::modulatorPanelHeight), Constants::modulatorPanelHeight);
        }

        beginTest("no two regions overlap, at every height");
        {
            // A suite of single-component renders cannot see a composition, which is how a 26px panel
            // overlap and a 30px dead strip once shipped green. This is the arithmetic version of
            // that guard.
            for (int editorHeight = Constants::minHeight; editorHeight <= Constants::maxHeight; ++editorHeight)
            {
                const auto regions = Editor::verticalRegionsFor(editorHeight, Constants::modulatorPanelHeight);

                expect(regions.tabArea > 0, "no tab area at editor height " + juce::String(editorHeight));
                expectEquals(regions.tabRow + regions.tabArea + regions.separator
                                 + regions.dock + regions.keyboardStrip,
                             editorHeight);
            }
        }

        beginTest("construction alone leaves the generate tab laid out");
        {
            // The editor's constructor calls setSize() once, and the host then assigns that same
            // restored size -- which changes no bounds and fires no second resized(). So the one
            // layout pass an editor is guaranteed is the one inside its own constructor, and
            // anything wired after it is wired too late.
            //
            // Until 2026-09-10 the tab viewport's viewed component was set after that setSize(), so
            // layOutContent() had nothing to lay out, the generate panel stayed 0x0, and the whole
            // generate tab rendered empty in the real plugin. Every screenshot passed, because the
            // harness forces a layout.
            auto& settings = UserSettingsManager::getInstance();
            settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

            const int savedWidth = settings.getEditorWidth();
            const int savedHeight = settings.getEditorHeight();

            {
                AddictiveAudioProcessor processor;
                AddictiveAudioProcessorEditor editor(processor);

                auto* generator = findGeneratorIn(editor);

                expect(generator != nullptr, "no OvertoneComponent in the editor's tree");

                if (generator != nullptr)
                {
                    expect(generator->getWidth() > 0 && generator->getHeight() > 0,
                           "generator is " + generator->getBounds().toString()
                               + " after construction");
                    expectEquals(generator->getHeight(), generatorHeight());
                }
            }

            settings.setEditorWidth(savedWidth);
            settings.setEditorHeight(savedHeight);
            settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
        }

        beginTest("after a resize the header and tab area still take clicks");
        {
            // The first resize once turned the two mouse-transparent navigation regions into click
            // catchers over the header and the tab area, so every control there went deaf.
            auto& settings = UserSettingsManager::getInstance();
            settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

            const int savedWidth = settings.getEditorWidth();
            const int savedHeight = settings.getEditorHeight();

            {
                AddictiveAudioProcessor processor;
                AddictiveAudioProcessorEditor editor(processor);

                // getComponentAt() finds nothing in an invisible component, and a host shows its editor.
                editor.setVisible(true);
                editor.setSize(Constants::width + 200, Constants::height);
                editor.setSize(Constants::width, Constants::height);

                const juce::Point<int> points[] = {
                    { Constants::tabButtonWidth / 2, Constants::headerHeight / 2 },
                    { editor.getWidth() / 2, Constants::headerHeight + 40 },
                };

                for (const auto point : points)
                    expect(dynamic_cast<NavigationRegionComponent*>(editor.getComponentAt(point)) == nullptr,
                           "a navigation region takes the click at " + point.toString());
            }

            settings.setEditorWidth(savedWidth);
            settings.setEditorHeight(savedHeight);
            settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
        }

        // A reported bug: after a removal the cables stayed drawn and the '+' kept the removed generator's gap.
        beginTest("removing a generator drops its cables and lifts the '+'");
        {
            auto& settings = UserSettingsManager::getInstance();
            settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

            const int savedWidth = settings.getEditorWidth();
            const int savedHeight = settings.getEditorHeight();

            {
                AddictiveAudioProcessor processor;
                auto& roster = processor.getGeneratorRoster();

                AddictiveAudioProcessorEditor editor(processor);
                editor.setVisible(true);
                editor.setSize(Constants::width, Constants::height);

                const auto tick = [&editor]
                {
                    for (int pass = 0; pass < 8; ++pass)
                        editor.domainStateWatcher.timerCallback();
                };

                auto& list = *editor.generatorList;
                GeneratorAddSlotComponent* addSlot = nullptr;

                for (auto* child : list.getChildren())
                    if (auto* slot = dynamic_cast<GeneratorAddSlotComponent*>(child))
                        addSlot = slot;

                expect(addSlot != nullptr, "the list holds no '+'");
                jassert(addSlot != nullptr);

                // Added from the '+' and removed through the confirm, as a user does it.
                addSlot->onTypeChosen(GeneratorRoster::Type::Overtone);
                tick();

                const int added = 1;
                expect(roster.contains(added), "the '+' added no generator");
                expect(editor.routingStrip->nodePosition(added).has_value(), "the added generator has no output node");

                editor.generateViewport->setViewPosition(0, editor.generateViewport->getViewedComponent()->getHeight());
                tick();

                editor.requestGeneratorRemoval(added);
                expect(editor.generatorRemoveConfirm != nullptr, "the removal asked nothing");

                if (editor.generatorRemoveConfirm != nullptr)
                    editor.generatorRemoveConfirm->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));

                tick();

                expect(! editor.routingStrip->nodePosition(added).has_value(), "the removed generator still has an output node");
                expect(roster.getCables().slotsOf(added).empty(), "the removed generator still has cables");

                expect(! roster.contains(added), "the confirm removed nothing");
                expect(addSlot->isVisible(), "the '+' is not showing");
                // The '+' is its square centred in its row, so its row's top is measured back from the square.
                const auto& listConfig = ConfigFactory::getInstance().getGeneratorListConfig(ConfigKeys::GeneratorList);

                expectEquals(addSlot->getY() - (listConfig.getAddSlotHeight() - addSlot->getHeight()) / 2,
                             list.generatorAt(0).getBottom() + listConfig.getGeneratorGap());

                expectEquals(list.getHeight(), list.getRequiredHeight());
            }

            settings.setEditorWidth(savedWidth);
            settings.setEditorHeight(savedHeight);
            settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
        }

        // A reported bug: the output nodes were drawn half under the cards and clipped by the strip's edge.
        beginTest("every output node lies wholly right of its card and inside the routing strip");
        {
            auto& settings = UserSettingsManager::getInstance();
            settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

            const int savedWidth = settings.getEditorWidth();
            const int savedHeight = settings.getEditorHeight();

            {
                AddictiveAudioProcessor processor;
                processor.getGeneratorRoster().add(GeneratorRoster::Type::Overtone);

                AddictiveAudioProcessorEditor editor(processor);
                editor.setVisible(true);
                editor.setSize(Constants::width, Constants::height);

                for (int pass = 0; pass < 8; ++pass)
                    editor.domainStateWatcher.timerCallback();

                const float radius = 0.5f * (float) ConfigFactory::getInstance()
                                                       .getRoutingStripConfig(ConfigKeys::RoutingStrip).getNodeSize();

                for (const int generator : processor.getGeneratorRoster().getHeld())
                {
                    const auto node = editor.routingStrip->nodePosition(generator);
                    auto* card = editor.generatorList->generatorFor(generator);

                    expect(node.has_value() && card != nullptr, "generator " + juce::String(generator + 1) + " has no node");

                    if (! node.has_value() || card == nullptr)
                        continue;

                    const auto area = editor.routingStrip->getLocalArea(card, card->getLocalBounds());

                    expect(node->x - radius >= (float) area.getRight(), "the node overlaps its card");
                    expect(node->x - radius >= 0.0f, "the strip clips the node");
                }
            }

            settings.setEditorWidth(savedWidth);
            settings.setEditorHeight(savedHeight);
            settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
        }

        // A reported bug: a generator's 'X' crashed the plugin, because the panel's own close deleted a generator the list owns.
        beginTest("a generator's close button removes it through the confirm");
        {
            auto& settings = UserSettingsManager::getInstance();
            settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

            const int savedWidth = settings.getEditorWidth();
            const int savedHeight = settings.getEditorHeight();

            {
                AddictiveAudioProcessor processor;
                auto& roster = processor.getGeneratorRoster();

                AddictiveAudioProcessorEditor editor(processor);
                editor.setVisible(true);
                editor.setSize(Constants::width, Constants::height);

                const auto tick = [&editor]
                {
                    for (int pass = 0; pass < 8; ++pass)
                        editor.domainStateWatcher.timerCallback();
                };

                const int added = roster.add(GeneratorRoster::Type::Overtone);
                tick();

                auto& list = *editor.generatorList;
                auto& closed = list.generatorAt(added);
                auto* header = closed.getHeader();

                expect(header != nullptr && header->onClose != nullptr, "the generator has no close button");
                jassert(header != nullptr && header->onClose != nullptr);

                header->onClose();
                expect(editor.generatorRemoveConfirm != nullptr, "the close button asked nothing");

                if (editor.generatorRemoveConfirm != nullptr)
                    editor.generatorRemoveConfirm->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));

                tick();

                expect(! roster.contains(added), "the close button removed nothing");
                expect(closed.getParentComponent() == &list, "the close button took the generator out of the list");
                expect(! closed.isVisible(), "the removed generator still shows");

                // The last generator cannot go, so its close button asks nothing, as its disabled menu item does.
                list.generatorAt(0).getHeader()->onClose();

                expect(editor.generatorRemoveConfirm == nullptr || editor.generatorRemoveConfirm->getParentComponent() == nullptr,
                       "the last generator's close button asked");
                expect(roster.contains(0), "the last generator went");
                expect(list.generatorAt(0).getParentComponent() == &list, "the last generator left the list");
            }

            settings.setEditorWidth(savedWidth);
            settings.setEditorHeight(savedHeight);
            settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
        }
    }

private:
    using Editor = AddictiveAudioProcessorEditor;

    /** The first OvertoneComponent anywhere under `root`, or nullptr. The editor exposes none. */
    static OvertoneComponent* findGeneratorIn(juce::Component& root)
    {
        for (auto* child : root.getChildren())
        {
            if (auto* generator = dynamic_cast<OvertoneComponent*>(child))
                return generator;

            if (auto* found = findGeneratorIn(*child))
                return found;
        }

        return nullptr;
    }

    /** The generator's authored height, read from the panel config the editor reads. */
    static int generatorHeight()
    {
        return ConfigFactory::getInstance()
            .getPanelConfig(ConfigKeys::OscillatorPanel).getFixedHeight().value_or(0);
    }

    /** The height the tab viewport gives its panel at `editorHeight`, dock unminimized. */
    static int tabPanelHeightAt(const int editorHeight)
    {
        const auto regions = Editor::verticalRegionsFor(editorHeight, Constants::modulatorPanelHeight);

        return ViewportVerticalComponent::contentHeightFor(regions.tabArea,
                                                           generatorHeight() + 2 * Constants::generatorMargin);
    }
};

static EditorLayoutTests editorLayoutTests;
