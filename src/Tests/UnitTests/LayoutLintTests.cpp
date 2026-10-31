/*
  ==============================================================================

    LayoutLintTests.cpp
    Created: 28 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <typeinfo>
#include <vector>

#include "Core/Managers/FontManager.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Core/Util/Constants.h"
#include "Effects/Canvas/EffectsCanvasComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/TextBearing.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationTargets.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================

namespace
{
    /** The clearance the design standard asks between an outline's inner edge and its text. */
    constexpr float textClearance = 4.0f;

    /** The clearance the design standard asks between an outline's inner edge and an icon's glyph. */
    constexpr float iconClearance = 2.0f;

    /** How far short of a clearance a text may fall and still round to it on screen. */
    constexpr float clearanceTolerance = 0.5f;

    /** How far apart two sibling outlines may sit and still count as one row of controls. */
    constexpr int siblingGap = 6;

    /** How far two sibling outlines' tops may differ and still count as one row. */
    constexpr int sameTopTolerance = 1;

    /** A component's class name without the compiler's "class " prefix. */
    juce::String classNameOf(const juce::Component& component)
    {
        return juce::String(typeid(component).name()).replace("class ", "").replace("struct ", "");
    }

    /** `component`'s ancestry, root first, as class names with their titles. */
    juce::String pathOf(const juce::Component& component)
    {
        juce::StringArray parts;

        for (auto* node = &component; node != nullptr; node = node->getParentComponent())
            parts.insert(0, classNameOf(*node) + (node->getTitle().isNotEmpty() ? "(" + node->getTitle() + ")" : ""));

        return parts.joinIntoString(" > ");
    }

    /** Whether `component` is a viewport's content holder, whose child is meant to be larger than it. */
    bool isViewportContentHolder(const juce::Component& component)
    {
        auto* viewport = dynamic_cast<const juce::Viewport*>(component.getParentComponent());

        return viewport != nullptr && viewport->getViewedComponent() != nullptr
               && viewport->getViewedComponent()->getParentComponent() == &component;
    }

    /** Whether `component` pans over a plane larger than itself, so its children are meant to leave its bounds. */
    bool isPanSurface(const juce::Component& component)
    {
        return dynamic_cast<const EffectsCanvasComponent*>(&component) != nullptr;
    }

    /** The widest a run of `text` draws in `font`, measured by its glyphs' ink for an icon and by advance otherwise. */
    float measuredWidth(const juce::Font& font, const juce::String& text, const bool isIcon)
    {
        if (! isIcon)
            return juce::GlyphArrangement::getStringWidth(font, text);

        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText(font, text, 0.0f, 0.0f);

        return glyphs.getBoundingBox(0, -1, true).getWidth();
    }
}

//==============================================================================

/**
    The design standard's mechanical rules, checked over the whole editor at its three sizes and on all four tabs.

    Every expectation is an invariant the standard states -- a child inside its parent, text that fits its box and
    clears its outline, matching controls side by side -- rather than a value read off any one layout, so it holds
    whatever the layout becomes. There is no exemption list: a finding is fixed, never silenced.

    Deliberately not covered: anything a rule needs an eye for, which is the developer's manual pass.
*/
class LayoutLintTests : public juce::UnitTest
{
public:
    LayoutLintTests() : juce::UnitTest("Layout lint", "Graphics") {}

    void runTest() override
    {
        beginTest("every element meets the design standard's mechanical rules");

        // Every resize pass persists the window size, so the user's own is put back afterwards.
        auto& settings = UserSettingsManager::getInstance();
        settings.load(AddictiveAudioProcessorEditor::getSettingsFile());

        const int savedWidth = settings.getEditorWidth();
        const int savedHeight = settings.getEditorHeight();

        {
            AddictiveAudioProcessor processor;

            // One card of each type, so the rack has everything to lay out.
            processor.getModulatorRoster().add(ModulatorRoster::Type::Lfo);
            processor.getModulatorRoster().add(ModulatorRoster::Type::Envelope);
            processor.getModulatorRoster().add(ModulatorRoster::Type::ModWheel);

            // Two cards, so the Assign tab has something to lay out.
            processor.getModulationRouter().assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_OutputVolume, 0.5f, false);
            processor.getModulationRouter().assign(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent, 0.3f, true);

            AddictiveAudioProcessorEditor editor(processor);

            const std::vector<std::pair<int, int>> sizes { { Constants::minWidth, Constants::minHeight },
                                                           { Constants::width, Constants::height },
                                                           { Constants::maxWidth, Constants::maxHeight } };

            const std::vector<std::pair<AddictiveAudioProcessorEditor::Tab, juce::String>> tabs {
                { AddictiveAudioProcessorEditor::Tab::Generate, "Generate" },
                { AddictiveAudioProcessorEditor::Tab::Mix, "Mix" },
                { AddictiveAudioProcessorEditor::Tab::Effect, "Effect" },
                { AddictiveAudioProcessorEditor::Tab::Assign, "Assign" } };

            for (const auto& [width, height] : sizes)
            {
                for (const auto& [tab, tabName] : tabs)
                {
                    editor.setSize(width, height);
                    editor.selectTab(tab);

                    where = juce::String(width) + "x" + juce::String(height) + " on " + tabName;
                    lint(editor);
                }
            }
        }

        settings.setEditorWidth(savedWidth);
        settings.setEditorHeight(savedHeight);
        settings.save(AddictiveAudioProcessorEditor::getSettingsFile());
    }

