/*
  ==============================================================================

    MenuNodeTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuNode.h"

//==============================================================================

/**
    Covers the leaf-vs-folder rule and the flat-menu conversion.

    Small, but it is what compiles the header at all: `MenuNode` is header-only and, until the menu
    components consume it, nothing else would include it -- so a syntax error would sit undetected.

    Not covered, because the type deliberately does not enforce it: id uniqueness, and whether a
    folder's id is empty. Both are the consumer's business (see the header).
*/
class MenuNodeTests : public juce::UnitTest
{
public:
    MenuNodeTests() : juce::UnitTest("MenuNode", "Graphics") {}

    void runTest() override
    {
        beginTest("children alone decide whether an entry is a folder");
        {
            const MenuNode leaf { "Init", "init", {} };
            expect(! leaf.isFolder());

            const MenuNode folder { "Bass", {}, { leaf } };
            expect(folder.isFolder());
        }

        beginTest("nesting is arbitrary-depth");
        {
            const MenuNode deep { "A", {}, { { "B", {}, { { "C", "c", {} } } } } };
            expect(deep.isFolder());
            expect(deep.children[0].isFolder());
            expect(! deep.children[0].children[0].isFolder());
            expectEquals(deep.children[0].children[0].id, juce::String("c"));
        }

        beginTest("makeFlatMenu uses each label as its own id and nests nothing");
        {
            const auto nodes = makeFlatMenu({ "Default", "Preset 1", "Preset 2" });

            expectEquals((int) nodes.size(), 3);
            for (const auto& node : nodes)
            {
                expect(! node.isFolder());
                expectEquals(node.id, node.label);
            }
            expectEquals(nodes[1].label, juce::String("Preset 1"));
        }

        beginTest("makeFlatMenu on an empty list yields an empty menu, not a folder");
        {
            const auto nodes = makeFlatMenu({});
            expect(nodes.empty());
        }
    }
};

static MenuNodeTests menuNodeTests;
