/*
  ==============================================================================

    ManualCoverageTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/UserSettingsManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Navigation/Navigable.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Manual/ManualLibrary.h"
#include "Manual/ManualMarkdown.h"
#include "Manual/ManualModeController.h"
#include "Manual/ManualModeOverlayComponent.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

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
        testLibrary();
        testShippedManual();
        testLiveTree();
        testComponentBeneath();
        testToggle();
        testCoverage();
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

    /** The problems `files` loads with, as one library would report them. */
    static juce::StringArray problemsFor(const std::map<juce::String, juce::String>& files)
    {
        ManualLibrary library;
        library.loadFromStrings(files);
        return library.getProblems();
    }

    /** A manual of one file whose text is `text`, so a case only writes what it tests. */
    static std::map<juce::String, juce::String> oneChapter(const juce::String& text)
    {
        return { { "contents.md", "- a.md" }, { "a.md", text } };
    }

    void expectProblemCount(const std::map<juce::String, juce::String>& files, int count, const juce::String& what)
    {
        const auto problems = problemsFor(files);
        expectEquals(problems.size(), count, what + ": " + problems.joinIntoString(" | "));
    }

    void testLibrary()
    {
        beginTest("the library");

        const juce::String chapterA = "# A {#a}\n\n### Beginner\n\nAbout a.\n";
        const juce::String chapterB = "# B {#b}\n\n### Beginner\n\nAbout b.\n\n"
                                      "## Entry {#b.entry}\n\n### Expert\n\nOnly experts.\n";

        {
            ManualLibrary library;
            library.loadFromStrings({ { "contents.md", "- a.md\n  - b.md" }, { "a.md", chapterA }, { "b.md", chapterB } });
            expect(library.getProblems().isEmpty(), library.getProblems().joinIntoString(" | "));

            const auto& chapters = library.getChapters();
            expectEquals(static_cast<int>(chapters.size()), 2);
            if (chapters.size() == 2)
            {
                expectEquals(chapters[0].fileName, juce::String("a.md"));
                expectEquals(chapters[0].depth, 0);
                expectEquals(chapters[1].fileName, juce::String("b.md"));
                expectEquals(chapters[1].depth, 1);
            }

            expect(! library.isDocumented("b.entry", ManualLevel::Beginner));
            expect(! library.isDocumented("b.entry", ManualLevel::Advanced));
            expect(library.isDocumented("b.entry", ManualLevel::Expert));

            expect(library.find("b.entry") != nullptr);
            if (const auto* entry = library.find("b.entry"))
                expectEquals(entry->chapterAnchor, juce::String("b"));
            expect(library.find("missing") == nullptr);
        }

        {
            ManualLibrary library;
            library.loadFromStrings(oneChapter("# A {#a}\n\n### Beginner\n\nIntro.\n\n"
                                               "## Entry {#a.entry}\n\n### Beginner\n\nFirst.\n\n### Expert\n\nLast.\n"));
            const auto* entry = library.find("a.entry");
            expect(entry != nullptr);
            if (entry != nullptr)
            {
                const auto blocks = ManualLibrary::render(*entry, ManualLevel::Expert);
                expectEquals(static_cast<int>(blocks.size()), 3);
                if (blocks.size() == 3)
                {
                    expect(blocks[0].kind == ManualBlock::Kind::Heading);
                    expectEquals(blocks[0].headingLevel, 2);
                    expectEquals(blocks[0].anchor, juce::String("a.entry"));
                    expectEquals(blocks[1].spans.front().text, juce::String("First."));
                    expectEquals(blocks[2].spans.front().text, juce::String("Last."));
                }
            }
        }

        expectProblemCount(oneChapter("# A {#a}\n\n## E {#a.e}\n\n### Advanced\n\nX.\n\n### Beginner\n\nY.\n"), 1,
                           "bands out of order");

        expectProblemCount({ { "contents.md", "- a.md\n- b.md" },
                             { "a.md", "# A {#a}\n\n### Beginner\n\nX.\n\n## E {#same}\n\n### Beginner\n\nY.\n" },
                             { "b.md", "# B {#b}\n\n### Beginner\n\nX.\n\n## E {#same}\n\n### Beginner\n\nY.\n" } },
                           1, "a repeated anchor");

        expectProblemCount({ { "contents.md", "- a.md" }, { "a.md", chapterA }, { "b.md", "# B {#b}\n\n### Beginner\n\nX.\n" } },
                           1, "a file missing from contents.md");

        expectProblemCount({ { "contents.md", "- a.md\n- nowhere.md" }, { "a.md", chapterA } }, 1,
                           "a contents line naming no file");

        expectProblemCount(oneChapter("## Not a chapter {#a}\n\n### Beginner\n\nX.\n"), 1,
                           "a file not opening with a chapter heading");

        expectProblemCount(oneChapter("# A {#a}\n\n### Beginner\n\nX.\n\n## No anchor\n\n### Beginner\n\nY.\n"), 1,
                           "an entry heading without an anchor");

        expectProblemCount(oneChapter("# A {#a}\n\n### Beginner\n\nX.\n\n## E {#a.e}\n\nStray.\n\n### Beginner\n\nY.\n"), 1,
                           "text before the first band");

        {
            const auto page = [](const juce::String& anchor)
            {
                return "# " + anchor + " {#" + anchor + "}\n\n### Beginner\n\nAbout " + anchor + ".\n\n"
                       "## Entry {#" + anchor + ".entry}\n\n### Beginner\n\nAn entry.\n";
            };

            ManualLibrary library;
            library.loadFromStrings({ { "contents.md", "- a.md\n  - b.md\n    - c.md\n  - d.md\n- e.md" },
                                      { "a.md", page("a") }, { "b.md", page("b") }, { "c.md", page("c") },
                                      { "d.md", page("d") }, { "e.md", page("e") } });

            const auto names = [](const std::vector<const ManualChapter*>& chapters)
            {
                juce::StringArray result;
                for (const auto* chapter : chapters)
                    result.add(chapter->fileName);
                return result.joinIntoString(",");
            };

            expectEquals(names(library.chaptersUnder("b")), juce::String("b.md,c.md"));
            expectEquals(names(library.chaptersUnder("c")), juce::String("c.md"));
            expectEquals(names(library.chaptersUnder("a")), juce::String("a.md,b.md,c.md,d.md"));
            expectEquals(names(library.chaptersUnder({})), juce::String("a.md,b.md,c.md,d.md,e.md"));
            expectEquals(names(library.chaptersUnder("missing")), juce::String("a.md,b.md,c.md,d.md,e.md"));
            expectEquals(names(library.chaptersUnder("b.entry")), juce::String("a.md,b.md,c.md,d.md,e.md"));

            juce::StringArray anchors;
            for (const auto& block : ManualLibrary::renderChapters(library.chaptersUnder("b"), ManualLevel::Beginner))
                if (block.anchor.isNotEmpty())
                    anchors.add(block.anchor);
            expectEquals(anchors.joinIntoString(","), juce::String("b,b.entry,c,c.entry"));
        }
    }

    void testShippedManual()
    {
        beginTest("the shipped manual");

        ManualLibrary library;
        library.loadFromBinaryData();
        expect(library.getProblems().isEmpty(), library.getProblems().joinIntoString(" | "));
        expect(! library.getChapters().empty());
    }

    /** Every descendant of `root`, hidden ones included, depth-first. */
    static void collectDescendants(juce::Component& root, std::vector<juce::Component*>& out)
    {
        for (auto* child : root.getChildren())
        {
            out.push_back(child);
            collectDescendants(*child, out);
        }
    }

    /** Runs `check` against a freshly built editor, restoring the saved window size afterwards. */
    void withEditor(const std::function<void(AddictiveAudioProcessor&, AddictiveAudioProcessorEditor&)>& check)
    {
        auto& settings = UserSettingsManager::getInstance();
        settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

        const int savedWidth = settings.getEditorWidth();
        const int savedHeight = settings.getEditorHeight();

        {
            AddictiveAudioProcessor processor;

            // One card of each type, so every card is in the live tree.
            processor.getModulatorRoster().add(ModulatorRoster::Type::Lfo);
            processor.getModulatorRoster().add(ModulatorRoster::Type::Envelope);
            processor.getModulatorRoster().add(ModulatorRoster::Type::ModWheel);

            AddictiveAudioProcessorEditor editor(processor);
            check(processor, editor);
        }

        settings.setEditorWidth(savedWidth);
        settings.setEditorHeight(savedHeight);
        settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
    }

    void testLiveTree()
    {
        beginTest("every element in a built editor has an anchor");

        withEditor([this](AddictiveAudioProcessor&, AddictiveAudioProcessorEditor& editor)
        {
            std::vector<juce::Component*> components;
            collectDescendants(editor, components);

            for (auto* component : components)
            {
                const auto* navigable = dynamic_cast<const Navigable*>(component);
                if (navigable == nullptr || navigable->getNavigationRole() != Navigable::Role::Leaf)
                    continue;

                expect(ManualAnchor::of(*component).isNotEmpty(),
                       "no anchor on \"" + component->getTitle() + "\" ("
                           + typeid(*component).name() + ")");
            }
        });

        beginTest("hand-written anchors are unique");

        const auto anchors = ManualAnchors::all();
        juce::StringArray unique(anchors);
        unique.removeDuplicates(false);
        expectEquals(unique.size(), anchors.size());
    }

    // A reported bug: a second click on the element whose entry showed reopened it rather than closing it.
    void testToggle()
    {
        beginTest("a click on the element whose entry shows closes it");

        withEditor([this](AddictiveAudioProcessor&, AddictiveAudioProcessorEditor& editor)
        {
            auto& manual = *editor.manualMode;
            manual.setArmed(true);

            manual.toggleEntryFor(*editor.keyboardStrip);
            expect(manual.isTooltipShowing(), "the first click showed nothing");

            manual.toggleEntryFor(*editor.keyboardStrip);
            expect(! manual.isTooltipShowing(), "the second click did not close the entry");

            manual.toggleEntryFor(*editor.keyboardStrip);
            manual.toggleEntryFor(*editor.generatePanel);
            expect(manual.isTooltipShowing(), "a click on another element closed the entry instead of moving it");

            manual.setArmed(false);
        });
    }

    void testComponentBeneath()
    {
        beginTest("the component beneath a point");

        const auto beneath = [](juce::Component& root, int x, int y, const juce::Component* excluded = nullptr)
        {
            return ManualModeOverlayComponent::componentBeneath(root, { x, y }, excluded);
        };

        juce::Component root, child, grandchild, sibling;
        root.setBounds(0, 0, 200, 200);
        child.setBounds(10, 10, 100, 100);
        grandchild.setBounds(10, 10, 20, 20);
        sibling.setBounds(150, 150, 40, 40);
        root.addAndMakeVisible(child);
        child.addAndMakeVisible(grandchild);
        root.addAndMakeVisible(sibling);

        expect(beneath(root, 25, 25) == &grandchild, "the deepest visible child");
        expect(beneath(root, 80, 80) == &child, "a child with nothing deeper under the point");
        expect(beneath(root, 5, 5) == &root, "the root where no child is");

        // A click-through layer covering everything, with one child of its own.
        juce::Component layer, layerChild;
        layer.setBounds(0, 0, 200, 200);
        layerChild.setBounds(150, 10, 20, 20);
        layer.addAndMakeVisible(layerChild);
        layer.setInterceptsMouseClicks(false, true);
        root.addAndMakeVisible(layer);

        expect(beneath(root, 25, 25) == &grandchild, "the child under a click-through layer");
        expect(beneath(root, 155, 15) == &layerChild, "the layer's own child");
        expect(beneath(root, 5, 5) == &root, "the layer's parent where the layer has nothing");

        layer.setVisible(false);

        child.setInterceptsMouseClicks(false, false);
        expect(beneath(root, 25, 25) == &root, "a child that takes no clicks, nor lets its children take any");
        child.setInterceptsMouseClicks(true, true);

        expect(beneath(root, 160, 160, &sibling) == &root, "the excluded child is skipped");

        grandchild.setVisible(false);
        expect(beneath(root, 25, 25) == &child, "nothing hidden");
    }

    void testCoverage()
    {
        beginTest("the shipped manual covers the plugin");

        ManualLibrary library;
        library.loadFromBinaryData();
        expect(library.getProblems().isEmpty(), library.getProblems().joinIntoString(" | "));

        const auto handWritten = ManualAnchors::all();
        for (const auto& anchor : handWritten)
            expect(library.find(anchor) != nullptr, "no entry for the hand-written anchor " + anchor);

        withEditor([this, &library, &handWritten](AddictiveAudioProcessor& processor, AddictiveAudioProcessorEditor& editor)
        {
            std::vector<juce::Component*> components;
            collectDescendants(editor, components);

            juce::StringArray missing;
            for (auto* component : components)
                if (const auto anchor = ManualAnchor::of(*component); anchor.isNotEmpty() && library.find(anchor) == nullptr)
                    missing.addIfNotAlreadyThere(anchor);

            for (const auto& anchor : missing)
                expect(false, "no entry for the on-screen anchor " + anchor);

            // An anchor nothing can produce is an orphan: a renamed control's stale entry.
            juce::StringArray known(handWritten);
            for (auto* parameter : processor.getParameters())
                if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter))
                    known.add(withId->getParameterID());
            for (const auto& declaration : DomainStateConfigs::createEntryDeclarations())
                known.add(declaration.id);

            for (const auto& chapter : library.getChapters())
            {
                const auto check = [this, &known](const ManualEntry& entry)
                {
                    expect(known.contains(entry.anchor), "orphan anchor " + entry.anchor);

                    // isDocumentedAt() cannot see a missing middle band, so every band is read directly.
                    // Bands may stop early but never skip a level, since a reader at the skipped level
                    // would see nothing added and then find more one level up.
                    expect(! entry.bands[0].empty(), entry.anchor + " has no Beginner band");
                    for (int band = 1; band < manualLevelCount; ++band)
                        expect(entry.bands[(size_t) band].empty() || ! entry.bands[(size_t) band - 1].empty(),
                               entry.anchor + " has a " + manualLevelName(static_cast<ManualLevel>(band))
                                   + " band without the band below it");
                };

                check(chapter.overview);
                for (const auto& entry : chapter.entries)
                    check(entry);
            }
        });
    }
};

static ManualCoverageTests manualCoverageTests;