private:
    /** The window size and tab the current pass runs at, for every finding's message. */
    juce::String where;

    /** Reports one finding, with the measurement that broke the rule. */
    void report(const juce::String& rule, const juce::Component& component, const juce::String& measured)
    {
        expect(false, rule + " at " + where + ": " + pathOf(component) + " [" + measured + "]");
    }

    /** Checks `parent`'s visible children against every rule, then recurses into each. */
    void lint(juce::Component& parent)
    {
        std::vector<juce::Component*> visible;

        for (auto* child : parent.getChildren())
            if (child->isVisible())
                visible.push_back(child);

        for (auto* child : visible)
        {
            // In the parent's coordinates, transform included, since layoutRow() shrinks a fixed-size child by transforming it.
            const auto placed = child->getBoundsInParent();

            if (! isViewportContentHolder(parent) && ! isPanSurface(parent) && ! parent.getLocalBounds().contains(placed))
                report("inside its parent", *child, placed.toString() + " in " + parent.getLocalBounds().toString());

            if (auto* text = dynamic_cast<TextBearing*>(child))
                lintText(*child, *text);
        }

        lintSiblings(visible);

        for (auto* child : visible)
            lint(*child);
    }

    /** The elision, clipping and outline-clearance rules for one text-drawing widget. */
    void lintText(const juce::Component& component, const TextBearing& text)
    {
        const auto drawn = text.getDrawnText();

        if (drawn.isEmpty())
            return;

        const auto font = text.getDrawnFont();
        const auto box = text.getTextBox();
        const int lines = juce::jmax(1, text.getTextMaxLines());
        // By font as well as by class, since a text button can draw an icon glyph.
        const bool isIcon = dynamic_cast<const ButtonIconComponent*>(&component) != nullptr
                            || font.getTypefaceName() == FontManager::getInstance().get(FontManager::Icon).getTypefaceName();
        const float width = measuredWidth(font, drawn, isIcon);

        if (width > (float) (box.getWidth() * lines))
            report("not elided", component, "\"" + drawn + "\" is " + juce::String(width, 1) + " in " + box.toString());

        if (font.getHeight() * (float) lines > (float) box.getHeight() + 0.5f)
            report("not clipped", component, juce::String(font.getHeight(), 1) + " tall in " + box.toString());

        const auto outline = text.getOutlineBox();
        const float thickness = text.getOutlineThickness();

        if (thickness <= 0.0f || outline.isEmpty())
            return;

        // Scaled with the editor's downscale for an untransformed widget, as its padding is; a transformed one is measured unscaled.
        const float step = component.isTransformed() ? 1.0f : GlobalScaleManager::getInstance().getScale();
        const float inner = thickness + (isIcon ? iconClearance : textClearance) * step - clearanceTolerance;
        const float lineWidth = juce::jmin(width, (float) box.getWidth());
        const auto justification = text.getTextJustification();

        float left = (float) box.getX();
        float right = left + lineWidth;

        if (justification.testFlags(juce::Justification::right))
        {
            right = (float) box.getRight();
            left = right - lineWidth;
        }
        else if (justification.testFlags(juce::Justification::horizontallyCentred))
        {
            left = (float) box.getCentreX() - lineWidth * 0.5f;
            right = left + lineWidth;
        }

        const bool checksLeft = ! justification.testFlags(juce::Justification::right);
        const bool checksRight = ! justification.testFlags(juce::Justification::left);

        if ((checksLeft && left < (float) outline.getX() + inner) || (checksRight && right > (float) outline.getRight() - inner))
            report("clear of its outline", component, "\"" + drawn + "\" spans " + juce::String(left, 1) + ".." + juce::String(right, 1)
                                                          + " in outline " + outline.toString() + " at " + juce::String(thickness, 1));
    }

    /** The matching rule for controls with outlines that sit side by side under one parent. */
    void lintSiblings(const std::vector<juce::Component*>& visible)
    {
        /** One outlined control, its outline in the parent's coordinates. */
        struct Outlined
        {
            juce::Component* component;
            juce::Rectangle<int> outline;
            bool isButton;
        };

        std::vector<Outlined> outlined;

        for (auto* child : visible)
            if (auto* text = dynamic_cast<TextBearing*>(child); text != nullptr && text->getOutlineThickness() > 0.0f
                                                                    && ! text->getOutlineBox().isEmpty())
                outlined.push_back({ child, (text->getOutlineBox() + child->getPosition()).toFloat()
                                                .transformedBy(child->getTransform()).getSmallestIntegerContainer(),
                                     dynamic_cast<ButtonTextComponent*>(child) != nullptr
                                         || dynamic_cast<ButtonIconComponent*>(child) != nullptr });

        for (size_t a = 0; a < outlined.size(); ++a)
        {
            for (size_t b = a + 1; b < outlined.size(); ++b)
            {
                const auto& first = outlined[a];
                const auto& second = outlined[b];

                if (std::abs(first.outline.getY() - second.outline.getY()) > sameTopTolerance)
                    continue;

                const int gap = juce::jmax(second.outline.getX() - first.outline.getRight(),
                                           first.outline.getX() - second.outline.getRight());

                if (gap < 0 || gap > siblingGap)
                    continue;

                if (first.outline.getHeight() != second.outline.getHeight())
                    report("siblings match in height", *second.component, first.outline.toString() + " beside " + second.outline.toString());
                else if (first.isButton && second.isButton && first.outline.getWidth() != second.outline.getWidth())
                    report("siblings match in width", *second.component, first.outline.toString() + " beside " + second.outline.toString());
            }
        }
    }
};

static LayoutLintTests layoutLintTests;
