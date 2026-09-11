/*
  ==============================================================================

    TuningPanelComponentTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"
#include "PluginProcessor.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/TuningPanelComponent.h"
#include "Graphics/Units/MusicalScaleComponent.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Units/TuningComponent.h"

#include <algorithm>
#include <cmath>
#include <vector>

//==============================================================================

/**
    Covers the post-reversal contract of TuningPanelComponent: that it computes no scale of its own.

    The four cases pin down the three things that replaced the deleted local mechanism -- its fixed
    width is a plain passthrough of the authored constant regardless of its own current size, its
    child never carries a transform of its own, and as a real row member the parent's global step
    scales the whole subtree at once. The fourth checks the consequence a sibling sees: the harmonic
    editor absorbs exactly the width that the panel's shrink freed.

    Drives the global scale singleton to set up each case, and resets it to the reference size
    between them, so the cases stay independent.
*/
class TuningPanelComponentTests  : public juce::UnitTest
{
public:
    TuningPanelComponentTests() : juce::UnitTest("TuningPanelComponent", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        // One watcher for every case. Its timer never fires here -- a unit-test host runs no message
        // loop -- and nothing in this file asserts a poll; it exists because the scale unit inside
        // the panel needs somewhere to register, and it must outlive every panel built below.
        DomainStateWatcher watcher { processor.getDomainStateRegistry() };

        beginTest("getFixedWidth() is a plain passthrough of the config's authored constant, regardless of this panel's own size");
        {
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher);

            panel.setSize(200, 240);
            expectEquals(*panel.getFixedWidth(), 200, "unaffected by a comfortable size");

            panel.setSize(50, 10);
            expectEquals(*panel.getFixedWidth(), 200, "unaffected even when the panel itself is tiny -- no internal "
                         "starvation logic left to react to it (2026-07-12 simplification)");
        }

        beginTest("resized(): TuningComponent never carries a transform of its own, regardless of this panel's own current size");
        {
            // The key invariant that prevents the earlier compounding-transform bug: this panel
            // must never apply any scaling of its own -- resized() only ever calls plain
            // setBounds() on TuningComponent, never setTransform(). Whatever global step this
            // panel's own *parent* layoutRow() call eventually applies to the panel as a whole
            // cascades down to TuningComponent automatically (a JUCE transform affects everything
            // painted inside a component), so a second transform here would compound. (Width/
            // position aren't asserted here -- resized()'s plain removeFromTop() naturally
            // mirrors whatever width this panel *currently* has, which is only ever its authored
            // 200 in the real production path, i.e. once actually sized by a real layoutRow()
            // call -- see the next test.)
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher);

