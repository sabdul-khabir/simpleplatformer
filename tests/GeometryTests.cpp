// Unit tests for Geometry2D (the Direct2D replacement used by the collision code).

#include "Geometry2D.h"
#include "SimpleLevelFile.h"
#include "TestFramework.h"

#include <filesystem>
#include <string>

static void CheckRect(const RectF& r, float l, float t, float rr, float b, float eps = 1e-3f)
{
	CHECK_NEAR(r.left, l, eps);
	CHECK_NEAR(r.top, t, eps);
	CHECK_NEAR(r.right, rr, eps);
	CHECK_NEAR(r.bottom, b, eps);
}

static GeometryDefinition MakeDef(int x, int y, int w, int h, float sx = 1, float sy = 1)
{
	GeometryDefinition d;
	d.surface = SurfaceType::Normal;
	d.topLeftX = x; d.topLeftY = y;
	d.width = w; d.height = h;
	d.scaleX = sx; d.scaleY = sy;
	return d;
}

static void TestAffine()
{
	// Rotation is clockwise on screen (y down): +x maps to +y
	Vec2 p = Affine2D::Rotation(90).Apply({ 1, 0 });
	CHECK_NEAR(p.x, 0, 1e-6); CHECK_NEAR(p.y, 1, 1e-6);

	// Pivot is respected
	p = Affine2D::Rotation(180, { 10, 10 }).Apply({ 20, 10 });
	CHECK_NEAR(p.x, 0, 1e-4); CHECK_NEAR(p.y, 10, 1e-4);

	// Skew X: x' = x + y*tan(ax)
	p = Affine2D::Skew(45, 0).Apply({ 0, 10 });
	CHECK_NEAR(p.x, 10, 1e-4); CHECK_NEAR(p.y, 10, 1e-4);

	// Skew Y: y' = y + x*tan(ay)
	p = Affine2D::Skew(0, 45).Apply({ 10, 0 });
	CHECK_NEAR(p.x, 10, 1e-4); CHECK_NEAR(p.y, 10, 1e-4);

	// Composition order: (A*B)(p) == A(B(p))
	const Affine2D A = Affine2D::Translation(5, 7), B = Affine2D::Scale(2, 3);
	p = (A * B).Apply({ 1, 1 });
	CHECK_NEAR(p.x, 7, 1e-6); CHECK_NEAR(p.y, 10, 1e-6);

	// Inverse
	const Affine2D M = Affine2D::Translation(3, -4) * Affine2D::Rotation(30) * Affine2D::Skew(10, -20) * Affine2D::Scale(0.25f, 2);
	Affine2D inv;
	CHECK(M.Inverse(inv));
	p = inv.Apply(M.Apply({ 12.5f, -3 }));
	CHECK_NEAR(p.x, 12.5, 1e-3); CHECK_NEAR(p.y, -3, 1e-3);

	CHECK(!Affine2D::Scale(0, 1).Inverse(inv));
}

static void TestContainsPoint()
{
	const ConvexPolygon sq = ConvexPolygon::FromRect({ 0, 0, 10, 10 });
	CHECK(sq.ContainsPoint(5, 5));
	CHECK(sq.ContainsPoint(0, 5));           // on edge
	CHECK(sq.ContainsPoint(10, 10));         // on corner
	CHECK(sq.ContainsPoint(-0.2f, 5));       // within Direct2D's 0.25 tolerance
	CHECK(!sq.ContainsPoint(-0.3f, 5));      // outside the tolerance
	CHECK(!sq.ContainsPoint(10.2f, 10.2f));  // ~0.28 from the corner
	CHECK(!sq.ContainsPoint(20, 5));

	// Winding order doesn't matter
	const ConvexPolygon cw({ { 0, 0 }, { 0, 10 }, { 10, 10 }, { 10, 0 } });
	CHECK(cw.ContainsPoint(5, 5));
	CHECK(!cw.ContainsPoint(-1, 5));

	CHECK(!ConvexPolygon().ContainsPoint(0, 0));
}

