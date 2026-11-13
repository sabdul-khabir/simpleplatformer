#include "Geometry2D.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iterator>
#include <utility>

namespace
{
	constexpr float DegToRad = 3.14159265358979323846f / 180.0f;

	float Cross(Vec2 o, Vec2 a, Vec2 b)
	{
		return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
	}

	float SignedArea(const std::vector<Vec2>& p)
	{
		double area = 0.0;
		for (size_t i = 0, n = p.size(); i < n; i++)
		{
			const Vec2& u = p[i];
			const Vec2& v = p[(i + 1) % n];
			area += static_cast<double>(u.x) * v.y - static_cast<double>(v.x) * u.y;
		}
		return static_cast<float>(area * 0.5);
	}

	float DistanceSqToSegment(Vec2 p, Vec2 a, Vec2 b)
	{
		const float dx = b.x - a.x, dy = b.y - a.y;
		const float lenSq = dx * dx + dy * dy;
		float t = 0.0f;
		if (lenSq > 0.0f)
			t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / lenSq, 0.0f, 1.0f);
		const float cx = a.x + t * dx - p.x, cy = a.y + t * dy - p.y;
		return cx * cx + cy * cy;
	}

	// Drop consecutive (and wrap-around) duplicate points
	void RemoveDuplicates(std::vector<Vec2>& p)
	{
		constexpr float eps = 1e-5f;
		std::vector<Vec2> out;
		out.reserve(p.size());
		for (const Vec2& v : p)
			if (out.empty() || std::fabs(v.x - out.back().x) > eps || std::fabs(v.y - out.back().y) > eps)
				out.push_back(v);
		while (out.size() > 1 && std::fabs(out.front().x - out.back().x) <= eps && std::fabs(out.front().y - out.back().y) <= eps)
			out.pop_back();
		p.swap(out);
	}
}

// ---------------------------------------------------------------------------
// RectF
// ---------------------------------------------------------------------------

RectF RectF::Empty()
{
	return RectF{ FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX };
}

// ---------------------------------------------------------------------------
// Affine2D
// ---------------------------------------------------------------------------

Affine2D Affine2D::Translation(float x, float y)
{
	Affine2D m;
	m.tx = x;
	m.ty = y;
	return m;
}

// Wrap a linear transform so it happens about 'pivot'
static Affine2D AboutPivot(Affine2D m, Vec2 pivot)
{
	return Affine2D::Translation(pivot.x, pivot.y) * m * Affine2D::Translation(-pivot.x, -pivot.y);
}

Affine2D Affine2D::Scale(float sx, float sy, Vec2 pivot)
{
	Affine2D m;
	m.a = sx;
	m.d = sy;
	return AboutPivot(m, pivot);
}

Affine2D Affine2D::Rotation(float degrees, Vec2 pivot)
{
	const float r = degrees * DegToRad;
	const float cs = std::cos(r), sn = std::sin(r);
	Affine2D m;
	m.a = cs; m.b = -sn;
	m.c = sn; m.d = cs;
	return AboutPivot(m, pivot);
}

Affine2D Affine2D::Skew(float degreesX, float degreesY, Vec2 pivot)
{
	Affine2D m;
	m.b = std::tan(degreesX * DegToRad);
	m.c = std::tan(degreesY * DegToRad);
	return AboutPivot(m, pivot);
}

Affine2D Affine2D::operator*(const Affine2D& r) const
{
	Affine2D m;
	m.a = a * r.a + b * r.c;
	m.b = a * r.b + b * r.d;
	m.tx = a * r.tx + b * r.ty + tx;
	m.c = c * r.a + d * r.c;
	m.d = c * r.b + d * r.d;
	m.ty = c * r.tx + d * r.ty + ty;
	return m;
}

Vec2 Affine2D::Apply(Vec2 p) const
{
	return Vec2{ a * p.x + b * p.y + tx, c * p.x + d * p.y + ty };
}

bool Affine2D::Inverse(Affine2D& out) const
{
	const float det = Determinant();
	if (std::fabs(det) < 1e-12f) return false;

	Affine2D m;
	m.a = d / det;
	m.b = -b / det;
	m.c = -c / det;
	m.d = a / det;
	m.tx = -(m.a * tx + m.b * ty);
	m.ty = -(m.c * tx + m.d * ty);
	out = m;
	return true;
}

// ---------------------------------------------------------------------------
// ConvexPolygon
// ---------------------------------------------------------------------------

ConvexPolygon::ConvexPolygon(std::vector<Vec2> pts) : points(std::move(pts))
{
	RemoveDuplicates(points);
}

ConvexPolygon ConvexPolygon::FromRect(const RectF& r)
{
	if (r.IsEmpty()) return ConvexPolygon();
	return ConvexPolygon({ { r.left, r.top }, { r.right, r.top }, { r.right, r.bottom }, { r.left, r.bottom } });
}

float ConvexPolygon::Area() const
{
	return IsEmpty() ? 0.0f : std::fabs(SignedArea(points));
}

RectF ConvexPolygon::Bounds() const
{
	if (IsEmpty()) return RectF::Empty();

	RectF b{ FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX };
	for (const Vec2& p : points)
	{
		b.left = std::min(b.left, p.x);
		b.top = std::min(b.top, p.y);
		b.right = std::max(b.right, p.x);
		b.bottom = std::max(b.bottom, p.y);
	}
	return b;
}

ConvexPolygon ConvexPolygon::Translated(float dx, float dy) const
{
	ConvexPolygon out;
	out.points.reserve(points.size());
	for (const Vec2& p : points)
		out.points.push_back(Vec2{ p.x + dx, p.y + dy });
	return out;
}

