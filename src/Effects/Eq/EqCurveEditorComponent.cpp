/*
  ==============================================================================

    EqCurveEditorComponent.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EqCurveEditorComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Eq/EqVisualizerComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

#include <cmath>

//==============================================================================

namespace
{
    /** 15 Hz from the watcher's ~60 Hz tick. */
    constexpr int repaintDivisor = 4;
    constexpr float grabRadius = 8.0f;
    constexpr double octaveStep = 1.0 / 24.0, gainStep = 0.5, fineDivisor = 4.0;
    /** How far one unit of wheel delta moves Q, in octaves. */
    constexpr double wheelOctaves = 2.0;

    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }

    bool isCut(const EqBandType type) noexcept
    {
        return type == EqBandType::LowCut || type == EqBandType::HighCut;
    }

    /** A folder of leaves whose ids are `prefix` and each index. */
    MenuNode folderOf(const juce::String& label, const juce::String& prefix, const std::vector<juce::String>& labels)
    {
        MenuNode folder;
        folder.label = label;

        for (size_t index = 0; index < labels.size(); ++index)
        {
            MenuNode leaf;
            leaf.label = labels[index];
            leaf.id = prefix + juce::String((int) index);
            folder.children.push_back(leaf);
        }

        return folder;
    }
}

EqCurveEditorComponent::EqCurveEditorComponent(const EffectFaceConfig& configToUse, const int slotToUse, EffectUiContext& contextToUse)
    : config(configToUse),
      slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle("EQ curve");
    ManualAnchor::set(*this, ManualAnchors::eqCurve);

    bandMenu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(ConfigKeys::EffectsCanvasMenuDropdown));
    bandMenu->onDismiss = [this] { bandMenu->hide(); };

    context.watcher.watchTick(this, repaintDivisor, [this] { repaint(); });
}

EqCurveEditorComponent::~EqCurveEditorComponent()
{
    context.watcher.unwatchAll(this);
}

juce::Rectangle<float> EqCurveEditorComponent::plotArea() const
{
    return getLocalBounds().toFloat().reduced(1.0f);
}

float EqCurveEditorComponent::xForHz(const double hz) const
{
    const auto area = plotArea();
    const double proportion = std::log(juce::jlimit(EqVisualizerComponent::minHz, EqVisualizerComponent::maxHz, hz) / EqVisualizerComponent::minHz)
                              / std::log(EqVisualizerComponent::maxHz / EqVisualizerComponent::minHz);
    return area.getX() + (float) proportion * area.getWidth();
}

double EqCurveEditorComponent::hzForX(const float x) const
{
    const auto area = plotArea();
    const double proportion = juce::jlimit(0.0, 1.0, (double) ((x - area.getX()) / juce::jmax(1.0f, area.getWidth())));
    return EqVisualizerComponent::minHz * std::pow(EqVisualizerComponent::maxHz / EqVisualizerComponent::minHz, proportion);
}

float EqCurveEditorComponent::yForDb(const double db) const
{
    const auto area = plotArea();
    const auto range = (float) EqVisualizerComponent::rangeDb;
    return juce::jmap((float) juce::jlimit(-EqVisualizerComponent::rangeDb, EqVisualizerComponent::rangeDb, db), range, -range,
                      area.getY(), area.getBottom());
}

double EqCurveEditorComponent::dbForY(const float y) const
{
    const auto area = plotArea();
    const auto range = (float) EqVisualizerComponent::rangeDb;
    return (double) juce::jlimit(-range, range, juce::jmap(y, area.getY(), area.getBottom(), range, -range));
}

float EqCurveEditorComponent::bandValue(const int band, const int row) const
{
    if (auto* value = context.parameters.getRawParameterPointer(EffectParameterSpecs::parameterId(slot, 3 * band + row)))
        return value->load();

    return 0.0f;
}

void EqCurveEditorComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setColour(colourOf(config.getVisualizerBackgroundKey()));
    g.fillRect(bounds);

    const auto grid = colourOf(config.getVisualizerGridKey());
    g.setColour(grid);
    g.drawRect(bounds, 1.0f);

    EqVisualizerComponent::paintCurve(g, plotArea(), slot, context, colourOf(config.getVisualizerTraceKey()), grid,
                                      colourOf(config.getVisualizerTextKey()), lastBand);
}

int EqCurveEditorComponent::bandAt(const juce::Point<float> point) const
{
    int nearest = -1;
    float nearestDistance = grabRadius;

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        if (! EqVisualizerComponent::isBandEnabled(slot, context, band))
            continue;

        const float distance = EqVisualizerComponent::dotCentre(plotArea(), slot, context, band).getDistanceFrom(point);

        if (distance <= nearestDistance)
        {
            nearest = band;
            nearestDistance = distance;
        }
    }

    return nearest;
}

void EqCurveEditorComponent::setParameter(const juce::String& id, const float plainValue)
{
    auto* parameter = context.parameters.getAudioProcessorValueTreeState().getParameter(id);

    if (parameter == nullptr)
        return;

    const bool ownGesture = draggedBand < 0;

    if (ownGesture)
        parameter->beginChangeGesture();

    parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));

    if (ownGesture)
        parameter->endChangeGesture();
}

void EqCurveEditorComponent::setDragGestures(const bool begin)
{
    auto& apvts = context.parameters.getAudioProcessorValueTreeState();

    for (int row = 0; row < 2; ++row)
    {
        if (auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, 3 * draggedBand + row)))
        {
            if (begin)
                parameter->beginChangeGesture();
            else
                parameter->endChangeGesture();
        }
    }
}

void EqCurveEditorComponent::mouseDown(const juce::MouseEvent& e)
{
    const int band = bandAt(e.position);

    if (band < 0)
        return;

    lastBand = band;

    if (e.mods.isPopupMenu())
    {
        showBandMenu(band, e.getPosition());
        return;
    }

    draggedBand = band;
    setDragGestures(true);
}

void EqCurveEditorComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (draggedBand < 0)
        return;

    setParameter(EffectParameterSpecs::parameterId(slot, 3 * draggedBand), (float) hzForX(e.position.x));

    const auto type = (EqBandType) context.patch.getEqBand(slot, draggedBand, EffectConfigs::eqBandTypeLane);

    if (EqVisualizerComponent::hasGain(type))
        setParameter(EffectParameterSpecs::parameterId(slot, 3 * draggedBand + 1), (float) dbForY(e.position.y));

    repaint();
}

void EqCurveEditorComponent::mouseUp(const juce::MouseEvent&)
{
    if (draggedBand < 0)
        return;

    setDragGestures(false);
    draggedBand = -1;
}

void EqCurveEditorComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (bandAt(e.position) >= 0)
        return;

    const auto& table = EffectParameterSpecs::specsFor(EffectType::Eq);
    const double clickedOctave = std::log2(hzForX(e.position.x));
    int nearest = -1;
    double nearestDistance = 0.0;

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        if (EqVisualizerComponent::isBandEnabled(slot, context, band))
            continue;

        const double distance = std::abs(std::log2((double) table[(size_t) (3 * band)].defaultValue) - clickedOctave);

        if (nearest < 0 || distance < nearestDistance)
        {
            nearest = band;
            nearestDistance = distance;
        }
    }

    if (nearest < 0)
        return;

    context.patch.setEqBand(slot, nearest, EffectConfigs::eqBandEnabledLane, 1);
    lastBand = nearest;
    repaint();
}

void EqCurveEditorComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int band = bandAt(e.position);

    if (band < 0)
    {
        BaseComponent::mouseWheelMove(e, wheel);
        return;
    }

    const float delta = wheel.isReversed ? -wheel.deltaY : wheel.deltaY;
    lastBand = band;
    setParameter(EffectParameterSpecs::parameterId(slot, 3 * band + 2), bandValue(band, 2) * (float) std::exp2(delta * wheelOctaves));
    repaint();
}

