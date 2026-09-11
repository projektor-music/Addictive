/*
  ==============================================================================

    HarmonicGlobalsTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "ScopedEditorScale.h"
#include "StubInsertLibrary.h"

//==============================================================================

/**
    Covers the locked slot: that its three fields are bound to the three parameters they claim to
    be, and that its face survives being laid out at the size a slot actually gets.

    The binding cases matter more than they look. Three fields built from one shared config, in one
    constructor, differ only in which parameter each is handed -- so a swapped pair compiles, draws,
    drags and reads back perfectly, and is wrong. Every case here therefore identifies a field by
    what its own parameter says its name is, never by child order, so a layout change cannot
    silently repoint an assertion at a different control.

    What is deliberately NOT tested here: the drag gesture itself. Turning mouse movement into a
    parameter write is TextLabelDraggableComponent's contract and is covered where that widget and
    EditableParameter are. Re-testing it through every owner would pin the same behaviour in a dozen
    places, and none of those copies would be the one that fails first.

    Visibility is the layout assertion that carries the most weight. PanelComponent hides any child
    sitting above its content top -- silently, with no error -- so a face laid out from
    getLocalBounds() instead of getContentBounds() loses its top row into the header and still
    passes every geometric check. Asserting that every child is visible is what catches it, and the
    component's content top is protected, so this is the only way to observe it from outside.
*/
class HarmonicGlobalsTests : public juce::UnitTest
{
public:
    HarmonicGlobalsTests() : juce::UnitTest("HarmonicGlobalsComponent", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

        beginTest("it builds one labelled field per parameter, and no more");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            expectEquals((int) fieldsOf(slot).size(), 3, "expected exactly three draggable fields");
            expectEquals((int) labelsOf(slot).size(), 3, "expected exactly three descriptor labels");

            // Named, not counted. Three fields built from one shared config differ only in the
            // parameter each was handed, so a swapped pair is invisible to a count.
            expect(fieldFor(slot, ParameterConfigs::basicsPhaseID) != nullptr,
                   "no field is bound to the phase parameter");
            expect(fieldFor(slot, ParameterConfigs::basicsRandomizeID) != nullptr,
                   "no field is bound to the randomization parameter");
            expect(fieldFor(slot, ParameterConfigs::basicsCountID) != nullptr,
                   "no field is bound to the harmonic-count parameter");
        }

