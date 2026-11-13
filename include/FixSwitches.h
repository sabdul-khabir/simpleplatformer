// FixSwitches.h - the Part 11 fix switches as a table, shared by the keyboard
// handling (main.cpp) and the on-screen panel (GameRenderer.cpp)
#pragma once

#include "SimplePlatformer.h"

struct FixSwitch
{
	const char* label;            // what the fix does
	const char* level;            // the article's test level for it
	bool CollisionOptions::*flag; // which option it toggles
};

// Number keys 1..7 toggle these, in this order
inline const FixSwitch FixSwitches[] = {
	{ "Thick pass-through platforms",      "big-pass-thru-test",   &CollisionOptions::thickPassThrough },
	{ "Steep pass-through platforms",      "big-pass-thru-test-2", &CollisionOptions::steepPassThrough },
	{ "Only moving platforms crush",       "wedge",                &CollisionOptions::crushOnlyByMoving },
	{ "Wedged: keep previous position",    "wedge",                &CollisionOptions::wedgeRestorePosition },
	{ "Ladder entered from the side",      "1-default",            &CollisionOptions::ladderSideEntry },
	{ "Normal X acceleration in flight",   "test world 1-v1",      &CollisionOptions::flightAcceleration },
	{ "Jump relative to moving platform",  "jez01",                &CollisionOptions::jumpRelativeToPlatform },
};

inline constexpr int FixSwitchCount = static_cast<int>(sizeof(FixSwitches) / sizeof(FixSwitches[0]));
