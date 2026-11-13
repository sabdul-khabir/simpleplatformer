#include "SimplePlatform.h"

// Create a platform from a geometry definition
Platform::Platform(const GeometryDefinition& d)
	: def(d), surface(d.surface), moving(d.moving), defaultX(d.topLeftX), defaultY(d.topLeftY)
{
	geom = CreateGeometry(def);
	bounds = geom.bounds;
	previousBounds = bounds;

	if (def.moving)
	{
		// Movement animations start running immediately (startPaused = false)
		x = Animation(Animations::ForMovementType(def.moveFuncX), def.moveIntervalX, def.moveAmplitudeX, def.moveBaseX,
			def.moveCropLowerX, def.moveCropUpperX, def.moveCycleTypeX, false);
		y = Animation(Animations::ForMovementType(def.moveFuncY), def.moveIntervalY, def.moveAmplitudeY, def.moveBaseY,
			def.moveCropLowerY, def.moveCropUpperY, def.moveCycleTypeY, false);
	}
}

// Update the position of a platform if it is moving
void Platform::Update()
{
	if (moving)
	{
		// Undo the previous translation and re-calculate for this frame
		// (the original truncated the move to whole pixels, so we do too)
		geom.Translate(static_cast<float>(static_cast<int>(-bounds.left + defaultX + x.GetAnimOffset())),
			static_cast<float>(static_cast<int>(-bounds.top + defaultY + y.GetAnimOffset())));

		// Store previous bounding box and set new one
		previousBounds = bounds;
		bounds = geom.bounds;
	}
}

void Platform::Offset(int dx, int dy)
{
	geom.Translate(static_cast<float>(dx), static_cast<float>(dy));
	bounds = geom.bounds;
	previousBounds = bounds;
	defaultX += dx;
	defaultY += dy;
}