            for (auto size : { juce::Point<int>(200, 240), juce::Point<int>(50, 10), juce::Point<int>(500, 500) })
            {
                panel.setSize(size.x, size.y);

                // Found by type rather than by index: the panel holds two units as of 2026-09-05,
                // and an index would silently start meaning the other one.
                auto* tuning = childOfType<TuningComponent>(panel);
                auto* scale = childOfType<MusicalScaleComponent>(panel);

                expect(tuning != nullptr && scale != nullptr, "the panel did not build both units");

                if (tuning != nullptr)
                    expect(tuning->getTransform().isIdentity(), "TuningComponent must never carry its own transform");

                if (scale != nullptr)
                    expect(scale->getTransform().isIdentity(), "MusicalScaleComponent must never carry its own transform");
            }
        }

        beginTest("as a real layoutRow() row member, the global step scales the whole panel -- TuningComponent cascades with it");
        {
            // Confirms the cascade actually works end to end: TuningPanelComponent itself gets
            // exactly one transform (applied by its parent's layoutRow() call, same as any other
            // fixed-axis component), and TuningComponent inside it -- carrying no transform of
            // its own -- visually shrinks along with it purely because JUCE applies a
            // component's transform to everything painted inside it. This is what closes off the
            // earlier double-scaling bug: there is exactly one transform application point.
            // 910/1300 is exactly 0.7, a real ladder rung.
            GlobalScaleManager::getInstance().updateFromEditorWidth(910);

            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher);
            const std::vector<LayoutParticipant*> children { &panel };
            panel.layoutRow(children, { 0, 0, 1000, 1000 });

            expectWithinAbsoluteError(std::sqrt(std::abs(panel.getTransform().getDeterminant())), 0.7f, 0.0001f,
                                       "the panel itself must carry exactly one 0.7 transform");

            // By type rather than by index, for the same reason as above: the panel holds two units.
            auto* tuning = childOfType<TuningComponent>(panel);
            expect(tuning != nullptr, "TuningComponent not found among the panel's children");
            if (tuning != nullptr)
            {
                expect(tuning->getTransform().isIdentity(),
                       "TuningComponent itself must still carry no transform -- it inherits the panel's, not its own on top");

                const auto panelFootprint = panel.getBoundsInParent();
                expectEquals(panelFootprint.getWidth(), 140, "panel footprint: 0.7 * 200 == 140 -- not compounded further");
            }

            GlobalScaleManager::getInstance().updateFromEditorWidth(Constants::width);
        }

        beginTest("the scale unit sits above the tuning unit, both top-anchored");
        {
            // The order is the developer's, and it inverts what this panel held until 2026-09-05:
            // tuning was at the top with the lower half reserved, and the reserved slot was filled
            // by moving tuning DOWN into it. The stack reads bottom-up as the pitch pipeline --
            // tuning's offsets are applied to the pitch before the scale snaps it.
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher);
            panel.setSize(200, 300);

            auto* scale = childOfType<MusicalScaleComponent>(panel);
            auto* tuning = childOfType<TuningComponent>(panel);

            expect(scale != nullptr && tuning != nullptr, "the panel did not build both units");

            if (scale == nullptr || tuning == nullptr)
                return;

            expectEquals(scale->getY(), 0, "the scale unit is not anchored to the panel's own top");
            expectEquals(tuning->getY(), scale->getBottom(), "the two units do not stack without a gap");
            expect(tuning->getBottom() < panel.getHeight(), "the pair fills the panel rather than leaving slack");
        }

        beginTest("both units keep their own authored sizes whatever the panel's height");
        {
            // The developer's explicit constraint, and the thing a future "make it fill the panel"
            // change would quietly break. Read from the components rather than restated, so
            // retuning either config moves this case with it rather than breaking it.
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher);

            for (const int height : { 130, 300, 700 })
            {
                panel.setSize(200, height);

                auto* scale = childOfType<MusicalScaleComponent>(panel);
                auto* tuning = childOfType<TuningComponent>(panel);

                if (scale == nullptr || tuning == nullptr)
                    return;

                expectEquals(scale->getHeight(), *scale->getFixedHeight(), "the scale unit stretched");
                expectEquals(tuning->getHeight(), *tuning->getFixedHeight(), "the tuning unit stretched");
                expectEquals(scale->getBounds().getHeight(), tuning->getBounds().getHeight(),
                             "the pair's heights disagree, so the stack is no longer symmetrical");
            }
        }

        beginTest("OvertoneComponent: harmonicEditor absorbs exactly the width tuningPanel's global-step shrink freed");
        {
            // 910/1300 is exactly 0.7, a real ladder rung.
            GlobalScaleManager::getInstance().updateFromEditorWidth(910);

            DomainStateWatcher watcher { processor.getDomainStateRegistry() };
            OvertoneComponent overtone(ConfigKeys::OvertoneComponent, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher,
                                       processor.getGeneratorOutputTap());
            overtone.setBounds(0, 0, 1200, 400);

            TuningPanelComponent* tuningPanel = nullptr;
            HarmonicEditor* harmonicEditor = nullptr;
            for (auto* child : overtone.getChildren())
            {
                if (auto* asTuningPanel = dynamic_cast<TuningPanelComponent*>(child))
                    tuningPanel = asTuningPanel;
                else if (auto* asHarmonicEditor = dynamic_cast<HarmonicEditor*>(child))
                    harmonicEditor = asHarmonicEditor;
            }

            expect(tuningPanel != nullptr, "tuningPanel not found among OvertoneComponent's children");
            expect(harmonicEditor != nullptr, "harmonicEditor not found among OvertoneComponent's children");

            if (tuningPanel != nullptr && harmonicEditor != nullptr)
            {
                const auto tuningFootprint = tuningPanel->getBoundsInParent();
                const auto harmonicFootprint = harmonicEditor->getBoundsInParent();

                expectEquals(tuningFootprint.getWidth(), 140, "tuningPanel's own row footprint: 0.7 * 200 == 140");
                expectEquals(harmonicFootprint.getX(), tuningFootprint.getRight(),
                             "harmonicEditor must start exactly where tuningPanel's shrunk footprint ends -- no dead zone");
            }

            GlobalScaleManager::getInstance().updateFromEditorWidth(Constants::width);
        }

        beginTest("both units split at the same x, swept across widths");
        {
            // The finding itself: the two are stacked and drawn as one column, so an 8px
            // disagreement between their label bands reads as a misalignment rather than as two
            // units. Swept rather than sampled at the 200 they happen to share, because two
            // authored numbers can agree at one width and nowhere else.
            MusicalScaleComponent scale(ConfigKeys::MusicalScaleComponent,
                                        processor.getDomainStateRegistry(), watcher);
            TuningComponent tuning(ConfigKeys::TuningComponent, processor.getParameterRegistry());

            for (int contentWidth = 40; contentWidth <= 400; ++contentWidth)
            {
                poseContentWidth(scale, contentWidth);
                poseContentWidth(tuning, contentWidth);

                expectEquals(scale.getContentBounds().getWidth(), tuning.getContentBounds().getWidth(),
                             "the two units' padding disagrees, so no label band could line them up");
                expectEquals(labelBandOf(scale), labelBandOf(tuning),
                             "the label bands disagree at content width " + juce::String(contentWidth));
            }
        }

        beginTest("the band is never wider than the content");
        {
            // Degenerate widths included: a band wider than the unit's own content leaves the
            // control a negative width, which reads as a missing control rather than a cramped one.
            MusicalScaleComponent scale(ConfigKeys::MusicalScaleComponent,
                                        processor.getDomainStateRegistry(), watcher);
            TuningComponent tuning(ConfigKeys::TuningComponent, processor.getParameterRegistry());

            for (int width = 0; width <= 400; ++width)
            {
                scale.setBounds(0, 0, width, 60);
                tuning.setBounds(0, 0, width, 60);

                expect(labelBandOf(scale) >= 0 && labelBandOf(scale) <= scale.getContentBounds().getWidth(),
                       "the scale unit's band escaped its content at width " + juce::String(width));
                expect(labelBandOf(tuning) >= 0 && labelBandOf(tuning) <= tuning.getContentBounds().getWidth(),
                       "the tuning unit's band escaped its content at width " + juce::String(width));
            }
        }

        beginTest("the band is 56 at the units' shared 200px width");
        {
            // Stated as a literal rather than derived from labelBandWidth(), so the number is
            // pinned by something other than the function under test.
            MusicalScaleComponent scale(ConfigKeys::MusicalScaleComponent,
                                        processor.getDomainStateRegistry(), watcher);
            TuningComponent tuning(ConfigKeys::TuningComponent, processor.getParameterRegistry());

            scale.setBounds(0, 0, 200, 60);
            tuning.setBounds(0, 0, 200, 60);

            expectEquals(labelBandOf(scale), 56);
            expectEquals(labelBandOf(tuning), 56);
        }

        beginTest("the tuning unit's own layout is unchanged");
        {
            // The refactor must not move the unit that was already correct: it is the constrained
            // one -- its value field has to fit "-100 ct" and its descriptor "Semitone" -- so the
            // direction of the adoption is the scale unit's to take.
            TuningComponent tuning(ConfigKeys::TuningComponent, processor.getParameterRegistry());
            tuning.setBounds(0, 0, 200, 60);

            const auto labels = sortedByX(childrenOfType<TextLabelStaticComponent>(tuning));
            const auto fields = sortedByX(childrenOfType<TextLabelDraggableComponent>(tuning));

            expectEquals((int) labels.size(), 5, "the unit no longer builds five descriptors");
            expectEquals((int) fields.size(), 5, "the unit no longer builds five fields");

            if (labels.size() != 5 || fields.size() != 5)
                return;

            // The left column's top row -- descriptor beside field -- and the right column's own
            // left edge, which is what the 0.6 split and the 10px middle gap decide between them.
            expect(labels[0]->getBounds() == juce::Rectangle<int>(1, 1, 56, 19),
                   "the octave descriptor moved: " + labels[0]->getBounds().toString());
            expect(fields[0]->getBounds() == juce::Rectangle<int>(57, 1, 57, 19),
                   "the octave field moved: " + fields[0]->getBounds().toString());
            expectEquals(labels[3]->getX(), 124, "the right column's left edge moved");
            expectEquals(labels[3]->getWidth(), 75, "the right column's width changed");
        }
    }

