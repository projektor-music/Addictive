/*
  ==============================================================================

    MusicalScaleComponentTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <algorithm>
#include <vector>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Units/MusicalScaleComponent.h"
#include "Graphics/Units/TuningComponent.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the scale unit's interior arrangement, the menu shape it builds, and its two-way binding
    to the four domain-state entries.

    **The row-pitch case is the one that matters most, and it is written against the sibling rather
    than against a number.** This unit and the tuning unit stack, are the same authored size, and
    divide their content into the same number of rows -- so their rows land on one pitch by
    construction. A case asserting "the row is 19px" would pass while the two drifted apart; a case
    asserting they are EQUAL is the relationship the layout actually depends on.

    Children are found by type rather than through accessors, the way the output module's own suite
    reaches into it: this unit exposes none, and adding them purely for a test would widen its
    interface for no other caller. The two dropdowns are distinguished by construction order, which
    is the only handle there is -- a dropdown vends no identity of its own.

    **A selection is driven through the dropdown's own onSelect callback rather than by opening the
    list and clicking a row.** That is the exact std::function the dropdown invokes at the end of a
    real selection, so it covers the handler and its two writes; what it does not cover is the menu
    machinery between a click and that call, which MenuListComponent's own suites already own. The
    2026-09-03 crash that motivated this note was a handler that rebuilt its own menu -- this one
    writes domain state and rebuilds nothing, which is why the seam is safe to take here.

    Deliberately not covered: how the unit looks -- the screenshot baselines carry that -- and
    whether a folder row opens on hover or on click, which belongs to the menu.
*/
class MusicalScaleComponentTests : public juce::UnitTest
{
public:
    MusicalScaleComponentTests() : juce::UnitTest("MusicalScaleComponent", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        // One watcher for every case. Its timer never fires here -- a unit-test host runs no message
        // loop -- so every poll below is driven by hand, which is the only way to assert a refresh
        // happened exactly once.
        DomainStateWatcher watcher { processor.getDomainStateRegistry() };

        auto& domainState = processor.getDomainStateRegistry();
        const auto keyHandle = domainState.resolve(DomainStateConfigs::oscScaleKeyID);
        const auto scaleHandle = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
        const auto modeHandle = domainState.resolve(DomainStateConfigs::oscScaleModeID);
        const auto coarseHandle = domainState.resolve(DomainStateConfigs::oscScaleCoarseID);
        const auto freqOffsetHandle = domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID);

        auto& factory = ConfigFactory::getInstance();
        const auto& config = factory.getMusicalScaleConfig(ConfigKeys::MusicalScaleComponent);

        beginTest("it claims its authored fixed size on both axes");
        {
            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);

            expect(unit.getFixedWidth().has_value() && unit.getFixedHeight().has_value(),
                   "the unit must declare both axes, so the panel can stack it at a known height");
            expectEquals(*unit.getFixedWidth(), *config.getFixedWidth());
            expectEquals(*unit.getFixedHeight(), *config.getFixedHeight());

            // The same size the tuning unit claims. A mismatched width would read as two unrelated
            // blocks rather than as one stacked pair, and nothing else asserts that they agree.
            const auto& tuning = factory.getTuningConfig(ConfigKeys::TuningComponent);
            expectEquals(*unit.getFixedWidth(), *tuning.getFixedWidth(), "the pair's widths disagree");
            expectEquals(*unit.getFixedHeight(), *tuning.getFixedHeight(), "the pair's heights disagree");

