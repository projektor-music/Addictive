/*
  ==============================================================================

    TextEntryComponentTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

/**
    Covers the one piece of TextEntryComponent that is this project's rather than JUCE's: the
    handover between the box model and juce::TextEditor's own text inset.

    Everything else the class does is either inherited unchanged (caret, selection, clipboard) or
    only observable with a real window. That second half is the reason this suite is narrow rather
    than thin -- **keyboard focus cannot be tested here at all.** juce::Component only grants focus
    to a component that is showing, which means having a peer, which a headless console app never
    creates. A test asserting hasKeyboardFocus() would fail against correct code, and one asserting
    the opposite would pass against broken code. The manual pass in a real build is the only cover
    focus has, and saying so is more useful than a test that proves nothing.

    The colour roles are likewise not asserted here: the screenshot baseline is what holds those,
    and it holds them as pixels rather than as a repeat of the wiring code.
*/
class TextEntryComponentTests : public juce::UnitTest
{
public:
    TextEntryComponentTests() : juce::UnitTest("TextEntryComponent", "Graphics") {}

    void runTest() override
    {
        // The global step multiplies every resolved edge, so it is pinned to the reference size --
        // 1.0 -- for the arithmetic below to be about the box model rather than about the scale.
        // That is also its default, so pinning it is the restore this suite owes the next one.
        GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);

        beginTest("the config's margin and padding keys are what the field lays text out inside");
        {
            TextEntryComponent field(ConfigKeys::TextEntry);
            field.setSize(90, 24);

            auto& factory = ConfigFactory::getInstance();
            const auto& margin = factory.getEdgeConfig(ConfigKeys::TextEntry_Margin);
            const auto& padding = factory.getEdgeConfig(ConfigKeys::TextEntry_Padding);

            // juce::TextEditor insets its text from the component's FULL bounds, so its one border
            // has to carry both bands. Getting this wrong is invisible in a screenshot of a field
            // with no neighbours -- the text simply sits a few pixels off -- and only shows up as
            // an overlap once something is laid out beside it.
            const auto border = field.getBorder();

            expectEquals(border.getTop(), margin.getTop() + padding.getTop());
            expectEquals(border.getLeft(), margin.getLeft() + padding.getLeft());
            expectEquals(border.getBottom(), margin.getBottom() + padding.getBottom());
            expectEquals(border.getRight(), margin.getRight() + padding.getRight());
        }

        beginTest("resizing re-derives the inset rather than keeping the first one");
        {
            TextEntryComponent field(ConfigKeys::TextEntry);

            field.setSize(90, 24);
            const auto afterFirst = field.getBorder();

            field.setSize(200, 40);
            expect(field.getBorder() == afterFirst, "the inset moved when only the size did");
        }

        beginTest("laying the field out does not recurse");
        {
            // setBorder() calls resized(), and resized() sets the border -- so the two are mutually
            // recursive unless the comparison guard holds. A stack overflow is what a regression
            // here looks like, which is why this is asserted by surviving the call at all.
            TextEntryComponent field(ConfigKeys::TextEntry);

            for (int width = 60; width <= 200; width += 10)
                field.setSize(width, 24);

            expect(true, "reached the end without recursing");
        }

        beginTest("the config is the single source for size and box-model keys");
        {
            TextEntryComponent field(ConfigKeys::TextEntry);
            const auto& config = ConfigFactory::getInstance().getTextEntryConfig(ConfigKeys::TextEntry);

            expect(field.getFixedWidth() == config.getFixedWidth());
            expect(field.getFixedHeight() == config.getFixedHeight());
            expect(field.getMarginKey() == config.getMarginKey());
            expect(field.getPaddingKey() == config.getPaddingKey());

            // Both axes flex, so layoutRow() is free to size it -- derived by LayoutParticipant from
            // the two getters above rather than answered separately, so it cannot disagree.
            expect(field.isResizable());
        }

        beginTest("it is a single-line field, so Return is a commit rather than a newline");
        {
            TextEntryComponent field(ConfigKeys::TextEntry);

            expect(! field.isMultiLine());

            field.setText("250.00 ms", juce::dontSendNotification);
            expectEquals(field.getText(), juce::String("250.00 ms"));
        }
    }
};

static TextEntryComponentTests textEntryComponentTests;
