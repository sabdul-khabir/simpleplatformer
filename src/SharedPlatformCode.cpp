#include "SharedPlatformCode.h"

// Create geometry from a geometry definition
// The shape type, pos/width/height and all transform parameters and surface type must be filled in
// Remaining members of GeometryDefinition are ignored
Geometry SharedTools::CreateGeometry(GeometryDefinition &obj)
{
	Geometry g;

	// Create geometry
	if (obj.shape == GT_Rectangle)
		g = renderer->MakeRectangleGeometry(obj.width, obj.height);

	// Transform geometry
	g.SetTransform(
		g.Scale(obj.scaleX, obj.scaleY, obj.scalePoint)
		* g.Skew(obj.skewAngleX, obj.skewAngleY, obj.skewPoint)
		* g.Rotate(obj.rotAngle, obj.rotPoint)
		* g.Move(obj.topLeftX, obj.topLeftY));

	// Make sure tiles render aligned to geometry shape
	g.SetAutoAdjustBrushTransform(true);

	return g;
}