            // Unaffected by its own current size: the declaration is a passthrough, not a reaction.
            unit.setSize(40, 40);
            expectEquals(*unit.getFixedWidth(), *config.getFixedWidth());
        }

        beginTest("the three rows are equal thirds of the content, at the tuning unit's own pitch");
        {
            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);
            unit.setBounds(0, 0, *config.getFixedWidth(), *config.getFixedHeight());

            const auto rows = rowsOf(unit);
            expectEquals((int) rows.size(), 3, "expected three rows");

            if (rows.size() != 3)
                return;

            // Tiling: no gap and no overlap between consecutive rows, and the stack starts and ends
            // on the content band. A row height that merely averaged out would pass a "roughly a
            // third each" assertion and fail this one.
            const auto content = unit.getContentBounds();
            expectEquals(rows[0].getY(), content.getY(), "the first row does not start at the content top");
            expectEquals(rows[1].getY(), rows[0].getBottom(), "rows 0 and 1 do not tile");
            expectEquals(rows[2].getY(), rows[1].getBottom(), "rows 1 and 2 do not tile");
            expectEquals(rows[2].getBottom(), content.getBottom(), "the last row does not reach the content bottom");

            // The point of the case. Asserted against the sibling rather than against a number,
            // because the number is a consequence and the relationship is what must hold.
            TuningComponent tuning(ConfigKeys::TuningComponent, processor.getParameterRegistry());
            tuning.setBounds(0, 0, *config.getFixedWidth(), *config.getFixedHeight());

            // Two halves of one claim. The band comes first: at the same authored size, the two
            // units must lay out inside the same rectangle, which is what their two padding keys
            // holding the same numbers actually buys -- and the case that fails if either is
            // retuned alone. The row height then follows, and is compared against the sibling's own
            // rather than against 20, because the number is a consequence of the relationship.
            expect(unit.getContentBounds() == tuning.getContentBounds(),
                   "the two stacked units no longer lay out inside the same band");

            expectEquals(rows[0].getHeight(), tuningRowHeight(tuning),
                         "the two stacked units no longer share a row pitch");
        }

        beginTest("the two toggles share the control band, aligned with the menus above them");
        {
            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);
            unit.setBounds(0, 0, *config.getFixedWidth(), *config.getFixedHeight());

            const auto toggles = togglesOf(unit);
            expectEquals((int) toggles.size(), 2, "expected exactly two toggles");

            if (toggles.size() != 2)
                return;

            const auto menus = menusOf(unit);
            const auto left = toggles[0]->getBounds();
            const auto right = toggles[1]->getBounds();

            // The point of the row's descriptor column: every control in the unit starts on one
            // left edge, so the toggles begin exactly where the two dropdowns above them do.
            expectEquals(left.getX(), menus[0]->getX(), "the toggles do not start where the menus do");
            expectEquals(right.getRight(), menus[0]->getRight(), "the pair does not end where the menus do");

            // Evenly split and exactly filling the band -- tiling rather than two widths that
            // merely add up to about the right number.
            expectEquals(right.getX(), left.getRight(), "the two toggles do not tile");
            expect(std::abs(left.getWidth() - right.getWidth()) <= 1,
                   "the control band is not split evenly");

            // Still the bottom row, and still the same height as the two rows above it.
            const auto content = unit.getContentBounds();
            expectEquals(left.getBottom(), content.getBottom(), "the toggles are not the bottom row");

            // Within a pixel of the rows above, not equal to them: the three rows are derived from
            // the content's full height, so the last one absorbs whatever integer division leaves
            // over. That remainder is the point of deriving them -- the alternative strands the
            // pixel outside the last row instead of inside it.
            expect(std::abs(left.getHeight() - menus[0]->getHeight()) <= 1,
                   "the toggle row is not a row height");

            // Each paints inset by its own margin, which is what puts a visible gap between the two
            // rather than leaving them sharing an edge. The bounds still cover the whole half: a
            // margin is space a component is GIVEN and does not draw in.
            expect(toggles[0]->getBorderBounds().getWidth() < left.getWidth(),
                   "the toggle paints across its whole half");

            // Lifted into the unit's own coordinates before comparing. getBorderBounds() is LOCAL to
            // each component, so comparing one toggle's directly against the other's compares two
            // rectangles that both start near zero and says nothing at all.
            const int leftPaintedRight = left.getX() + toggles[0]->getBorderBounds().getRight();
            const int rightPaintedLeft = right.getX() + toggles[1]->getBorderBounds().getX();

            expect(leftPaintedRight < rightPaintedLeft,
                   "the two painted boxes touch, so there is no gap between the toggles");
        }

        beginTest("all three rows share one descriptor column");
        {
            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);
            unit.setBounds(0, 0, *config.getFixedWidth(), *config.getFixedHeight());

            // Three labels, not two: the lock row gained one so its toggles could line up with the
            // menus. Asserted by count as well as by width, because a missing third label would
            // otherwise show only as a toggle sitting too far left.
            std::vector<juce::Component*> labels;

            for (auto* child : unit.getChildren())
                if (dynamic_cast<TextLabelStaticComponent*>(child) != nullptr)
                    labels.push_back(child);

            expectEquals((int) labels.size(), 3, "expected a descriptor label on every row");

            for (auto* label : labels)
            {
                expectEquals(label->getX(), unit.getContentBounds().getX(),
                             "a descriptor does not start at the content edge");
                expectEquals(label->getWidth(), TuningComponent::labelBandWidth(unit.getContentBounds().getWidth()),
                             "a descriptor is not the pitch stack's shared column width");
            }
        }

        beginTest("the scale menu is built as folders and leaves, Off first");
        {
            const auto nodes = MusicalScaleComponent::buildScaleNodes();

            expectEquals((int) nodes.size(), (int) MusicalScale::WholeTone + 1,
                         "the menu does not hold one entry per collection");

            expect(! nodes.empty() && ! nodes.front().isFolder(), "Off must be a leaf");
            expectEquals(nodes.front().id, MusicalScaleComponent::scaleLeafId(MusicalScale::Off, 0),
                         "Off is not the first entry");

            for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
            {
                const auto asScale = (MusicalScale::Scale) scale;
                const auto& node = nodes[(size_t) scale];
                const int rotations = MusicalScale::modeCount(asScale);

                expectEquals(node.label, MusicalScale::scaleName(asScale), "a collection is mislabelled");

                // Driven straight off modeCount(), so adding a collection cannot produce a folder
                // holding exactly one child -- which is the shape the vision's disabled Mode control
                // would have been needed for.
                if (rotations <= 1)
                {
                    expect(! node.isFolder(), "a single-rotation collection must be a leaf: "
                                                  + MusicalScale::scaleName(asScale));
                    expectEquals(node.id, MusicalScaleComponent::scaleLeafId(asScale, 0));
                    continue;
                }

                expect(node.isFolder(), "a multi-rotation collection must be a folder: "
                                            + MusicalScale::scaleName(asScale));
                expectEquals((int) node.children.size(), rotations,
                             "a folder does not hold one child per rotation");

                for (int mode = 0; mode < rotations; ++mode)
                {
                    expectEquals(node.children[(size_t) mode].id,
                                 MusicalScaleComponent::scaleLeafId(asScale, mode));
                    expect(! node.children[(size_t) mode].isFolder(), "a rotation must be a leaf");
                }
            }

            // Twelve keys, each id its stored index rather than its name -- so renaming a key cannot
            // change what a preset means.
            const auto keys = MusicalScaleComponent::buildKeyNodes();
            expectEquals((int) keys.size(), 12);

            for (int key = 0; key < 12; ++key)
            {
                expectEquals(keys[(size_t) key].id, juce::String(key));
                expectEquals(keys[(size_t) key].label, MusicalScale::keyName(key));
            }
        }

        beginTest("selecting a scale leaf writes both the collection and the rotation");
        {
            poseDefaults(domainState, keyHandle, scaleHandle, modeHandle, coarseHandle, freqOffsetHandle);

            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);

            auto* scaleMenu = menusOf(unit)[1];
            expect(scaleMenu->onSelect != nullptr, "the scale menu has no selection handler bound");

            scaleMenu->onSelect(MusicalScaleComponent::scaleLeafId(MusicalScale::Diatonic, 5));

            expectEquals(domainState.get(scaleHandle, 0), (float) MusicalScale::Diatonic,
                         "the collection was not written");
            expectEquals(domainState.get(modeHandle, 0), 5.0f, "the rotation was not written");

            // A single-rotation leaf writes rotation 0 rather than leaving whatever was there.
            scaleMenu->onSelect(MusicalScaleComponent::scaleLeafId(MusicalScale::Blues, 0));

            expectEquals(domainState.get(scaleHandle, 0), (float) MusicalScale::Blues);
            expectEquals(domainState.get(modeHandle, 0), 0.0f,
                         "a leaf collection left a rotation from the previous selection behind");
        }

        beginTest("a selection writes only its own entries");
        {
            poseDefaults(domainState, keyHandle, scaleHandle, modeHandle, coarseHandle, freqOffsetHandle);

            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);

            // Engage the other three first, so a handler that wrote them would be writing over a
            // value rather than into a default -- which is what makes the assertion mean something.
            domainState.set(scaleHandle, 0, (float) MusicalScale::PentatonicMinor);
            domainState.set(modeHandle, 0, 2.0f);
            domainState.set(coarseHandle, 0, 0.0f);
            domainState.set(freqOffsetHandle, 0, 0.0f);

            menusOf(unit)[0]->onSelect("7");

            expectEquals(domainState.get(keyHandle, 0), 7.0f, "the key was not written");
            expectEquals(domainState.get(scaleHandle, 0), (float) MusicalScale::PentatonicMinor,
                         "picking a key touched the collection");
            expectEquals(domainState.get(modeHandle, 0), 2.0f, "picking a key touched the rotation");
            expectEquals(domainState.get(coarseHandle, 0), 0.0f, "picking a key touched the coarse lock");
            expectEquals(domainState.get(freqOffsetHandle, 0), 0.0f, "picking a key touched the frequency lock");

            // And the two toggles are independent of each other, which one shared handler would break
            // silently -- both would move together and every case above would still pass.
            const auto toggles = togglesOf(unit);

            if (toggles.size() == 2)
            {
                toggles[0]->onToggle(true);

                expectEquals(domainState.get(coarseHandle, 0), 1.0f, "the coarse lock did not write");
                expectEquals(domainState.get(freqOffsetHandle, 0), 0.0f,
                             "the coarse lock wrote the frequency lock's entry too");

                toggles[1]->onToggle(true);

                expectEquals(domainState.get(freqOffsetHandle, 0), 1.0f, "the frequency lock did not write");
            }
        }

        beginTest("an entry written from outside moves the control on the next poll");
        {
            poseDefaults(domainState, keyHandle, scaleHandle, modeHandle, coarseHandle, freqOffsetHandle);

            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);

            auto* scaleMenu = menusOf(unit)[1];
            const auto before = scaleMenu->getSelectedId();

            // A preset load is the obvious source: nothing tells the unit, so it only finds out by
            // polling -- which is what makes this the case that would actually break in use.
            domainState.set(scaleHandle, 0, (float) MusicalScale::HarmonicMinor);
            domainState.set(modeHandle, 0, 3.0f);

            expectEquals(scaleMenu->getSelectedId(), before, "the menu moved before anything polled");

            // The watch divisor gates the version read itself, so several ticks are driven rather
            // than one -- asserting after a single tick would be asserting the divisor's value.
            for (int tick = 0; tick < 8; ++tick)
                watcher.timerCallback();

            expectEquals(scaleMenu->getSelectedId(),
                         MusicalScaleComponent::scaleLeafId(MusicalScale::HarmonicMinor, 3),
                         "the poll did not carry the outside write to the menu");
        }

        beginTest("a unit built over an engaged scale opens showing it");
        {
            // The seed-before-watch rule. A watch never fires on registration -- it starts from the
            // entry's current version and reports the NEXT change -- so without the constructor's own
            // seed this unit would open showing Off over an engaged preset, and the first poll would
            // never correct it because nothing had changed.
            poseDefaults(domainState, keyHandle, scaleHandle, modeHandle, coarseHandle, freqOffsetHandle);

            domainState.set(keyHandle, 0, 9.0f);
            domainState.set(scaleHandle, 0, (float) MusicalScale::MelodicMinor);
            domainState.set(modeHandle, 0, 4.0f);
            domainState.set(coarseHandle, 0, 0.0f);
            domainState.set(freqOffsetHandle, 0, 0.0f);

            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);

            const auto menus = menusOf(unit);
            expectEquals(menus[0]->getSelectedId(), juce::String(9), "the key menu did not open on its stored key");
            expectEquals(menus[1]->getSelectedId(),
                         MusicalScaleComponent::scaleLeafId(MusicalScale::MelodicMinor, 4),
                         "the scale menu did not open on its stored collection and rotation");

            const auto toggles = togglesOf(unit);
            expect((int) toggles.size() == 2, "expected exactly two toggles");

            if (toggles.size() == 2)
            {
                expect(! toggles[0]->getToggleState(), "the coarse lock did not open on its stored value");
                expect(! toggles[1]->getToggleState(), "the frequency lock did not open on its stored value");
            }
        }

        beginTest("a stale rotation resolves to a real leaf rather than to none");
        {
            poseDefaults(domainState, keyHandle, scaleHandle, modeHandle, coarseHandle, freqOffsetHandle);

            // Reachable in normal use: pick rotation 6 on a seven-rotation collection, then switch to
            // a five-rotation one. The stored index survives, and the menu has no leaf for it -- so a
            // unit that trusted the value would open with a blank trigger.
            domainState.set(scaleHandle, 0, (float) MusicalScale::PentatonicMajor);
            domainState.set(modeHandle, 0, 6.0f);

            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);

            expectEquals(menusOf(unit)[1]->getSelectedId(),
                         MusicalScaleComponent::scaleLeafId(MusicalScale::PentatonicMajor, 1),
                         "a stale rotation did not wrap onto a leaf that exists");
        }

        beginTest("a destroyed unit leaves no watch behind");
        {
            poseDefaults(domainState, keyHandle, scaleHandle, modeHandle, coarseHandle, freqOffsetHandle);

            {
                MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);
                unit.setBounds(0, 0, *config.getFixedWidth(), *config.getFixedHeight());
            }

            domainState.set(scaleHandle, 0, (float) MusicalScale::Blues);

            for (int tick = 0; tick < 8; ++tick)
                watcher.timerCallback();

            // The assertion is that this line is reached at all: a watch left registered calls into
            // a destroyed object, which is a crash rather than a wrong value.
            expect(true, "polling after the unit was destroyed must not reach it");
        }

        beginTest("the descriptor labels and the two locks are Title Case");
        {
            MusicalScaleComponent unit(ConfigKeys::MusicalScaleComponent, domainState, watcher);
            unit.setBounds(0, 0, *config.getFixedWidth(), *config.getFixedHeight());

            // Literal strings rather than a case predicate: a predicate passes on "Randomize" as
            // readily as on "Random", and the abbreviation is as much of the contract as the case.
            const juce::StringArray expected { "Key", "Scale", "Lock" };
            const auto labels = labelTextsOf(unit);

            expectEquals(labels.size(), expected.size(), "the unit's descriptor count changed");

            for (int index = 0; index < juce::jmin(labels.size(), expected.size()); ++index)
                expectEquals(labels[index], expected[index]);

            const auto toggles = togglesOf(unit);

            expectEquals((int) toggles.size(), 2, "expected two locks");

            if (toggles.size() == 2)
            {
                expectEquals(toggles[0]->getLabel(), juce::String("Coarse"));
                expectEquals(toggles[1]->getLabel(), juce::String("Freq"));
            }
        }
    }

