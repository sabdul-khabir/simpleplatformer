// Tests for GameClock, Animation (Simple2D port) and Platform

#include "Animation.h"
#include "GameClock.h"
#include "SimplePlatform.h"
#include "SimpleLevelFile.h"
#include "TestFramework.h"

#include <filesystem>
#include <vector>

// Advance simulation time by a whole number of steps closest to 'ms'
static void AdvanceMs(double ms)
{
	const int n = static_cast<int>(ms / GameClock::StepMs + 0.5);
	for (int i = 0; i < n; i++)
		GameClock::Step();
}

static void TestClock()
{
	GameClock::Reset();
	CHECK(GameClock::NowMs() == 0.0);
	for (int i = 0; i < GameClock::StepsPerSecond; i++)
		GameClock::Step();
	CHECK(GameClock::NowMs() == 1000.0);
	CHECK(GameClock::StepCount() == GameClock::StepsPerSecond);

	// 60 px/s moves 1px per 1/60s step
	CHECK_NEAR(GameClock::LinearMovement(60.0f), 1.0, 1e-6);

	FixedStepper s;
	CHECK(s.Advance(0.1) == 6);
	CHECK(s.Advance(0.0) == 0);
	CHECK(s.Advance(1.0 / 120.0) == 0);                     // half a step is carried over...
	CHECK(s.Advance(1.0 / 120.0 + 1e-9) == 1);              // ...until it adds up to one
	CHECK(s.Advance(5.0) == FixedStepper::MaxStepsPerFrame); // long stalls are capped
	CHECK(s.Advance(0.0) == 0);                              // and the backlog is dropped

	s.Reset();
	s.SetTimeScale(0.5);
	CHECK(s.Advance(0.11) == 3);                             // slow motion: 0.055s simulated
	s.SetTimeScale(0.0);
	CHECK(s.Advance(1.0) == 0);                              // frozen
}

