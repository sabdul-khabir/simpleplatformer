// SimpleSurface.h - per surface type physics and collision rules (Part 11)
#pragma once

#include "SimpleLevelFile.h"

// Properties of each platform type
struct Surface
{
	// X-acceleration when accelerating in the current direction of movement
	float accXf = 0;

	// X-acceleration when accelerating away from the current direction of movement (turning around)
	float accXb = 0;

	// X-deceleration to be applied when player does not attempt to move left or right
	float decX = 0;

	// Y-acceleration to be applied due to the force of gravity
	float accY = 0;

	// Y-deceleration to be applied on platforms allowing up/down movement (eg. ladders)
	// and player does not attempt to move up or down, or jump
	float decY = 0;

	// The absolute Y movement speed of the player on platforms allowing up/down movement (eg. ladders)
	// when the player tries to move up or down
	float speedUp = 0;
	float speedDown = 0;

	// The maximum allowed X and Y movement speeds
	float maxSpeedX = 0;
	float maxSpeedY = 0;

	// For ladders and other objects you should be able to walk through,
	// this flag disables collision resolution and allows the player to move
	// around inside the object
	bool allowInside = false;

	// For platforms with allowInside set, this flag specifies whether
	// you can enter the object by falling through the top surface
	// (subject to its surface's physics rules)
	// or whether the player should come to rest when landing on it
	// (and may then move downards through it)
	bool allowFallThrough = false;

	// These flags disable collision detection when the player is moving
	// in a specific direction; note this is not the same as disabling
	// collision detection for a specific side of the object.
	// This can be used to create platforms you can jump through but are
	// solid to walk on, or one-way walls or barriers that you can walk
	// or fall through but not go back the other way again.
	// NOTE: Enabling one or more of these means the player can be inside
	// the object, and must still be allowed to go in the opposite direction
	// until he/she has passed through it completely.
	bool allowFromLeft = false;
	bool allowFromRight = false;
	bool allowFromAbove = false;
	bool allowFromBelow = false;

	// The image to use as a tile, and whether it repeats (wraps) or is clamped
	// along each axis (D2D1_EXTEND_MODE_WRAP / _CLAMP in the original)
	const char* tileImage = "";
	bool tileWrapX = true;
	bool tileWrapY = false;
};

// The surface definitions (SurfaceTypes.cpp), indexed by SurfaceType
const Surface& GetSurface(SurfaceType type);

// Shorthand used by the ported game code: surfaces[(int)type]
extern const Surface surfaces[SurfaceTypes];