private:
    /** The first child of type T, or nullptr. The unit vends no accessors, deliberately. */
    template <typename T>
    static T* childOfType(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
            if (auto* found = dynamic_cast<T*>(child))
                return found;

        return nullptr;
    }

    /** Every descriptor label's text, top to bottom -- the order the unit reads in. */
    static juce::StringArray labelTextsOf(const juce::Component& unit)
    {
        std::vector<TextLabelStaticComponent*> found;

        for (auto* child : unit.getChildren())
            if (auto* label = dynamic_cast<TextLabelStaticComponent*>(child))
                found.push_back(label);

        std::sort(found.begin(), found.end(),
                  [](const juce::Component* a, const juce::Component* b) { return a->getY() < b->getY(); });

        juce::StringArray texts;

        for (auto* label : found)
            texts.add(label->getText());

        return texts;
    }

    /**
        Both dropdowns, in construction order: [0] is the key menu and [1] is the scale menu.

        Construction order is the only handle there is -- a dropdown vends no identity of its own and
        the unit vends no accessor for either. Not sorted by position, because that would silently
        start meaning something different the day the two rows swap.
    */
    static std::vector<MenuDropdownComponent*> menusOf(const juce::Component& unit)
    {
        std::vector<MenuDropdownComponent*> found;

        for (auto* child : unit.getChildren())
            if (auto* menu = dynamic_cast<MenuDropdownComponent*>(child))
                found.push_back(menu);

        return found;
    }

    /** The three row rectangles, top to bottom: each menu row's full span, then the toggle. */
    static std::vector<juce::Rectangle<int>> rowsOf(const MusicalScaleComponent& unit)
    {
        std::vector<juce::Rectangle<int>> rows;

        // A menu row is the label plus its menu, so the row is their union -- the layout splits it
        // horizontally and the row's own extent is what the pitch case is about.
        for (auto* menu : menusOf(unit))
            rows.push_back(menu->getBounds());

        for (auto* child : unit.getChildren())
            if (auto* label = dynamic_cast<TextLabelStaticComponent*>(child))
                for (auto& row : rows)
                    if (row.getY() == label->getY())
                        row = row.getUnion(label->getBounds());

        if (auto* toggle = childOfType<ButtonTextComponent>(unit))
            rows.push_back(toggle->getBounds());

        std::sort(rows.begin(), rows.end(),
                  [](const juce::Rectangle<int>& a, const juce::Rectangle<int>& b) { return a.getY() < b.getY(); });

        return rows;
    }

    /**
        One row of the tuning unit's left column, measured from the unit itself.

        Derived rather than restated, so the pitch case compares two live layouts rather than one
        layout against a number somebody wrote down.
    */
    static int tuningRowHeight(const TuningComponent& tuning)
    {
        const juce::Component* topmost = nullptr;

        for (auto* child : tuning.getChildren())
            if (dynamic_cast<TextLabelStaticComponent*>(child) != nullptr)
                if (topmost == nullptr || child->getY() < topmost->getY())
                    topmost = child;

        return topmost != nullptr ? topmost->getHeight() : 0;
    }

    /**
        Both toggles, ordered left to right: [0] is the coarse lock and [1] is the frequency lock.

        Sorted by position rather than trusting construction order, since nothing enforces that and
        the row's whole point is which control sits where.
    */
    static std::vector<ButtonTextComponent*> togglesOf(const juce::Component& unit)
    {
        std::vector<ButtonTextComponent*> found;

        for (auto* child : unit.getChildren())
            if (auto* toggle = dynamic_cast<ButtonTextComponent*>(child))
                found.push_back(toggle);

        std::sort(found.begin(), found.end(),
                  [](const juce::Component* a, const juce::Component* b) { return a->getX() < b->getX(); });

        return found;
    }

    /** Every scale entry back to its declared default, so a case starts from a known state. */
    static void poseDefaults(DomainStateRegistry& domainState,
                             DomainStateRegistry::Handle key, DomainStateRegistry::Handle scale,
                             DomainStateRegistry::Handle mode, DomainStateRegistry::Handle coarse,
                             DomainStateRegistry::Handle freqOffset)
    {
        domainState.set(key, 0, 0.0f);
        domainState.set(scale, 0, (float) MusicalScale::Off);
        domainState.set(mode, 0, 0.0f);
        domainState.set(coarse, 0, 1.0f);
        domainState.set(freqOffset, 0, 1.0f);
    }
};

static MusicalScaleComponentTests musicalScaleComponentTests;