static void TestAnimation()
{
	// Linear, repeating (the player's walk cycle: frames 0..7 every 500ms)
	GameClock::Reset();
	Animation walk = Animation::FromTo(0, 7, 500, false);
	CHECK_NEAR(walk.GetAnimOffset(), 0, 1e-9);
	AdvanceMs(250);
	CHECK_NEAR(walk.GetAnimOffset(), 3.5, 1e-9);
	AdvanceMs(250);
	CHECK_NEAR(walk.GetAnimOffset(), 0, 1e-9);      // wrapped
	AdvanceMs(250);
	CHECK_NEAR(walk.GetAnimOffset(), 3.5, 1e-9);

	// FromTo starts paused by default, like Simple2D
	GameClock::Reset();
	Animation paused = Animation::FromTo(0, 7, 500);
	AdvanceMs(250);
	CHECK(paused.IsPaused());
	CHECK_NEAR(paused.GetAnimOffset(), 0, 1e-9);
	paused.Reset();                                   // Reset() starts it from now
	AdvanceMs(100);
	CHECK_NEAR(paused.GetAnimOffset(), 1.4, 1e-9);

	// Pause holds the position, resume continues from it
	paused.Pause();
	AdvanceMs(300);
	CHECK_NEAR(paused.GetAnimOffset(), 1.4, 1e-9);
	paused.Pause(false);
	AdvanceMs(100);
	CHECK_NEAR(paused.GetAnimOffset(), 2.8, 1e-9);

	// Reset(true) rewinds and holds at the start (used when the player stops)
	paused.Reset(true);
	AdvanceMs(100);
	CHECK_NEAR(paused.GetAnimOffset(), 0, 1e-9);

	// Clamp (the jump animation: 0..2 over 200ms then hold)
	GameClock::Reset();
	Animation jump(Animations::Linear, 200, 2.0, 0.0, Animation::Clamp, false);
	AdvanceMs(100);
	CHECK_NEAR(jump.GetAnimOffset(), 1.0, 1e-9);
	CHECK(!jump.Done());
	AdvanceMs(300);
	CHECK_NEAR(jump.GetAnimOffset(), 2.0, 1e-9);
	CHECK(jump.Done());

	// Reverse: 0..1 then 1..0
	GameClock::Reset();
	Animation rev(Animations::Linear, 1000, 100.0, 0.0, Animation::Reverse, false);
	AdvanceMs(250);
	CHECK_NEAR(rev.GetAnimOffset(), 25, 1e-6);
	AdvanceMs(1000);
	CHECK_NEAR(rev.GetAnimOffset(), 75, 1e-6);       // 1.25 cycles -> on the way back
	AdvanceMs(1000);
	CHECK_NEAR(rev.GetAnimOffset(), 25, 1e-6);

	// Base offset and crop range
	GameClock::Reset();
	Animation crop(Animations::Linear, 1000, 100.0, 10.0, 0.25, 0.75, Animation::Repeat, false);
	CHECK_NEAR(crop.GetAnimOffset(), 35, 1e-6);       // 0.25 * 100 + 10
	AdvanceMs(500);
	CHECK_NEAR(crop.GetAnimOffset(), 60, 1e-6);       // 0.5  * 100 + 10
	Animation cropBack(Animations::Linear, 1000, 100.0, 0.0, 0.75, 0.25, Animation::Repeat, false);
	CHECK_NEAR(cropBack.GetAnimOffset(), 75, 1e-6);   // reversed crop starts at the upper end
	CHECK_NEAR(cropBack.GetAnimOffset(0.5), 50, 1e-6);

	// Sin / Cos paths, as used by moving platforms
	GameClock::Reset();
	Animation c(Animations::Cos, 1000, 50.0, 0.0, Animation::Repeat, false);
	Animation s(Animations::Sin, 1000, 50.0, 0.0, Animation::Repeat, false);
	CHECK_NEAR(c.GetAnimOffset(), 50, 1e-6);
	CHECK_NEAR(s.GetAnimOffset(), 0, 1e-6);
	AdvanceMs(250);
	CHECK_NEAR(c.GetAnimOffset(), 0, 1e-6);
	CHECK_NEAR(s.GetAnimOffset(), 50, 1e-6);

	// SetPos while paused
	Animation pos = Animation::FromTo(0, 10, 1000);
	pos.SetPos(0.5);
	CHECK_NEAR(pos.GetAnimPos(), 0.5, 1e-9);

	// Movement type mapping (MT_Unknown would have crashed the original)
	CHECK(Animations::ForMovementType(MT_Linear) == Animations::Linear);
	CHECK(Animations::ForMovementType(MT_Cosine) == Animations::Cos);
	CHECK(Animations::ForMovementType(MT_Sine) == Animations::Sin);
	CHECK(Animations::ForMovementType(MT_Unknown) == Animations::WaitZero);

	// A zero interval doesn't produce NaN
	Animation zero(Animations::Linear, 0, 5.0, 1.0, Animation::Repeat, false);
	AdvanceMs(100);
	CHECK_NEAR(zero.GetAnimOffset(), 1.0, 1e-9);
}

void RunAnimationTests()
{
	TestClock();
	TestAnimation();
}

// ---------------------------------------------------------------------------
// Platforms
// ---------------------------------------------------------------------------

static GeometryDefinition PlatformDef(int x, int y, bool moving)
{
	GeometryDefinition d;
	d.surface = SurfaceType::Normal;
	d.topLeftX = x; d.topLeftY = y;
	d.width = 400; d.height = 80;
	d.scaleX = d.scaleY = 0.25f;
	d.moving = moving;
	d.moveFuncX = MT_Linear; d.moveIntervalX = 1000; d.moveAmplitudeX = 200;
	d.moveFuncY = MT_Linear; d.moveIntervalY = 1000; d.moveAmplitudeY = 0;
	return d;
}

