/*
  ==============================================================================

    GlobalScaleManager.cpp

  ==============================================================================
*/

#include "GlobalScaleManager.h"

#include "Core/Util/Constants.h"

//==============================================================================

GlobalScaleManager& GlobalScaleManager::getInstance()
{
    static GlobalScaleManager instance;
    return instance;
}

void GlobalScaleManager::updateFromEditorSize(int editorWidth, int editorHeight)
{
    const float widthRatio = (float) editorWidth / (float) Constants::width;
    const float heightRatio = (float) editorHeight / (float) Constants::height;
    const float ratio = juce::jmin(widthRatio, heightRatio);

    scale = Constants::componentScaleSteps.front();   // ladder floor, used if nothing fits

    for (auto it = Constants::componentScaleSteps.rbegin(); it != Constants::componentScaleSteps.rend(); ++it)
    {
        if (*it <= ratio)
        {
            scale = *it;
            break;
        }
    }
}

float GlobalScaleManager::getScale() const
{
    return scale;
}
