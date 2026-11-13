// Geometry2D.h - the small amount of 2D geometry the Part 11 collision code needs.
//
// The original game used Direct2D (through Katy Coe's Simple2D library) for:
//   - building each platform from a GeometryDefinition (scale/skew/rotate/move)
//   - Geometry::GetBounds()                -> RectF / ConvexPolygon::Bounds()
//   - Geometry::ContainsPoint()            -> ConvexPolygon::ContainsPoint()
//   - Geometry::GetIntersectedGeometry()   -> ConvexPolygon::Intersect()
//
// Every shape in the game is convex (platforms are transformed rectangles, i.e.
// parallelograms, and the player outline is a convex octagon), so convex polygon
// clipping reproduces Direct2D's results exactly.
//
// Direct2D behaviours that the collision solver depends on, and that are kept here:
//   * ContainsPoint() counts points within 0.25px of the shape as inside
//     (D2D1_DEFAULT_FLATTENING_TOLERANCE). The player's collision points lie exactly
//     on the edge of the player outline, so a strict test would never find them
//     inside a player/platform intersection.
//   * Shapes that only touch (zero-area overlap) do not intersect.
//   * The bounds of an empty shape are inverted (left > right), so width/height
//     tests such as "bounds.bottom - bounds.top >= 1" fail for them.
//
// This file depends only on the standard library and SimpleLevelFile.h.

#pragma once

#include <vector>
#include "SimpleLevelFile.h"

struct Vec2
{
	float x = 0.0f;
	float y = 0.0f;
};

// Axis-aligned rectangle (Direct2D's D2D1_RECT_F layout)
struct RectF
{
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;

	// An inverted rectangle, as Direct2D returns for an empty geometry
	static RectF Empty();

	bool IsEmpty() const { return right < left || bottom < top; }
	float Width() const { return right - left; }
	float Height() const { return bottom - top; }
};

// 2D affine transform:  x' = a*x + b*y + tx,  y' = c*x + d*y + ty
// Composition reads like the maths: (A * B).Apply(p) == A.Apply(B.Apply(p))
struct Affine2D
{
	float a = 1.0f, b = 0.0f, tx = 0.0f;
	float c = 0.0f, d = 1.0f, ty = 0.0f;

	static Affine2D Identity() { return Affine2D(); }
	static Affine2D Translation(float x, float y);
	static Affine2D Scale(float sx, float sy, Vec2 pivot = {});
	// Degrees, clockwise on screen (y down), like D2D1::Matrix3x2F::Rotation
	static Affine2D Rotation(float degrees, Vec2 pivot = {});
	// Degrees, like D2D1::Matrix3x2F::Skew:  x' = x + y*tan(ax),  y' = y + x*tan(ay)
	static Affine2D Skew(float degreesX, float degreesY, Vec2 pivot = {});

	Affine2D operator*(const Affine2D& rhs) const;
	Vec2 Apply(Vec2 p) const;
	float Determinant() const { return a * d - b * c; }
	// Returns false (and leaves 'out' unchanged) if the transform is not invertible
	bool Inverse(Affine2D& out) const;
};

class ConvexPolygon
{
public:
	// Distance from the shape within which a point still counts as inside
	static constexpr float ContainsTolerance = 0.25f;

	// Overlaps with a smaller area than this are treated as "only touching"
	static constexpr float MinIntersectionArea = 1e-3f;

	ConvexPolygon() = default;
	// Points may be in either winding order; the polygon must be convex
	explicit ConvexPolygon(std::vector<Vec2> points);
	static ConvexPolygon FromRect(const RectF& r);

	const std::vector<Vec2>& Points() const { return points; }
	bool IsEmpty() const { return points.size() < 3; }
	float Area() const;

	// Tight axis-aligned bounds; RectF::Empty() if the polygon is empty
	RectF Bounds() const;

	ConvexPolygon Translated(float dx, float dy) const;
	ConvexPolygon Transformed(const Affine2D& m) const;

	// Inside, on the edge, or within 'tolerance' of the edge
	bool ContainsPoint(float x, float y, float tolerance = ContainsTolerance) const;

	// Overlap of two convex polygons (empty if they are disjoint or only touch)
	ConvexPolygon Intersect(const ConvexPolygon& other) const;

private:
	std::vector<Vec2> points;
};

// A landscape object's shape, built the same way as the original game/editor
struct PlatformShape
{
	float width = 0.0f;      // untransformed size from the GeometryDefinition
	float height = 0.0f;
	Affine2D transform;      // local (0,0)-(width,height) -> world
	ConvexPolygon world;     // transformed corners in world space
	RectF bounds;            // world.Bounds()

	// Move the shape by (dx, dy) in world space (moving platforms, level origin offset)
	void Translate(float dx, float dy);
};

// Pivot of a transform, relative to the untransformed (0,0)-(width,height) rectangle
Vec2 TransformPivot(GeometryTransformPoint point, float width, float height);

// Build a platform's shape from its definition.
// The transform is  Move * Rotate * Skew * Scale  (scale applied first), each about
// its own pivot, matching Direct2D's  Scale * Skew * Rotate * Move  in the original.
// Only rectangles are supported (GT_Freeform was never implemented in the series).
PlatformShape CreateGeometry(const GeometryDefinition& def);

// The player as defined in Part 11
namespace PlayerShape
{
	constexpr int Width = 20;
	constexpr int Height = 40;

	// Convex outline relative to the sprite's top-left corner
	extern const Vec2 Outline[8];

	// Collision points relative to the sprite's top-left corner, in pairs:
	//   [0,1] top of head, [2,3] feet, [4,5] left arm, [6,7] right arm
	// so the pair for direction dir (0 top, 1 bottom, 2 left, 3 right) is [dir*2], [dir*2+1]
	extern const Vec2 CollisionPoints[8];

	// The outline placed with its top-left corner at (x, y)
	ConvexPolygon OutlineAt(float x, float y);
}