void EqCurveEditorComponent::showBandMenu(const int band, const juce::Point<int> where)
{
    std::vector<MenuNode> nodes;
    const auto type = (EqBandType) context.patch.getEqBand(slot, band, EffectConfigs::eqBandTypeLane);

    nodes.push_back(folderOf("Type", "type:", EffectUi::eqBandTypeLabels()));

    if (isCut(type))
        nodes.push_back(folderOf("Slope", "slope:", EffectUi::eqSlopeLabels()));

    nodes.push_back(folderOf("Placement", "placement:", EffectUi::eqPlacementLabels()));

    MenuNode disable;
    disable.label = "Disable";
    disable.id = "disable";
    nodes.push_back(disable);

    bandMenu->setNodes(nodes, [this, band](const juce::String& id, bool)
    {
        bandMenu->hide();

        const int value = id.fromFirstOccurrenceOf(":", false, false).getIntValue();

        if (id == "disable")
            context.patch.setEqBand(slot, band, EffectConfigs::eqBandEnabledLane, 0);
        else if (id.startsWith("type:"))
            context.patch.setEqBand(slot, band, EffectConfigs::eqBandTypeLane, value);
        else if (id.startsWith("slope:"))
            context.patch.setEqBand(slot, band, EffectConfigs::eqBandSlopeLane, value);
        else if (id.startsWith("placement:"))
            context.patch.setEqBand(slot, band, EffectConfigs::eqBandPlacementLane, value);

        repaint();
    });

    bandMenu->showFor(*this, juce::Rectangle<int>(1, 1).withPosition(where));
}

int EqCurveEditorComponent::bandForSubItem(const int index) const
{
    int count = 0;

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
        if (EqVisualizerComponent::isBandEnabled(slot, context, band) && count++ == index)
            return band;

    return -1;
}

int EqCurveEditorComponent::getNavigationSubItemCount() const
{
    int count = 0;

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
        if (EqVisualizerComponent::isBandEnabled(slot, context, band))
            ++count;

    return count;
}

juce::Rectangle<int> EqCurveEditorComponent::getNavigationSubItemBounds(const int index) const
{
    const int band = bandForSubItem(index);

    if (band < 0)
        return {};

    const auto centre = EqVisualizerComponent::dotCentre(plotArea(), slot, context, band);
    return juce::Rectangle<float>(2.0f * grabRadius, 2.0f * grabRadius).withCentre(centre).getSmallestIntegerContainer();
}

bool EqCurveEditorComponent::adjustNavigationSubItem(const int index, const int dx, const int dy, const bool fine)
{
    const int band = bandForSubItem(index);

    if (band < 0 || (dx == 0 && dy == 0))
        return false;

    const double divisor = fine ? fineDivisor : 1.0;
    lastBand = band;

    if (dx != 0)
        setParameter(EffectParameterSpecs::parameterId(slot, 3 * band),
                     bandValue(band, 0) * (float) std::exp2((double) dx * octaveStep / divisor));

    const auto type = (EqBandType) context.patch.getEqBand(slot, band, EffectConfigs::eqBandTypeLane);

    if (dy != 0 && EqVisualizerComponent::hasGain(type))
        setParameter(EffectParameterSpecs::parameterId(slot, 3 * band + 1), bandValue(band, 1) + (float) ((double) dy * gainStep / divisor));

    repaint();
    return true;
}

int EqCurveEditorComponent::getLastInteractedSubItem() const
{
    if (lastBand < 0 || ! EqVisualizerComponent::isBandEnabled(slot, context, lastBand))
        return -1;

    int index = 0;

    for (int band = 0; band < lastBand; ++band)
        if (EqVisualizerComponent::isBandEnabled(slot, context, band))
            ++index;

    return index;
}