ConvexPolygon ConvexPolygon::Transformed(const Affine2D& m) const
{
	std::vector<Vec2> out;
	out.reserve(points.size());
	for (const Vec2& p : points)
		out.push_back(m.Apply(p));
	return ConvexPolygon(std::move(out));
}

bool ConvexPolygon::ContainsPoint(float x, float y, float tolerance) const
{
	if (IsEmpty()) return false;

	const Vec2 p{ x, y };
	const float orient = SignedArea(points) >= 0.0f ? 1.0f : -1.0f;
	const size_t n = points.size();

	// Inside (or exactly on an edge) if on the inner side of every edge
	bool inside = true;
	for (size_t i = 0; i < n && inside; i++)
		if (Cross(points[i], points[(i + 1) % n], p) * orient < 0.0f)
			inside = false;
	if (inside) return true;

	// Otherwise inside if close enough to the outline
	const float tolSq = tolerance * tolerance;
	for (size_t i = 0; i < n; i++)
		if (DistanceSqToSegment(p, points[i], points[(i + 1) % n]) <= tolSq)
			return true;

	return false;
}

ConvexPolygon ConvexPolygon::Intersect(const ConvexPolygon& other) const
{
	if (IsEmpty() || other.IsEmpty()) return ConvexPolygon();

	// Quick reject on bounds
	const RectF ba = Bounds(), bb = other.Bounds();
	if (ba.right < bb.left || bb.right < ba.left || ba.bottom < bb.top || bb.bottom < ba.top)
		return ConvexPolygon();

	// Sutherland-Hodgman: clip this polygon against each edge of 'other'
	const float clipArea = SignedArea(other.points);
	if (std::fabs(clipArea) < MinIntersectionArea) return ConvexPolygon();
	const float orient = clipArea > 0.0f ? 1.0f : -1.0f;

	std::vector<Vec2> output = points;
	const size_t m = other.points.size();

	for (size_t e = 0; e < m && !output.empty(); e++)
	{
		const Vec2 c0 = other.points[e];
		const Vec2 c1 = other.points[(e + 1) % m];

		std::vector<Vec2> input;
		input.swap(output);

		for (size_t i = 0, n = input.size(); i < n; i++)
		{
			const Vec2 cur = input[i];
			const Vec2 prev = input[(i + n - 1) % n];
			const float dCur = Cross(c0, c1, cur) * orient;
			const float dPrev = Cross(c0, c1, prev) * orient;

			if (dCur >= 0.0f)
			{
				if (dPrev < 0.0f)
				{
					const float t = dPrev / (dPrev - dCur);
					output.push_back(Vec2{ prev.x + t * (cur.x - prev.x), prev.y + t * (cur.y - prev.y) });
				}
				output.push_back(cur);
			}
			else if (dPrev >= 0.0f)
			{
				const float t = dPrev / (dPrev - dCur);
				output.push_back(Vec2{ prev.x + t * (cur.x - prev.x), prev.y + t * (cur.y - prev.y) });
			}
		}
	}

	ConvexPolygon result(std::move(output));
	if (result.IsEmpty() || result.Area() < MinIntersectionArea)
		return ConvexPolygon();   // disjoint or only touching
	return result;
}

// ---------------------------------------------------------------------------
// Platforms
// ---------------------------------------------------------------------------

void PlatformShape::Translate(float dx, float dy)
{
	transform = Affine2D::Translation(dx, dy) * transform;
	world = world.Translated(dx, dy);
	bounds = world.Bounds();
}

Vec2 TransformPivot(GeometryTransformPoint point, float width, float height)
{
	switch (point)
	{
	case PointTopLeft:     return Vec2{ 0.0f, 0.0f };
	case PointTopRight:    return Vec2{ width, 0.0f };
	case PointBottomLeft:  return Vec2{ 0.0f, height };
	case PointBottomRight: return Vec2{ width, height };
	case PointCenter:      return Vec2{ width / 2.0f, height / 2.0f };
	}
	return Vec2{ 0.0f, 0.0f };
}

PlatformShape CreateGeometry(const GeometryDefinition& def)
{
	PlatformShape s;
	s.width = static_cast<float>(def.width);
	s.height = static_cast<float>(def.height);

	const Affine2D scale = Affine2D::Scale(def.scaleX, def.scaleY, TransformPivot(def.scalePoint, s.width, s.height));
	const Affine2D skew = Affine2D::Skew(def.skewAngleX, def.skewAngleY, TransformPivot(def.skewPoint, s.width, s.height));
	const Affine2D rotate = Affine2D::Rotation(def.rotAngle, TransformPivot(def.rotPoint, s.width, s.height));
	const Affine2D move = Affine2D::Translation(static_cast<float>(def.topLeftX), static_cast<float>(def.topLeftY));

	s.transform = move * rotate * skew * scale;
	s.world = ConvexPolygon::FromRect(RectF{ 0.0f, 0.0f, s.width, s.height }).Transformed(s.transform);
	s.bounds = s.world.Bounds();
	return s;
}

// ---------------------------------------------------------------------------
// Player
// ---------------------------------------------------------------------------

namespace PlayerShape
{
	const Vec2 Outline[8] = {
		{ 5, 0 }, { 15, 0 }, { 20, 10 }, { 20, 30 }, { 15, 40 }, { 5, 40 }, { 0, 30 }, { 0, 10 }
	};

	const Vec2 CollisionPoints[8] = {
		{ 5,  0  }, { 15, 0  },   // Top of head
		{ 5,  40 }, { 15, 40 },   // Feet
		{ 0,  10 }, { 0,  30 },   // Left arm
		{ 20, 10 }, { 20, 30 }    // Right arm
	};

	ConvexPolygon OutlineAt(float x, float y)
	{
		return ConvexPolygon(std::vector<Vec2>(std::begin(Outline), std::end(Outline))).Translated(x, y);
	}
}
