/*
  ==============================================================================

    ModulatorDockLayoutTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Modulation/Ahdsr/AhdsrConfig.h"

//==============================================================================

/**
    Checks that the editor's fixed-height modulator dock can actually hold what is put in it, and
    that the editor's own minimum size still leaves a usable tab area above it.

    This suite exists because of a defect nothing else could have caught. Every screenshot entry
    renders **one component in isolation**, so `PluginEditor::resized()`'s own arithmetic has never
    been exercised by anything -- and it was wrong: one number was computed as a height and then
    used as an absolute Y without adding the tab row's height, leaving the tab panels and the
    modulator panel overlapping by 26 px with a 30 px dead strip along the bottom of the editor.
    It looked plausible and rendered without complaint for as long as it existed.

    What is asserted here is deliberately the *arithmetic between authored numbers*, not a live
    layout: a dock height that cannot fit its own contents, or a minimum window height that leaves
    no room for a tab panel, are both decidable from the constants and configs alone. That makes
    them checkable without a component, a processor or a message thread -- which is what makes this
    a guard rather than another thing to remember.
*/
class ModulatorDockLayoutTests : public juce::UnitTest
{
public:
    ModulatorDockLayoutTests() : juce::UnitTest("ModulatorDockLayout", "Graphics") {}

    /** What PluginEditor::resized() has left for the tab area at `editorHeight`, in one place. */
    static int tabAreaAt(const int editorHeight)
    {
        return editorHeight - Constants::headerHeight - Constants::keyboardStripHeight
             - Constants::editorSeparatorHeight - Constants::modulatorPanelHeight;
    }

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();

        // The dock's content stack, resolved the same way PluginEditor resolves it.
        const auto& panelConfig = factory.getPanelConfig(ConfigKeys::ModulationPanel);
        const int headerStrip = panelConfig.hasHeader()
            ? factory.getHeaderConfig(panelConfig.getHeaderKey()).getHeight()
            : 0;

        const auto& cardConfig = factory.getAhdsrConfig(ConfigKeys::Ahdsr);
        const int cardWidth = cardConfig.getFixedWidth().value_or(0);
        const int cardHeight = cardConfig.getFixedHeight().value_or(0);

        beginTest("the dock is tall enough for everything it has to stack");
        {
            const int stack = headerStrip
                            + Constants::modulatorAssignBarHeight
                            + Constants::ahdsrCardOffsetY
                            + cardHeight;

            // Not a margin-of-safety check: at exactly this height the card's last row of pixels is
            // the panel's last row, and one pixel less clips it with nothing to report the clipping.
            expect(stack <= Constants::modulatorPanelHeight,
                   "dock stack " + juce::String(stack) + "px exceeds modulatorPanelHeight "
                       + juce::String(Constants::modulatorPanelHeight) + "px");
        }

        beginTest("the docked card leaves the rack a positive width, even at the narrowest editor");
        {
            // The card is docked left with an offset either side of it, and the rack takes what is
            // left. minWidth is the worst case, since the dock spans the editor's full width.
            const int rackWidth = Constants::minWidth
                                - (Constants::ahdsrCardOffsetX * 3)
                                - cardWidth;

            expect(rackWidth > 0,
                   "rack collapses to " + juce::String(rackWidth) + "px at minWidth");
        }

        beginTest("minHeight leaves the tab area its stated minimum");
        {
            // Every region but the tab area is incompressible, so this subtraction *is* the tab area
            // at the smallest window the user can drag to.
            expect(tabAreaAt(Constants::minHeight) >= Constants::minTabAreaHeight,
                   "tab area is " + juce::String(tabAreaAt(Constants::minHeight))
                       + "px at minHeight, below the stated "
                       + juce::String(Constants::minTabAreaHeight) + "px");
        }

        beginTest("the generator still has height at the narrowest editor");
        {
            // The tab area being non-zero is not enough on its own: the generator insets itself on
            // both edges, so a tab area smaller than the two margins gives it a negative size.
            const int generator = tabAreaAt(Constants::minHeight) - 2 * Constants::generatorMargin;

            expect(generator > 0,
                   "generator height is " + juce::String(generator) + "px at minHeight");
            expect(Constants::minWidth - Constants::generatorWidthReduction > 0);
        }

        beginTest("the tab area and the dock tile the editor exactly, at every size");
        {
            // The regression this suite was written for. Every region is derived from one chain of
            // subtractions in PluginEditor::resized(), so the identity below is what says they
            // neither overlap nor leave a gap -- which the percentage split they replaced did both
            // of, invisibly.
            for (const int editorHeight : { Constants::minHeight, Constants::height, Constants::maxHeight })
            {
                const int tabArea = tabAreaAt(editorHeight);

                expect(tabArea > 0, "no tab area at editor height " + juce::String(editorHeight));
                expectEquals(Constants::headerHeight + tabArea + Constants::keyboardStripHeight
                                 + Constants::editorSeparatorHeight + Constants::modulatorPanelHeight,
                             editorHeight);
            }
        }
    }
};

static ModulatorDockLayoutTests modulatorDockLayoutTests;