        beginTest("each field reads its parameter's current value on construction");
        {
            // Posed BEFORE the component exists, which is the half that a component refreshing
            // itself on every change would still pass. A field that only ever learns values from
            // its own callbacks opens showing the parameter's default instead.
            poseParameter(apvts, ParameterConfigs::basicsPhaseID, 90.0f);
            poseParameter(apvts, ParameterConfigs::basicsRandomizeID, 25.0f);
            poseParameter(apvts, ParameterConfigs::basicsCountID, 64.0f);

            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsPhaseID), 90.0f, 0.05f);
            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsRandomizeID), 25.0f, 0.05f);
            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsCountID), 64.0f, 0.5f);
        }

        beginTest("a parameter moving underneath the slot moves the field");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            // What a preset load or a host automation lane does. The component owns no state, so
            // this is the direction that has to work for it to be a view rather than a copy.
            poseParameter(apvts, ParameterConfigs::basicsPhaseID, 270.0f);
            poseParameter(apvts, ParameterConfigs::basicsCountID, 8.0f);

            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsPhaseID), 270.0f, 0.05f);
            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsCountID), 8.0f, 0.5f);
        }

        beginTest("each field prints its own unit, and the count prints none");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            // The degree sign is compared by code point rather than typed in, for the same reason
            // it is built from one: a literal here would depend on this file's encoding.
            const juce::String degreeSign = juce::String::charToString((juce_wchar) 0x00b0);

            expectEquals(unitOf(slot, ParameterConfigs::basicsPhaseID), degreeSign);
            expectEquals(unitOf(slot, ParameterConfigs::basicsRandomizeID), juce::String("%"));
            expectEquals(unitOf(slot, ParameterConfigs::basicsCountID), juce::String(),
                         "a count of partials is a bare number and must carry no suffix");
        }

        beginTest("every field clamps to its own range, at both ends");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            // Ranges read off the fields rather than restated, so this asserts that each field
            // carries the range of the parameter it names -- which is the wiring claim -- rather
            // than re-asserting numbers already stated in ParameterConfigs.
            expectRange(slot, ParameterConfigs::basicsPhaseID,
                        ParameterConfigs::basicsPhaseMin, ParameterConfigs::basicsPhaseMax);
            expectRange(slot, ParameterConfigs::basicsRandomizeID,
                        ParameterConfigs::basicsRandomizeMin, ParameterConfigs::basicsRandomizeMax);
            expectRange(slot, ParameterConfigs::basicsCountID,
                        (float) ParameterConfigs::basicsCountMin, (float) ParameterConfigs::basicsCountMax);
        }

        beginTest("the face is three columns, each a label directly above its value");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            auto fields = fieldsOf(slot);
            auto labels = labelsOf(slot);

            if (fields.size() != 3 || labels.size() != 3)
            {
                expect(false, "the face did not build three columns");
                return;
            }

            sortByX(fields);
            sortByX(labels);

            for (int column = 0; column < 3; ++column)
            {
                const auto label = labels[(size_t) column]->getBounds();
                const auto value = fields[(size_t) column]->getBounds();

                expect(label.getBottom() <= value.getY(),
                       "column " + juce::String(column) + "'s label is not above its value");
                expectWithinAbsoluteError((float) label.getCentreX(), (float) value.getCentreX(), 1.0f,
                                          "column " + juce::String(column) + " is not one column");
            }

            // No two columns overlap, and none is squeezed to nothing at the slot's own width.
            for (int column = 0; column + 1 < 3; ++column)
                expect(fields[(size_t) column]->getRight() <= fields[(size_t) column + 1]->getX(),
                       "columns " + juce::String(column) + " and " + juce::String(column + 1) + " overlap");

            for (const auto* field : fields)
                expect(field->getWidth() > 0 && field->getHeight() > 0, "a field was laid out empty");
        }

        beginTest("no header is built");
        {
            // The header carried a name and nothing else -- no close button, no pop-out -- and
            // removing it frees an 18px band and lets the slot read as part of the tuning column
            // above it rather than as a sixth box in a row of six. The name is NOT relocated: the
            // three column labels already say what the slot does, and the freed band is wanted for
            // the generator's exit arrow.
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            int headers = 0;

            for (const auto* child : slot.getChildren())
                if (dynamic_cast<const HeaderComponent*>(child) != nullptr)
                    ++headers;

            expectEquals(headers, 0, "the locked slot still builds a header");
        }

        beginTest("every child is visible");
        {
            // The panel hides a child sitting above its content top rather than complaining, so a
            // face laid out from the wrong rectangle still passes every geometric check above.
            //
            // Still worth asserting with the header gone, and the reason is not the obvious one:
            // getContentTop() returns 0 for a HEADERLESS panel regardless of its padding, so the
            // clamp in resized() went from load-bearing to defensive. This case is what would
            // notice if a header ever came back.
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            for (const auto* field : fieldsOf(slot))
                expect(field->isVisible(), "a value field was hidden by the panel");

            for (const auto* label : labelsOf(slot))
                expect(label->isVisible(), "a descriptor label was hidden by the panel");
        }

        beginTest("the face has no padding");
        {
            // The slot fills the square the strip deposits it in. Three of the strip's own four
            // insets already stop applying to this slot -- it escapes to the border box on left,
            // top and bottom -- so an inset of its own would put the same gap back one level down,
            // and its outline would sit inside the box the tuning column's units draw theirs ON.
            //
            // Asserted through the two public bands rather than through the config, because the
            // claim is about the band the columns are laid out in, and a padding key resolving to
            // zero would satisfy a config check while an override left over somewhere still inset
            // the content.
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            expectEquals(slot.getContentBounds().toString(), slot.getBorderBounds().toString(),
                         "the locked slot still insets its own content");
        }

        beginTest("the three columns are centred in the full height");
        {
            // The exact inverse of the case this replaces, and deliberately so. That case asserted
            // the top gap EXCEEDED the bottom gap by a reserved band; the band went with the arrow
            // on 2026-09-06, and a reservation whose recorded reason is no longer true is worse
            // than none, because the next reader trusts it.
            //
            // This is what fails if any reservation survives -- an 18px band in a 76px slot puts the
            // group 9px below centre, which is the asymmetry the developer chose against. Swept
            // across heights, since a reservation is a constant offset and vanishes into rounding
            // at exactly one convenient size.
            for (const int height : { slotHeight, 60, 100, 140 })
            {
                HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                              processor.getParameterRegistry());
                slot.setBounds(0, 0, slotWidth(), height);

                int highest = height;
                int lowest = 0;

                for (const auto* child : slot.getChildren())
                {
                    highest = juce::jmin(highest, child->getY());
                    lowest = juce::jmax(lowest, child->getBottom());
                }

                const int topGap = highest;
                const int bottomGap = height - lowest;

                // One pixel of slack for an odd remainder, which the centring splits unevenly. That
                // is the whole tolerance: anything larger is a reservation, not rounding.
                expect(std::abs(topGap - bottomGap) <= 1,
                       "the columns are not centred at height " + juce::String(height)
                           + ": top gap " + juce::String(topGap)
                           + " against bottom gap " + juce::String(bottomGap));
            }
        }

        beginTest("the slot's transformed bounds are its footprint under a downscale");
        {
            // The other half of the strip's own case, asserted from the slot's side. Below a step of
            // 1.0 the slot's LOGICAL width stays the authored constant and a transform does the
            // shrinking -- which is what keeps its own interior laying out at the size it was
            // designed against, exactly as the tuning column above it does.
            //
            // Placed through a real strip rather than by hand: the claim is that the strip places it
            // by the shared footprint rule, and a setBounds() here would be asserting against this
            // test's own arithmetic instead.
            ScopedEditorScale scale(0.5f);

            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            auto* placed = lockedSlotOf(strip);
            expect(placed != nullptr, "the strip did not build a locked slot");

            if (placed == nullptr)
                return;

            expectEquals(placed->getBoundsInParent().toString(),
                         strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex).toString(),
                         "the slot's on-screen rectangle is not the footprint the strip computed");
            expect(! placed->getTransform().isIdentity(),
                   "the slot carries no transform at half scale, so it was placed unscaled");

            // NOT the authored 200. The strip hands this slot a footprint one column wider than its
            // fixed width -- an unscaled outline pixel, the same kind of number as the row divider's
            // single row -- so the footprint is divided out on both axes rather than snapped to the
            // authored constant. The slot therefore lays its three columns out across 202 logical
            // pixels at half scale, which is the price of that column surviving the downscale.
            const auto footprint = strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex);

            expectEquals(placed->getWidth(), (int) std::round((float) footprint.getWidth() / 0.5f),
                         "the slot's logical width is not its footprint divided by the step");
            expect(placed->getWidth() != slotWidth(),
                   "the logical width came out as the authored constant, so the extra column was "
                   "snapped away");
        }

        beginTest("the slot is fixed to the tuning column's width, and to no height");
        {
            // Reverses the old contract, which was that a slot declares no size at all and the strip
            // divides the bar evenly. The locked slot is the exception now, and the number's job is
            // alignment: it sits directly under the tuning column and has to line up with it.
            //
            // Asserted against the tuning panel's own width rather than against the literal 200,
            // because agreeing with that column IS the requirement -- a test restating the number
            // would pass while the two drifted apart.
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());

            const auto tuningWidth = ConfigFactory::getInstance()
                                         .getPanelConfig(ConfigKeys::TuningPanel)
                                         .getFixedWidth();

            expect(tuningWidth.has_value(), "the tuning column declares no width to line up with");
            expect(slot.getFixedWidth().has_value(),
                   "the locked slot declares no fixed width, so the strip cannot place it");
            expectEquals(slot.getFixedWidth().value_or(-1), tuningWidth.value_or(-2),
                         "the locked slot is not the tuning column's width");

            // Height is still the strip's to decide: the bar is one row and every slot in it fills
            // that row's height.
            expect(! slot.getFixedHeight().has_value(),
                   "the locked slot must not declare a fixed height");
        }

        beginTest("the three descriptors are Title Case, abbreviations intact");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth(), slotHeight);

            // Literal strings rather than a case predicate: a predicate passes on "Randomize" as
            // readily as on "Random", and the abbreviation is as much of the contract as the case
            // -- the column is ~55px and drawText clips with an ellipsis rather than shrinking.
            auto labels = labelsOf(slot);
            sortByX(labels);

            expectEquals((int) labels.size(), 3, "expected three descriptors");

            if (labels.size() == 3)
            {
                expectEquals(labels[0]->getText(), juce::String("Phase"));
                expectEquals(labels[1]->getText(), juce::String("Random"));
                expectEquals(labels[2]->getText(), juce::String("Count"));
            }
        }
    }