static void TestIntersect()
{
	const ConvexPolygon a = ConvexPolygon::FromRect({ 0, 0, 10, 10 });
	const ConvexPolygon b = ConvexPolygon::FromRect({ 5, 6, 20, 20 });

	ConvexPolygon i = a.Intersect(b);
	CHECK(!i.IsEmpty());
	CheckRect(i.Bounds(), 5, 6, 10, 10);
	CHECK_NEAR(i.Area(), 20, 1e-3);
	CheckRect(b.Intersect(a).Bounds(), 5, 6, 10, 10);   // symmetric

	// Mixed winding
	const ConvexPolygon bcw({ { 5, 6 }, { 5, 20 }, { 20, 20 }, { 20, 6 } });
	CheckRect(a.Intersect(bcw).Bounds(), 5, 6, 10, 10);

	// Containment
	CheckRect(a.Intersect(ConvexPolygon::FromRect({ 2, 2, 3, 3 })).Bounds(), 2, 2, 3, 3);

	// Disjoint: empty, with inverted bounds like Direct2D so width/height tests fail
	i = a.Intersect(ConvexPolygon::FromRect({ 50, 50, 60, 60 }));
	CHECK(i.IsEmpty());
	CHECK(i.Bounds().IsEmpty());
	CHECK(!(i.Bounds().Width() >= 1));

	// Only touching along an edge is not an intersection
	CHECK(a.Intersect(ConvexPolygon::FromRect({ 10, 0, 20, 10 })).IsEmpty());
	// ...nor at a single corner
	CHECK(a.Intersect(ConvexPolygon::FromRect({ 10, 10, 20, 20 })).IsEmpty());

	// Rotated square (diamond) against a square
	const ConvexPolygon diamond({ { 10, 0 }, { 20, 10 }, { 10, 20 }, { 0, 10 } });
	i = diamond.Intersect(ConvexPolygon::FromRect({ 0, 0, 10, 10 }));
	CHECK_NEAR(i.Area(), 50, 1e-3);
	CheckRect(i.Bounds(), 0, 0, 10, 10);
}

static void TestCreateGeometry()
{
	// Plain scaled platform (first object of level1, minus its skew)
	PlatformShape s = CreateGeometry(MakeDef(540, 61, 960, 80, 0.25f, 0.25f));
	CheckRect(s.bounds, 540, 61, 780, 81);

	// Rotated 90 degrees about the top-left (third object of level1):
	// scaled to 280x20, then rotated clockwise so it hangs down and to the left
	GeometryDefinition d = MakeDef(20, -20, 1120, 80, 0.25f, 0.25f);
	d.rotAngle = 90;
	s = CreateGeometry(d);
	CheckRect(s.bounds, 0, -20, 20, 260);

	// Scale about the centre keeps the centre fixed
	d = MakeDef(0, 0, 100, 40, 0.5f, 0.5f);
	d.scalePoint = PointCenter;
	s = CreateGeometry(d);
	CheckRect(s.bounds, 25, 10, 75, 30);

	// Order: scale happens before rotation. A 100x20 bar scaled by (0.5, 1) about its
	// top-left becomes (0,0)-(50,20); rotating that 90 degrees about the *unscaled*
	// centre (50,10) gives a 20 wide, 50 tall bar at x 40..60, y -40..10.
	d = MakeDef(0, 0, 100, 20, 0.5f, 1);
	d.rotAngle = 90;
	d.rotPoint = PointCenter;
	s = CreateGeometry(d);
	CHECK_NEAR(s.bounds.Width(), 20, 1e-3);
	CHECK_NEAR(s.bounds.Height(), 50, 1e-3);
	CheckRect(s.bounds, 40, -40, 60, 10);

	// Skew Y by 45 degrees about the top-left: the right edge drops by the width
	d = MakeDef(0, 0, 40, 10);
	d.skewAngleY = 45;
	s = CreateGeometry(d);
	CheckRect(s.bounds, 0, 0, 40, 50);
	CHECK(s.world.ContainsPoint(39, 44));
	CHECK(!s.world.ContainsPoint(1, 44));

	// Translate keeps everything consistent
	s.Translate(100, -5);
	CheckRect(s.bounds, 100, -5, 140, 45);
	const Vec2 corner = s.transform.Apply({ 40, 0 });
	CHECK_NEAR(corner.x, 140, 1e-3); CHECK_NEAR(corner.y, 35, 1e-3);
}

