/*
  ==============================================================================

    MenuNodeTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Units/MenuStepperComponent.h"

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
        beginTest("a disabled leaf cannot be chosen from the keyboard");
        {
            auto& factory = ConfigFactory::getInstance();
            MenuListComponent list(factory.getMenuDropdownConfig(factory.getInsertSlotConfig(ConfigKeys::InsertSlotComponent).getPickerKey()));

            MenuNode disabled { "Off", "off", {} };
            disabled.enabled = false;

            int dispatched = 0;
            list.setNodes({ disabled }, [&dispatched](const juce::String&, bool) { ++dispatched; });
            list.moveHighlight(1);

            expect(! list.chooseHighlighted());
            expectEquals(dispatched, 0);
        }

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

        beginTest("findLeafById reaches leaves at any depth and ignores folders");
        {
            const std::vector<MenuNode> tree {
                { "Init", "init", {} },
                { "Bass", {}, { { "Deep", "bass/deep", {} },
                                { "Sub", {}, { { "Reese", "bass/sub/reese", {} } } } } }
            };

            expect(findLeafById(tree, "init") != nullptr);
            expectEquals(findLeafById(tree, "bass/deep")->label, juce::String("Deep"));

            // Three levels down, to prove the search is not depth-limited.
            expectEquals(findLeafById(tree, "bass/sub/reese")->label, juce::String("Reese"));

            // A folder is searched through but never returned, even when its id is asked for.
            expect(findLeafById(tree, "") == nullptr);
            expect(findLeafById(tree, "Bass") == nullptr);
            expect(findLeafById(tree, "nope") == nullptr);
        }

        const std::vector<MenuNode> steps {
            { "A", "a", {} },
            { "Folder", {}, { { "B", "b", {} }, { "C", "c", {} } } },
            { "D", "d", {} }
        };

        beginTest("steppedId walks leaves through folders");
        {
            expectEquals(MenuStepperComponent::steppedId(steps, "a", 1), juce::String("b"));
            expectEquals(MenuStepperComponent::steppedId(steps, "c", 1), juce::String("d"));
            expectEquals(MenuStepperComponent::steppedId(steps, "d", 1), juce::String("a"));
            expectEquals(MenuStepperComponent::steppedId(steps, "a", -1), juce::String("d"));
        }

        beginTest("steppedId starts at an end for an unknown id");
        {
            expectEquals(MenuStepperComponent::steppedId(steps, "nope", 1), juce::String("a"));
            expectEquals(MenuStepperComponent::steppedId(steps, "nope", -1), juce::String("d"));
        }

        beginTest("steppedId on no leaves is empty");
        {
            expect(MenuStepperComponent::steppedId({}, "a", 1).isEmpty());
        }
    }
};

static MenuNodeTests menuNodeTests;