private:
    /**
        The width of the descriptor column `unit` takes off the left of its rows.

        Measured as the leftmost descriptor's width, which is the only handle there is -- neither
        unit vends its split, and the tuning unit's right column has descriptors of its own that a
        plain first-child lookup would find instead.
    */
    static int labelBandOf(const juce::Component& unit)
    {
        const auto labels = sortedByX(childrenOfType<TextLabelStaticComponent>(unit));

        return labels.empty() ? -1 : labels.front()->getWidth();
    }

    /** Sizes `unit` so its padded content is exactly `contentWidth` wide. */
    static void poseContentWidth(juce::Component& unit, const int contentWidth)
    {
        auto& participant = dynamic_cast<LayoutParticipant&>(unit);

        unit.setBounds(0, 0, contentWidth, 60);

        // The padding is asked of the unit rather than restated, so retuning either unit's edge
        // config moves the sweep with it instead of silently comparing two different widths.
        unit.setBounds(0, 0, contentWidth + (contentWidth - participant.getContentBounds().getWidth()), 60);
    }

    /** Every child of type T, in child order. */
    template <typename T>
    static std::vector<T*> childrenOfType(const juce::Component& parent)
    {
        std::vector<T*> found;

        for (auto* child : parent.getChildren())
            if (auto* typed = dynamic_cast<T*>(child))
                found.push_back(typed);

        return found;
    }

    /** `components` ordered left to right, so a case can name one by column. */
    template <typename T>
    static std::vector<T*> sortedByX(std::vector<T*> components)
    {
        std::stable_sort(components.begin(), components.end(),
                         [](const juce::Component* a, const juce::Component* b) { return a->getX() < b->getX(); });

        return components;
    }

    /** The first child of type T, or nullptr. Neither the panel nor its units vend accessors. */
    template <typename T>
    static T* childOfType(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
            if (auto* found = dynamic_cast<T*>(child))
                return found;

        return nullptr;
    }
};

static TuningPanelComponentTests tuningPanelComponentTests;
