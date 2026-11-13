#pragma once

#include "Animation.h"
#include "Geometry2D.h"
#include "SimpleLevelFile.h"

// An individual platform or surface (port of the Part 11 Platform class)
class Platform
{
public:
	// Build a platform from a level file definition
	explicit Platform(const GeometryDefinition& def);

	// The definition this platform was built from (unchanged by movement)
	GeometryDefinition def;

	// The surface type
	SurfaceType surface;

	// The shape of the surface in world space (Direct2D 'geom' in the original)
	PlatformShape geom;

	// The bounding box of the surface
	RectF bounds;

	// The bounding box on the previous frame. The difference to 'bounds' is how far
	// a player standing on the platform must be carried this frame.
	RectF previousBounds;

	// Specifies whether the platform is moving and needs a per-frame update
	bool moving;

	// Where a moving platform's bounding box top-left sits when its movement
	// animations are at 0 (the definition's topLeftX/Y, plus any level offset)
	int defaultX;
	int defaultY;

	// The X and Y movement functions
	Animation x;
	Animation y;

	// Move a moving platform to its position for the current GameClock time.
	// As in the original, the bounding box's top-left corner is placed at
	// (defaultX + x, defaultY + y), moving by whole pixels each update.
	void Update();

	// Shift the platform by a fixed amount (used to place the level in the world)
	void Offset(int dx, int dy);
};