private:
    /**
        The width the chain frame hands this slot, asked of the config that owns it.

        It used to be a restated 175, because the strip that owned the arithmetic did not exist yet.
        It does now, and the number is the slot's own fixed width rather than a share of the bar.
    */
    static int slotWidth()
    {
        return ConfigFactory::getInstance()
            .getPanelConfig(ConfigKeys::HarmonicGlobalsPanel)
            .getFixedWidth().value_or(0);
    }

    /** The height the generator's lower row gives the bar, and therefore this slot. */
    static constexpr int slotHeight = 76;

    /** The locked slot under a strip, found by type -- a strip builds exactly one. */
    static HarmonicGlobalsComponent* lockedSlotOf(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
            if (auto* slot = dynamic_cast<HarmonicGlobalsComponent*>(child))
                return slot;

        return nullptr;
    }

    /** Sets a parameter the way a host would, so the value goes through its own range and step. */
    static void poseParameter(juce::AudioProcessorValueTreeState& apvts,
                              const juce::String& id, float value)
    {
        auto* parameter = apvts.getParameter(id);
        jassert(parameter != nullptr);

        const auto& range = parameter->getNormalisableRange();
        parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
    }

    static std::vector<TextLabelDraggableComponent*> fieldsOf(const juce::Component& parent)
    {
        std::vector<TextLabelDraggableComponent*> found;

        for (auto* child : parent.getChildren())
            if (auto* field = dynamic_cast<TextLabelDraggableComponent*>(child))
                found.push_back(field);

        return found;
    }

    static std::vector<TextLabelStaticComponent*> labelsOf(const juce::Component& parent)
    {
        std::vector<TextLabelStaticComponent*> found;

        for (auto* child : parent.getChildren())
            if (auto* label = dynamic_cast<TextLabelStaticComponent*>(child))
                found.push_back(label);

        return found;
    }

    /**
        The field bound to `parameterID`, or nullptr.

        Matched on the parameter's own display name rather than on child order, because order is a
        layout detail and a case that follows it silently starts asserting about a different
        control the first time the face is rearranged.
    */
    static TextLabelDraggableComponent* fieldFor(juce::Component& parent,
                                                 const juce::String& parameterID)
    {
        for (auto* field : fieldsOf(parent))
            if (auto* editable = field->getEditableParameter())
                if (editable->getName(64) == expectedNameFor(parameterID))
                    return field;

        return nullptr;
    }

    /** The display name each of the three parameters was registered under. */
    static juce::String expectedNameFor(const juce::String& parameterID)
    {
        if (parameterID == ParameterConfigs::basicsPhaseID)     return "Harmonic Phase";
        if (parameterID == ParameterConfigs::basicsRandomizeID) return "Phase Randomization";
        if (parameterID == ParameterConfigs::basicsCountID)     return "Harmonic Count";

        jassertfalse;
        return {};
    }

    /** `parameterID`'s field's current value, denormalised into the parameter's own units. */
    float plainValueOf(juce::Component& parent, const juce::String& parameterID)
    {
        auto* field = fieldFor(parent, parameterID);

        if (field == nullptr || field->getEditableParameter() == nullptr)
        {
            expect(false, "no field bound to " + parameterID);
            return 0.0f;
        }

        auto* editable = field->getEditableParameter();
        return editable->getNormalisableRange().convertFrom0to1(editable->getValue());
    }

    /** The unit suffix `parameterID`'s field prints after its value. */
    juce::String unitOf(juce::Component& parent, const juce::String& parameterID)
    {
        auto* field = fieldFor(parent, parameterID);

        if (field == nullptr || field->getEditableParameter() == nullptr)
        {
            expect(false, "no field bound to " + parameterID);
            return {};
        }

        return field->getEditableParameter()->getLabel();
    }

    void expectRange(juce::Component& parent, const juce::String& parameterID,
                     const float expectedMin, const float expectedMax)
    {
        auto* field = fieldFor(parent, parameterID);

        if (field == nullptr || field->getEditableParameter() == nullptr)
        {
            expect(false, "no field bound to " + parameterID);
            return;
        }

        const auto range = field->getEditableParameter()->getNormalisableRange();

        expectWithinAbsoluteError(range.start, expectedMin, 0.001f, parameterID + " starts elsewhere");
        expectWithinAbsoluteError(range.end, expectedMax, 0.001f, parameterID + " ends elsewhere");
    }

    template <typename ComponentType>
    static void sortByX(std::vector<ComponentType*>& components)
    {
        std::sort(components.begin(), components.end(),
                  [](const ComponentType* a, const ComponentType* b) { return a->getX() < b->getX(); });
    }
};

static HarmonicGlobalsTests harmonicGlobalsTests;
