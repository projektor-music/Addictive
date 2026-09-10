/*
  ==============================================================================

    EditorLayoutTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Generate/Overtone/OvertoneConfig.h"
#include "Modulation/Ahdsr/AhdsrConfig.h"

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
    }
};

static EditorLayoutTests editorLayoutTests;
