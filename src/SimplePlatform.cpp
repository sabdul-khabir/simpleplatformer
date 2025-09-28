#include "SimplePlatform.h"

// Create a platform from a geometry definition
Platform::Platform(GeometryDefinition& def)
	: surface(def.surface), defaultX(def.topLeftX), defaultY(def.topLeftY), moving(def.moving)
{
	//geom = MyProgram::Tools.CreateGeometry(def);
	//bounds = geom.GetBounds();

	//if (def.moving)
	//{
	//	boost::function<double(double)> mfX, mfY;

	//	if (def.moveFuncX == MT_Linear) mfX = Animations::Linear;
	//	if (def.moveFuncX == MT_Cosine) mfX = Animations::Cos;
	//	if (def.moveFuncX == MT_Sine)   mfX = Animations::Sin;

	//	if (def.moveFuncY == MT_Linear) mfY = Animations::Linear;
	//	if (def.moveFuncY == MT_Cosine) mfY = Animations::Cos;
	//	if (def.moveFuncY == MT_Sine)   mfY = Animations::Sin;

	//	x = Animation(mfX, def.moveIntervalX, def.moveAmplitudeX, def.moveBaseX, def.moveCropLowerX, def.moveCropUpperX, def.moveCycleTypeX, false);
	//	y = Animation(mfY, def.moveIntervalY, def.moveAmplitudeY, def.moveBaseY, def.moveCropLowerY, def.moveCropUpperY, def.moveCycleTypeY, false);
	//}
}

// Update the position of a platform if it is moving
void Platform::Update()
{
	//if (moving)
	//{
	//	// Undo the previous translation and re-calculate for this frame
	//	geom.SetTransform(geom.GetTransform() * geom.Move(static_cast<int>(-bounds.left + defaultX + x.GetAnimOffset()),
	//		static_cast<int>(-bounds.top + defaultY + y.GetAnimOffset())));

	//	// Store previous bounding box and set new one
	//	previousBounds = bounds;
	//	bounds = geom.GetBounds();
	//}
}