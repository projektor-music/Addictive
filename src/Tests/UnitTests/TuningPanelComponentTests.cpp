#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"
#include "PluginProcessor.h"
#include "Generators/OvertoneGenerator/TuningPanelComponent.h"
#include "Generators/OvertoneGenerator/OvertoneComponent.h"
#include "Generators/OvertoneGenerator/Units/HarmonicEditor.h"
#include "Graphics/Units/TuningComponent.h"

//==============================================================================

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

        beginTest("getFixedWidth() reports the plain authored width when height comfortably fits");
        {
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());
            panel.setSize(200, 240);   // plenty of height for TuningComponent's own 60px

            expectEquals(*panel.getFixedWidth(), 200);
        }

        beginTest("getFixedWidth() shrinks in step with TuningComponent's own internal starvation");
        {
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());
            panel.setSize(200, 30);   // below TuningComponent's fixed 60px height -- forces a step

            // 0.5 * 60 == 30 fits, 0.6 * 60 == 36 doesn't -- pins the step at exactly 0.5.
            expectEquals(*panel.getFixedWidth(), 100, "200 * 0.5 == 100");
        }

        beginTest("resized(): TuningComponent also scale-steps down when this panel's own WIDTH is starved");
        {
            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());
            panel.setSize(140, 240);   // width below TuningComponent's fixed 200px; height comfortable

            auto* tuning = dynamic_cast<TuningComponent*>(panel.getChildren()[0]);
            expect(tuning != nullptr, "TuningComponent not found as panel's first child");

            if (tuning != nullptr)
            {
                const auto footprint = tuning->getBoundsInParent();
                // 0.7 * 200 == 140 fits, 0.8 * 200 == 160 doesn't -- pins the step at exactly 0.7.
                expectEquals(footprint.getWidth(), 140, "TuningComponent's own footprint must shrink to fit the panel's narrower width");
                expectEquals(footprint.getHeight(), 42, "uniform scale: height shrinks by the same 0.7 step (0.7 * 60 == 42)");
            }
        }

        beginTest("OvertoneComponent: harmonicEditor absorbs exactly the width tuningPanel's own starvation freed");
        {
            OvertoneComponent overtone(ConfigKeys::OscillatorPanel, processor.getParameterRegistry());

            // First pass establishes tuningPanel's own height at a value too short for
            // TuningComponent's fixed 60px (getFixedWidth() is one pass behind by design -- see
            // TuningPanelComponent.h's own doc comment -- so this needs two resize passes at the
            // same short height for the width claim to have caught up).
            overtone.setBounds(0, 0, 1200, 80);
            overtone.setBounds(0, 0, 1201, 80);   // trivially different size to force a second real pass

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

                expect(tuningFootprint.getWidth() < 200, "tuningPanel's own row claim must have shrunk below its authored 200px");
                expectEquals(harmonicFootprint.getX(), tuningFootprint.getRight(),
                             "harmonicEditor must start exactly where tuningPanel's shrunk footprint ends -- no dead zone");
            }
        }

        beginTest("the global (editor-wide) scale reaches TuningComponent even when local row space is generous");
        {
            // width ratio 0.7 (910 / 1300), height ratio 1.0 -- global scale pins at 0.7. This is
            // the scenario the app's own resize limits can't reach locally (tuningPanel's 200px +
            // outputSectionPanel's 150px always comfortably fit the row at every reachable window
            // width -- see the resizes plan's own diagnostic finding), but the global scale must
            // still apply since it tracks the *editor's* overall size, not any one row's local
            // contention.
            GlobalScaleManager::getInstance().updateFromEditorSize(910, Constants::height);

            TuningPanelComponent panel(ConfigKeys::TuningPanel, processor.getParameterRegistry());
            panel.setSize(200, 240);   // plenty of *local* room on both axes -- only the global scale should bind

            auto* tuning = dynamic_cast<TuningComponent*>(panel.getChildren()[0]);
            expect(tuning != nullptr, "TuningComponent not found as panel's first child");

            if (tuning != nullptr)
            {
                const auto footprint = tuning->getBoundsInParent();
                expectEquals(footprint.getWidth(), 140, "0.7 * 200 == 140, driven by the global scale alone");
                expectEquals(footprint.getHeight(), 42, "uniform scale: 0.7 * 60 == 42");
            }

            // Restore the default so this singleton's state doesn't leak into later tests.
            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }
    }
};

static TuningPanelComponentTests tuningPanelComponentTests;
