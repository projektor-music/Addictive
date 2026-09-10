/*
  ==============================================================================

    EditorLayoutTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Generate/Overtone/OvertoneConfig.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Modulation/Ahdsr/AhdsrConfig.h"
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

            const int stack = headerStrip
                            + Constants::modulatorAssignBarHeight
                            + Constants::ahdsrCardOffsetY
                            + factory.getAhdsrConfig(ConfigKeys::Ahdsr).getFixedHeight().value_or(0);

            // Not a margin-of-safety check: at exactly this height the card's last row of pixels is
            // the dock's last row, and one pixel less clips it with nothing to report the clipping.
            expect(stack <= Constants::modulatorPanelHeight,
                   "dock stack " + juce::String(stack) + "px exceeds modulatorPanelHeight "
                       + juce::String(Constants::modulatorPanelHeight) + "px");
        }

        beginTest("there is no dead band at any height");
        {
            // The finding, pinned. Until 2026-09-06 the generator was offset 25 from its panel's top
            // and 150 shorter than it, leaving a CONSTANT 125px of nothing beneath it at every window
            // height. What is asserted is that the space below the generator is one margin and stays
            // one margin, whatever the window does.
            for (int editorHeight = Constants::minHeight; editorHeight <= Constants::maxHeight; ++editorHeight)
            {
                const auto panelHeight = tabPanelHeightAt(editorHeight);
                const auto generator = Editor::generatorBoundsIn({ 0, 0, 1200, panelHeight });

                expectEquals(panelHeight - generator.getBottom(), Constants::generatorMargin);
                expectEquals(generator.getY(), Constants::generatorMargin);
            }
        }

        beginTest("the generator grows with the window");
        {
            // Well above the floor at both heights, so the viewport is filling rather than scrolling
            // and every pixel the window gains reaches the generator.
            const int shorter = Constants::height;
            const int taller  = Constants::height + 200;

            const int shortGenerator = Editor::generatorBoundsIn({ 0, 0, 1200, tabPanelHeightAt(shorter) }).getHeight();
            const int tallGenerator  = Editor::generatorBoundsIn({ 0, 0, 1200, tabPanelHeightAt(taller) }).getHeight();

            expectEquals(tallGenerator - shortGenerator, 200);
        }

        beginTest("the generator never renders below its floor");
        {
            // Swept below minHeight too: a programmatic setSize() bypasses the resize constrainer,
            // which governs user drags alone, and this is what makes that safe.
            for (int editorHeight = 0; editorHeight <= Constants::maxHeight; ++editorHeight)
            {
                const auto generator = Editor::generatorBoundsIn({ 0, 0, 1200, tabPanelHeightAt(editorHeight) });

                expect(generator.getHeight() >= Constants::generatorMinHeight,
                       "generator is " + juce::String(generator.getHeight()) + "px at editor height "
                           + juce::String(editorHeight));
            }
        }

        beginTest("the keyboard strip is reserved and empty");
        {
            // Reserved the way the dock's assign bar is: taken now, drawn into by nothing, so that
            // nothing above it shifts when the keyboard arrives.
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

            // Both docks end at the same line: the editor's bottom, less the reserved strip.
            expectEquals(Constants::height - small.keyboardStrip,
                         Constants::height - full.keyboardStrip);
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
                    expect(generator->getHeight() >= Constants::generatorMinHeight,
                           "generator is " + juce::String(generator->getHeight())
                               + "px, below its floor");
                }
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

    /** The height the tab viewport gives its panel at `editorHeight`, dock unminimized. */
    static int tabPanelHeightAt(const int editorHeight)
    {
        const auto regions = Editor::verticalRegionsFor(editorHeight, Constants::modulatorPanelHeight);

        return ViewportVerticalComponent::contentHeightFor(regions.tabArea,
                                                           Constants::generatorMinHeight
                                                               + 2 * Constants::generatorMargin);
    }
};

static EditorLayoutTests editorLayoutTests;
