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
#include "Generate/Overtone/TuningPanelComponent.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Units/TuningComponent.h"

#include <cmath>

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

        beginTest("getFixedWidth() is a plain passthrough of the config's authored constant, regardless of this panel's own size");
        {
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());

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
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());

            for (auto size : { juce::Point<int>(200, 240), juce::Point<int>(50, 10), juce::Point<int>(500, 500) })
            {
                panel.setSize(size.x, size.y);

                auto* tuning = dynamic_cast<TuningComponent*>(panel.getChildren()[0]);
                expect(tuning != nullptr, "TuningComponent not found as panel's first child");
                if (tuning != nullptr)
                    expect(tuning->getTransform().isIdentity(), "TuningComponent must never carry its own transform");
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
            GlobalScaleManager::getInstance().updateFromEditorSize(910, Constants::height);

            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());
            const std::vector<LayoutParticipant*> children { &panel };
            panel.layoutRow(children, { 0, 0, 1000, 1000 });

            expectWithinAbsoluteError(std::sqrt(std::abs(panel.getTransform().getDeterminant())), 0.7f, 0.0001f,
                                       "the panel itself must carry exactly one 0.7 transform");

            auto* tuning = dynamic_cast<TuningComponent*>(panel.getChildren()[0]);
            expect(tuning != nullptr, "TuningComponent not found as panel's first child");
            if (tuning != nullptr)
            {
                expect(tuning->getTransform().isIdentity(),
                       "TuningComponent itself must still carry no transform -- it inherits the panel's, not its own on top");

                const auto panelFootprint = panel.getBoundsInParent();
                expectEquals(panelFootprint.getWidth(), 140, "panel footprint: 0.7 * 200 == 140 -- not compounded further");
            }

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("OvertoneComponent: harmonicEditor absorbs exactly the width tuningPanel's global-step shrink freed");
        {
            // 910/1300 is exactly 0.7, a real ladder rung.
            GlobalScaleManager::getInstance().updateFromEditorSize(910, Constants::height);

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

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }
    }
};

static TuningPanelComponentTests tuningPanelComponentTests;
