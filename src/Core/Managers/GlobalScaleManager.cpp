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

void GlobalScaleManager::updateFromEditorWidth(int editorWidth)
{
    const float ratio = (float) editorWidth / (float) Constants::width;

    // Seed with the ladder floor so the search below can simply bail out: walking the rungs
    // from the top down and taking the first that fits means an unfitting ratio exits the loop
    // having assigned nothing, and the floor is what should stand in that case.
    scale = Constants::componentScaleSteps.front();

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