static void TestPlayer()
{
	// The collision points lie on the outline, so they must count as inside it
	const ConvexPolygon outline = PlayerShape::OutlineAt(0, 0);
	for (const Vec2& p : PlayerShape::CollisionPoints)
		CHECK(outline.ContainsPoint(p.x, p.y));

	CheckRect(outline.Bounds(), 0, 0, PlayerShape::Width, PlayerShape::Height);

	// Player standing 3px into a floor: the intersection is 3px tall and only the
	// feet collision points are inside it - this is what penetration resolution sees
	const PlatformShape floor = CreateGeometry(MakeDef(-100, 100, 400, 50));
	const float px = 50, py = 100 - PlayerShape::Height + 3;
	const ConvexPolygon hit = floor.world.Intersect(PlayerShape::OutlineAt(px, py));
	CHECK(!hit.IsEmpty());
	CHECK_NEAR(hit.Bounds().Height(), 3, 1e-3);

	auto pairHit = [&](int dir) {
		const Vec2 a = PlayerShape::CollisionPoints[dir * 2], b = PlayerShape::CollisionPoints[dir * 2 + 1];
		return hit.ContainsPoint(a.x + px, a.y + py) || hit.ContainsPoint(b.x + px, b.y + py);
	};
	CHECK(!pairHit(0));  // top
	CHECK(pairHit(1));   // bottom
	CHECK(!pairHit(2));  // left
	CHECK(!pairHit(3));  // right

	// Standing exactly on the floor (touching) is not an intersection
	CHECK(floor.world.Intersect(PlayerShape::OutlineAt(px, 100 - PlayerShape::Height)).IsEmpty());
}

// Every object in every level: the world polygon's area must equal the rectangle's
// area times |det| of the transform. Rotation has det 1, scale sx*sy, and a skew
// (x' = x + y*tan(ax), y' = y + x*tan(ay)) has det 1 - tan(ax)*tan(ay).
static void TestLevels(const std::filesystem::path& dir)
{
	std::error_code ec;
	if (!std::filesystem::is_directory(dir, ec))
	{
		std::printf("SKIP level checks: %s is not a directory\n", dir.string().c_str());
		return;
	}

	int levels = 0, objects = 0;
	for (const auto& entry : std::filesystem::directory_iterator(dir))
	{
		if (entry.path().extension() != ".ssf") continue;

		LevelFile level;
		const bool loaded = level.Load(entry.path().string().c_str());
		CHECK(loaded);
		if (!loaded) { std::printf("  %s: %s\n", entry.path().string().c_str(), level.error.c_str()); continue; }

		levels++;
		for (const GeometryDefinition& d : level.defs)
		{
			const PlatformShape s = CreateGeometry(d);
			const double deg = 3.14159265358979323846 / 180.0;
			const double skewDet = 1.0 - std::tan(d.skewAngleX * deg) * std::tan(d.skewAngleY * deg);
			const double expected = std::fabs(static_cast<double>(d.width) * d.height * d.scaleX * d.scaleY * skewDet);
			CHECK(s.world.Points().size() == 4);
			CHECK_NEAR(s.world.Area(), expected, expected * 1e-4 + 1e-3);
			CHECK(!s.bounds.IsEmpty());
			objects++;
		}
	}
	std::printf("checked %d objects in %d levels\n", objects, levels);
	CHECK(levels > 0);
}

void RunGeometryTests(const char* levelsDir)
{
	TestAffine();
	TestContainsPoint();
	TestIntersect();
	TestCreateGeometry();
	TestPlayer();
	TestLevels(levelsDir);
}
