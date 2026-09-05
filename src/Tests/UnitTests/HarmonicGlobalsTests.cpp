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
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"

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
            slot.setBounds(0, 0, slotWidth, slotHeight);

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
            slot.setBounds(0, 0, slotWidth, slotHeight);

            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsPhaseID), 90.0f, 0.05f);
            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsRandomizeID), 25.0f, 0.05f);
            expectWithinAbsoluteError(plainValueOf(slot, ParameterConfigs::basicsCountID), 64.0f, 0.5f);
        }

        beginTest("a parameter moving underneath the slot moves the field");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth, slotHeight);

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
            slot.setBounds(0, 0, slotWidth, slotHeight);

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
            slot.setBounds(0, 0, slotWidth, slotHeight);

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
            slot.setBounds(0, 0, slotWidth, slotHeight);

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

        beginTest("nothing is laid out into the header");
        {
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());
            slot.setBounds(0, 0, slotWidth, slotHeight);

            // The panel hides a child sitting above its content top rather than complaining, so a
            // face laid out from the wrong rectangle still passes every geometric check above.
            for (const auto* field : fieldsOf(slot))
                expect(field->isVisible(), "a value field was swallowed by the header");

            for (const auto* label : labelsOf(slot))
                expect(label->isVisible(), "a descriptor label was swallowed by the header");
        }

        beginTest("the slot claims no fixed size, so the strip decides its width");
        {
            // The contract the chain frame depends on. A slot's width is derived by the strip
            // dividing what is left after its gutters, so a fixed width here would put two owners
            // on one number and leave whichever ran last to win.
            HarmonicGlobalsComponent slot(ConfigKeys::HarmonicGlobalsComponent,
                                          processor.getParameterRegistry());

            expect(! slot.getFixedWidth().has_value(),
                   "the locked slot must not declare a fixed width");
            expect(! slot.getFixedHeight().has_value(),
                   "the locked slot must not declare a fixed height");
        }
    }

private:
    // The slot size the chain frame will hand out. Restated here rather than read from a config,
    // because the strip that owns the arithmetic does not exist yet -- point this at it once it does.
    static constexpr int slotWidth = 175;
    static constexpr int slotHeight = 76;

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
