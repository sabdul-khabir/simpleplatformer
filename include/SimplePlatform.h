#pragma once

#include "GeometryDefinition.h"
#include "SimpleGeometry.h"

// An individual platform or surface
class Platform
{
public:
	// Creation function
	Platform(GeometryDefinition& def);

	// The surface type
	SurfaceType surface;

	// The geometry (shape) of the surface
	SimpleGeometry geom;

	// The bounding box of the surface
	//D2D1_RECT_F bounds;

	// Specifies whether the platform is moving and needs a per-frame update
	bool moving;

	// The initial X and Y position of a moving platform
	int defaultX;
	int defaultY;

	// The bounding box of the platform on the previous frame
	// (used to calculate movement distance to adjust the player's position when standing on the platform)
	//D2D1_RECT_F previousBounds;

	// The X and Y movement functions
	Animation x;
	Animation y;

	// Update the position of a platform if it is moving
	void Update();
};