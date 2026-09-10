/*
  ==============================================================================

    HeaderAccessoryTests.cpp
    Created: 10 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <memory>

//==============================================================================

/**
    Covers the accessories a header's OWNER puts in the strip, which is how an insert slot's three
    target toggles get there without the header knowing what an insert target is.

    **The ownership split is the thing most likely to be undone.** A header adds an accessory as a
    child so it can position it, and a reader who sees addAndMakeVisible() reaches for a unique_ptr
    next -- at which point the slot's toggles are deleted twice. That is why destruction is pinned
    here with a component that records its own death, rather than inferred from the code.

    **Order is asserted by identity, never by index into getChildren().** The header's own buttons
    are ButtonTextComponents and so are an insert slot's toggles, so counting or indexing by type
    would silently pick up the wrong ones -- the 2026-09-05 lesson, in the place it bites hardest.

    Deliberately not covered: whether the title actually ellipsises rather than overlapping the
    accessories. drawText clips it, which is a rendering outcome, and it lives in the screenshot
    baselines.
*/
class HeaderAccessoryTests : public juce::UnitTest
{
public:
    HeaderAccessoryTests() : juce::UnitTest("HeaderComponent accessories", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        // The width a target toggle is given: wider than the strip is tall, because a toggle carries
        // a word where the header's own buttons carry a glyph.
        constexpr int accessoryWidth = 28;

        beginTest("accessories are placed left of the header's own buttons");
        {
            // OscillatorHeader rather than the insert slot's, deliberately: it is the config with the
            // most optional children -- close, minimize and a preset browser -- so the accessories
            // have to clear a whole strip rather than one button.
            HeaderComponent header(ConfigKeys::OscillatorHeader);

            juce::Component first, second, third;
            header.setAccessories({ &first, &second, &third }, accessoryWidth);
            header.setBounds(0, 0, 400, header.getHeaderHeight());

            auto* close    = buttonLabelled(header, "X");
            auto* minimize = buttonLabelled(header, "-");

            expect(close != nullptr && minimize != nullptr, "the strip is missing one of its buttons");

            if (close == nullptr || minimize == nullptr)
                return;

            const int leftmostButton = juce::jmin(close->getX(), minimize->getX());

            for (auto* accessory : { &first, &second, &third })
                expect(accessory->getRight() <= leftmostButton,
                       "an accessory overlaps the header's own buttons");
        }

        beginTest("accessories read left to right in the order they were given");
        {
            HeaderComponent header(ConfigKeys::InsertSlotHeader);

            juce::Component first, second, third;
            header.setAccessories({ &first, &second, &third }, accessoryWidth);
            header.setBounds(0, 0, 400, header.getHeaderHeight());

            // By identity, not by index: the header's own buttons share a type with an insert slot's
            // toggles, so walking getChildren() would be asserting about whichever came first.
            expect(first.getX() < second.getX(), "the first accessory is not left of the second");
            expect(second.getX() < third.getX(), "the second accessory is not left of the third");

            expectEquals(first.getWidth(), accessoryWidth);
            expectEquals(first.getHeight(), header.getHeaderHeight());
        }

        beginTest("the reserved width grows with the accessories and comes back when they go");
        {
            HeaderComponent header(ConfigKeys::InsertSlotHeader);
            header.setBounds(0, 0, 400, header.getHeaderHeight());

            const int bare = header.rightReservedWidth();

            juce::Component first, second, third;
            header.setAccessories({ &first, &second, &third }, accessoryWidth);

            expect(header.rightReservedWidth() - bare >= 3 * accessoryWidth,
                   "the accessories reserved less than the space they occupy");

            // An empty list is how a slot releases them, so the decorative bars run through that
            // space again rather than stopping short of an edge nothing is drawn against.
            header.setAccessories({}, accessoryWidth);

            expectEquals(header.rightReservedWidth(), bare);

            for (auto* accessory : { &first, &second, &third })
                expect(accessory->getParentComponent() == nullptr,
                       "a cleared accessory is still a child of the header");
        }

        beginTest("a second call replaces the list wholesale");
        {
            HeaderComponent header(ConfigKeys::InsertSlotHeader);
            header.setBounds(0, 0, 400, header.getHeaderHeight());

            juce::Component first, second, replacement;
            header.setAccessories({ &first, &second }, accessoryWidth);
            header.setAccessories({ &replacement }, accessoryWidth);

            expect(replacement.getParentComponent() == &header, "the replacement was not installed");
            expect(first.getParentComponent() == nullptr, "the previous list survived the replacement");
            expect(second.getParentComponent() == nullptr, "the previous list survived the replacement");
        }

        beginTest("accessories are not owned: the header dies without taking them with it");
        {
            bool destroyed = false;

            TracedComponent accessory(destroyed);

            {
                auto header = std::make_unique<HeaderComponent>(ConfigKeys::InsertSlotHeader);
                header->setAccessories({ &accessory }, accessoryWidth);
                header->setBounds(0, 0, 400, header->getHeaderHeight());
            }

            expect(! destroyed, "the header deleted an accessory it does not own");
            expect(accessory.getParentComponent() == nullptr,
                   "the accessory still points at a dead parent");
        }
    }

private:
    /** A stand-in accessory that records its own destruction, so ownership is asserted not inferred. */
    struct TracedComponent : juce::Component
    {
        explicit TracedComponent(bool& flag) : destroyed(flag) {}
        ~TracedComponent() override { destroyed = true; }

        bool& destroyed;
    };

    /** The visible button labelled `label` anywhere under `parent`, or nullptr. */
    static ButtonTextComponent* buttonLabelled(juce::Component& parent, const juce::String& label)
    {
        for (auto* child : parent.getChildren())
        {
            if (! child->isVisible())
                continue;

            if (auto* button = dynamic_cast<ButtonTextComponent*>(child))
                if (button->getLabel() == label)
                    return button;

            if (auto* found = buttonLabelled(*child, label))
                return found;
        }

        return nullptr;
    }
};

static HeaderAccessoryTests headerAccessoryTests;