static void TestPlatform()
{
	// Static platform: shape from the definition, Update() does nothing
	GameClock::Reset();
	Platform still(PlatformDef(100, 200, false));
	CHECK_NEAR(still.bounds.left, 100, 1e-4); CHECK_NEAR(still.bounds.top, 200, 1e-4);
	CHECK_NEAR(still.bounds.right, 200, 1e-4); CHECK_NEAR(still.bounds.bottom, 220, 1e-4);
	AdvanceMs(500);
	still.Update();
	CHECK_NEAR(still.bounds.left, 100, 1e-4);
	CHECK_NEAR(still.previousBounds.left, 100, 1e-4);

	// Moving platform: 200px to the right over one second, repeating
	GameClock::Reset();
	Platform mover(PlatformDef(100, 200, true));
	mover.Update();
	CHECK_NEAR(mover.bounds.left, 100, 1e-4);
	AdvanceMs(500);
	mover.Update();
	CHECK_NEAR(mover.bounds.left, 200, 1e-4);
	CHECK_NEAR(mover.previousBounds.left, 100, 1e-4);   // carry distance this frame = 100
	CHECK_NEAR(mover.bounds.top, 200, 1e-4);
	CHECK_NEAR(mover.bounds.Width(), 100, 1e-4);         // size never changes
	// The world polygon moved with the bounds
	CHECK(mover.geom.world.ContainsPoint(250, 210));
	CHECK(!mover.geom.world.ContainsPoint(150, 210));

	// Moves are truncated to whole pixels, as in the original
	GameClock::Reset();
	GeometryDefinition slowDef = PlatformDef(0, 0, true);
	slowDef.moveAmplitudeX = 3;
	Platform slow(slowDef);
	slow.Update();
	AdvanceMs(50);                                        // 0.15px
	slow.Update();
	CHECK_NEAR(slow.bounds.left, 0, 1e-4);
	AdvanceMs(300);                                       // 1.05px
	slow.Update();
	CHECK_NEAR(slow.bounds.left, 1, 1e-4);

	// Offset (placing the level in the world) shifts the shape and the movement origin
	GameClock::Reset();
	Platform shifted(PlatformDef(100, 200, true));
	shifted.Offset(10, -20);
	CHECK(shifted.defaultX == 110 && shifted.defaultY == 180);
	CHECK_NEAR(shifted.bounds.left, 110, 1e-4); CHECK_NEAR(shifted.bounds.top, 180, 1e-4);
	AdvanceMs(500);
	shifted.Update();
	CHECK_NEAR(shifted.bounds.left, 210, 1e-4);
	CHECK_NEAR(shifted.bounds.top, 180, 1e-4);
}

// Every level: build all platforms and run them for 5 simulated seconds.
// Static platforms must not move; moving ones must keep their size.
static void TestLevelPlatforms(const std::filesystem::path& dir)
{
	std::error_code ec;
	if (!std::filesystem::is_directory(dir, ec)) return;

	int movingCount = 0;
	for (const auto& entry : std::filesystem::directory_iterator(dir))
	{
		if (entry.path().extension() != ".ssf") continue;

		LevelFile level;
		if (!level.Load(entry.path().string().c_str())) continue;

		GameClock::Reset();
		std::vector<Platform> platforms;
		for (const GeometryDefinition& d : level.defs)
			platforms.emplace_back(d);

		std::vector<RectF> start;
		for (const Platform& p : platforms)
			start.push_back(p.bounds);

		bool staticOk = true, sizeOk = true;
		for (int step = 0; step < 5 * GameClock::StepsPerSecond; step++)
		{
			GameClock::Step();
			for (size_t i = 0; i < platforms.size(); i++)
			{
				Platform& p = platforms[i];
				p.Update();
				if (!p.moving)
				{
					staticOk &= p.bounds.left == start[i].left && p.bounds.top == start[i].top;
				}
				else
				{
					sizeOk &= std::fabs(p.bounds.Width() - start[i].Width()) < 1e-3f
						&& std::fabs(p.bounds.Height() - start[i].Height()) < 1e-3f;
				}
			}
		}

		for (const Platform& p : platforms)
			movingCount += p.moving;

		CHECK(staticOk);
		CHECK(sizeOk);
		if (!staticOk || !sizeOk)
			std::printf("  in %s\n", entry.path().string().c_str());
	}
	std::printf("ran %d moving platforms for 5 simulated seconds\n", movingCount);
}

void RunPlatformTests(const char* levelsDir)
{
	TestPlatform();
	TestLevelPlatforms(levelsDir);
}
