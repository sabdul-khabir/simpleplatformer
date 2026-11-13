// Surface definitions from Part 11 (SurfaceTypes.cpp in the original)
#include "SimpleSurface.h"

namespace
{
	// All speeds are pixels per second; the original scaled its values by 60
	constexpr float mScale = 60.f;

	Surface MakeSurface(
		float accXf, float accXb, float decX, float accY, float decY,
		float speedUp, float speedDown, float maxSpeedX, float maxSpeedY,
		bool allowInside, bool allowFallThrough,
		bool allowFromLeft, bool allowFromRight, bool allowFromAbove, bool allowFromBelow,
		const char* tileImage, bool tileWrapX, bool tileWrapY)
	{
		Surface s;
		s.accXf = accXf; s.accXb = accXb; s.decX = decX; s.accY = accY; s.decY = decY;
		s.speedUp = speedUp; s.speedDown = speedDown; s.maxSpeedX = maxSpeedX; s.maxSpeedY = maxSpeedY;
		s.allowInside = allowInside; s.allowFallThrough = allowFallThrough;
		s.allowFromLeft = allowFromLeft; s.allowFromRight = allowFromRight;
		s.allowFromAbove = allowFromAbove; s.allowFromBelow = allowFromBelow;
		s.tileImage = tileImage; s.tileWrapX = tileWrapX; s.tileWrapY = tileWrapY;
		return s;
	}
}

const Surface surfaces[SurfaceTypes] = {
	// Normal
	MakeSurface(12.f * mScale, 12.f * mScale, 15.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 5.0f * mScale, 10.0f * mScale,
		false, false,
		false, false, false, false,
		"tile.png", true, false),

	// Frictionless
	MakeSurface(24.f * mScale, 24.f * mScale, 0.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 12.0f * mScale, 30.0f * mScale,
		false, false,
		false, false, false, false,
		"ice-tile.png", true, false),

	// Sticky
	MakeSurface(1.f * mScale, 15.f * mScale, 20.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 2.0f * mScale, 10.0f * mScale,
		false, false,
		false, false, false, false,
		"glue-tile.png", true, false),

	// Ladder
	MakeSurface(12.f * mScale, 12.f * mScale, 60.f * mScale, 0.f * mScale, 1000.f * mScale,
		120.f * mScale, 120.f * mScale, 5.0f * mScale, 10.0f * mScale,
		true, false,
		false, false, false, false,
		"ladder.png", false, true),

	// JumpThrough
	MakeSurface(12.f * mScale, 12.f * mScale, 15.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 5.0f * mScale, 10.0f * mScale,
		false, false,
		true, true, false, true,
		"thru-tile.png", true, false),
};

const Surface& GetSurface(SurfaceType type)
{
	const int i = static_cast<int>(type);
	return surfaces[(i >= 0 && i < SurfaceTypes) ? i : 0];
}
