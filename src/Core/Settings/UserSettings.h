/*
  ==============================================================================

    UserSettings.h

  ==============================================================================
*/

#pragma once

//==============================================================================
/*
    User-scoped preferences, as opposed to preset content — e.g. oversampling factor
    is personal to the user, not something a preset should carry (a sound can be
    deliberately authored around a specific oversampling setting, but the setting
    itself lives here). Extend with further fields as more preferences are needed.
*/
struct UserSettings
{
    int oversamplingFactor = 1;
};
