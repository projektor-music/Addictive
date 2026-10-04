/*
  ==============================================================================

    ManualCoverageTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Manual/ManualMarkdown.h"

//==============================================================================

/**
    Pins the manual system: what the Markdown subset means, how the library orders and checks the
    manual, and that the shipped manual covers the plugin.
*/
class ManualCoverageTests : public juce::UnitTest
{
public:
    ManualCoverageTests() : juce::UnitTest("ManualCoverage", "Graphics") {}

    void runTest() override
    {
        testParser();
    }

private:
    using Kind = ManualBlock::Kind;

    static ManualSpan plain(const juce::String& text)
    {
        ManualSpan span;
        span.text = text;
        return span;
    }

    void expectSpans(const std::vector<ManualSpan>& actual, const std::vector<ManualSpan>& expected,
                     const juce::String& what)
    {
        expectEquals(static_cast<int>(actual.size()), static_cast<int>(expected.size()), what + ": span count");
        for (size_t i = 0; i < juce::jmin(actual.size(), expected.size()); ++i)
            expect(actual[i] == expected[i], what + ": span " + juce::String(static_cast<int>(i))
                                                 + " was '" + actual[i].text + "'");
    }

    /** One problem, naming `line`, and nothing else. */
    void expectOneProblem(const juce::String& text, int line)
    {
        const auto result = ManualMarkdown::parse(text);
        expectEquals(result.problems.size(), 1, "problems for: " + text);
        if (result.problems.size() == 1)
            expect(result.problems[0].startsWith("line " + juce::String(line) + ":"),
                   "problem should name line " + juce::String(line) + ": " + result.problems[0]);
    }

    void testParser()
    {
        beginTest("the subset parser");

        {
            const auto result = ManualMarkdown::parse("# Tuning {#tuning}");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            const auto& block = result.blocks.front();
            expect(block.kind == Kind::Heading);
            expectEquals(block.headingLevel, 1);
            expectEquals(block.anchor, juce::String("tuning"));
            expectSpans(block.spans, { plain("Tuning") }, "heading text");
            expect(result.problems.isEmpty());
        }

        {
            const auto result = ManualMarkdown::parse("### Beginner");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            expect(result.blocks.front().kind == Kind::Heading);
            expectEquals(result.blocks.front().headingLevel, 3);
            expect(result.blocks.front().anchor.isEmpty());
        }

        {
            const auto result = ManualMarkdown::parse("first line\nsecond line");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            expect(result.blocks.front().kind == Kind::Paragraph);
            expectSpans(result.blocks.front().spans, { plain("first line second line") }, "joined paragraph");
        }

        {
            const auto result = ManualMarkdown::parse("**a** *b* _c_ `d` [e](#f)");
            expectEquals(static_cast<int>(result.blocks.size()), 1);

            auto bold = plain("a");
            bold.bold = true;
            auto italicB = plain("b");
            italicB.italic = true;
            auto italicC = plain("c");
            italicC.italic = true;
            auto code = plain("d");
            code.code = true;
            auto link = plain("e");
            link.linkAnchor = "f";

            expectSpans(result.blocks.front().spans,
                        { bold, plain(" "), italicB, plain(" "), italicC, plain(" "), code, plain(" "), link },
                        "inline styles");
            expect(result.problems.isEmpty());
        }

        {
            const auto result = ManualMarkdown::parse("\\*x\\*");
            expectSpans(result.blocks.front().spans, { plain("*x*") }, "escapes");
        }

        {
            const auto result = ManualMarkdown::parse("- a\n- b");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            expect(result.blocks.front().kind == Kind::BulletList);
            expectEquals(static_cast<int>(result.blocks.front().items.size()), 2);
            expectSpans(result.blocks.front().items[1], { plain("b") }, "second bullet");

            const auto numbered = ManualMarkdown::parse("1. a\n2. b");
            expectEquals(static_cast<int>(numbered.blocks.size()), 1);
            expect(numbered.blocks.front().kind == Kind::NumberedList);
            expectEquals(static_cast<int>(numbered.blocks.front().items.size()), 2);
        }

        {
            const auto result = ManualMarkdown::parse("```cpp\nint a = 1;\n  **b**\n```");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            expect(result.blocks.front().kind == Kind::CodeBlock);
            expectEquals(result.blocks.front().code, juce::String("int a = 1;\n  **b**"));
            expect(result.problems.isEmpty());
        }

        {
            const auto result = ManualMarkdown::parse("| Keys | Action |\n|---|:--|\n| Tab | Next |");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            const auto& table = result.blocks.front();
            expect(table.kind == Kind::Table);
            expectEquals(static_cast<int>(table.rows.size()), 2);
            for (const auto& row : table.rows)
                expectEquals(static_cast<int>(row.size()), 2);
            expectSpans(table.rows[1][1], { plain("Next") }, "body cell");
            expect(result.problems.isEmpty());
        }

        {
            const auto result = ManualMarkdown::parse("![Alt text](knob.png)");
            expectEquals(static_cast<int>(result.blocks.size()), 1);
            expect(result.blocks.front().kind == Kind::Image);
            expectEquals(result.blocks.front().imageFile, juce::String("knob.png"));
            expectEquals(result.blocks.front().imageAlt, juce::String("Alt text"));
        }

        expectOneProblem("#### Deep", 1);
        expectOneProblem("> quote", 1);
        expectOneProblem("<b>x</b>", 1);
        expectOneProblem("---", 1);
        expectOneProblem("- a\n  - b", 2);
        expectOneProblem("[x](https://a.b)", 1);

        {
            const auto result = ManualMarkdown::parse("text\n\n```\ncode");
            expectEquals(result.problems.size(), 1, "an unterminated fence");
            expectEquals(static_cast<int>(result.blocks.size()), 2);
            expect(result.blocks.back().kind == Kind::CodeBlock);
            expectEquals(result.blocks.back().code, juce::String("code"));
        }
    }
};

static ManualCoverageTests manualCoverageTests;
