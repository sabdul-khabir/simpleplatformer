// Scripted, headless tests of the ported Part 11 game simulation.
// Each scenario drives PlatformerSim with fixed inputs on fixed simulation steps,
// so results are fully repeatable.

#include "GameClock.h"
#include "SimplePlatformer.h"
#include "TestFramework.h"

#include <filesystem>
#include <string>

namespace
{
	const int ResolutionY = 480;

	void Run(PlatformerSim& sim, const GameInput& in, int steps)
	{
		for (int i = 0; i < steps; i++)
		{
			GameClock::Step();
			sim.Step(in);
		}
	}

	GameInput Right() { GameInput g; g.right = true; return g; }
	GameInput Jump() { GameInput g; g.jump = true; return g; }

	std::string LevelPath(const char* dir, const char* name)
	{
		return (std::filesystem::path(dir) / name).string();
	}

	bool Load(PlatformerSim& sim, const char* dir, const char* name)
	{
		const bool ok = sim.LoadLevel(LevelPath(dir, name), ResolutionY);
		if (!ok) std::printf("  cannot load %s: %s\n", name, sim.loadError.c_str());
		return ok;
	}
}

// Every level: the player lands on something and stays alive when left alone
static void TestEveryLevelLands(const char* dir)
{
	std::error_code ec;
	if (!std::filesystem::is_directory(dir, ec)) return;

	for (const auto& entry : std::filesystem::directory_iterator(dir))
	{
		if (entry.path().extension() != ".ssf") continue;

		PlatformerSim sim;
		const bool loaded = sim.LoadLevel(entry.path().string(), ResolutionY);
		CHECK(loaded);
		if (!loaded) continue;

		Run(sim, {}, 2 * GameClock::StepsPerSecond);
		const bool ok = sim.standingPlatform != nullptr && sim.deaths == 0 && !sim.jumping;
		CHECK(ok);
		if (!ok)
			std::printf("  %s: standing=%d deaths=%d jumping=%d at (%.1f, %.1f)\n", entry.path().filename().string().c_str(),
				sim.standingPlatform != nullptr, sim.deaths, sim.jumping, sim.playerX, sim.playerY);
	}
}

// Walking, decelerating and jumping on flat ground
static void TestBasicMovement(const char* dir)
{
	PlatformerSim sim;
	if (!Load(sim, dir, "level1.ssf")) { CHECK(false); return; }

	Run(sim, {}, 60);
	const float groundY = sim.playerY;
	const float startX = sim.playerX;
	CHECK(sim.standingPlatform != nullptr);

	// Walk right: accelerates up to the Normal surface's maximum speed
	Run(sim, Right(), 30);
	CHECK(sim.playerX > startX + 20);
	CHECK(sim.speedX > 0);
	CHECK(sim.speedX <= GetSurface(SurfaceType::Normal).maxSpeedX);
	CHECK(sim.playerXfacing == 1);
	CHECK_NEAR(sim.playerY, groundY, 1e-3);

	// Let go: decelerates to a stop
	Run(sim, {}, 60);
	CHECK(sim.speedX == 0);
	const float stoppedX = sim.playerX;
	Run(sim, {}, 30);
	CHECK(sim.playerX == stoppedX);

	// Jump: leaves the ground, rises, comes back down onto the same surface
	Run(sim, Jump(), 1);
	CHECK(sim.jumping);
	Run(sim, {}, 15);
	CHECK(sim.playerY < groundY - 20);
	CHECK(sim.standingPlatform == nullptr);
	Run(sim, {}, 90);
	CHECK(!sim.jumping);
	CHECK(sim.standingPlatform != nullptr);
	CHECK_NEAR(sim.playerY, groundY, 1e-3);
	CHECK(sim.deaths == 0);

	// Holding jump does not jump again after landing (key must be released)
	Run(sim, Jump(), 1);
	CHECK(sim.jumping);
	Run(sim, Jump(), 120);
	CHECK(!sim.jumping);
	CHECK_NEAR(sim.playerY, groundY, 1e-3);
}

// The wedge.ssf scenario: jump onto the rising ramp and walk right into the gap
// between the two ramps for 8 seconds. Returns false if the level can't be loaded.
static bool RunWedge(PlatformerSim& sim, const char* dir, const CollisionOptions& options = CollisionOptions())
{
	if (!Load(sim, dir, "wedge.ssf")) return false;
	sim.options = options;

	GameInput rightJump = Right();
	rightJump.jump = true;

	Run(sim, Right(), 40);       // walk to the foot of the ramp
	Run(sim, rightJump, 10);     // jump onto it
	Run(sim, Right(), 8 * GameClock::StepsPerSecond);
	return true;
}

// Part 11: "Being killed by crush detection when the player is really just stuck" and
// "Over-correction when the player is wedged between platforms" (wedge.ssf).
// The player must stop in the gap - not die, and not be thrown back.
static void TestWedge(const char* dir)
{
	PlatformerSim sim;
	if (!RunWedge(sim, dir)) { CHECK(false); return; }

	CHECK(sim.deaths == 0);
	CHECK(sim.playerX > 380);    // got well up the ramp into the narrowing gap

	// Wedged: holding right for another two seconds moves the player nowhere
	const float x = sim.playerX, y = sim.playerY;
	Run(sim, Right(), 2 * GameClock::StepsPerSecond);
	CHECK(sim.playerX == x);
	CHECK(sim.playerY == y);
	CHECK(sim.deaths == 0);
}

// The jez01.ssf scenario: ride the fast moving pass-through platform and repeatedly
// jump off it while it is moving upwards. Returns how many jumps were made from the
// platform (the player only gets back onto it by landing on it again).
static int RunJez(PlatformerSim& sim, const char* dir, const CollisionOptions& options = CollisionOptions())
{
	if (!Load(sim, dir, "jez01.ssf")) return -1;
	sim.options = options;

	const Platform* mover = nullptr;
	for (const Platform& p : sim.worldGeometry)
		if (p.moving) mover = &p;
	if (!mover) return -1;

	// Walk under the platform's path
	for (int i = 0; i < 300 && sim.playerX < 220; i++)
		Run(sim, Right(), 1);

	int ridingJumps = 0;
	for (int i = 0; i < 12 * GameClock::StepsPerSecond; i++)
	{
		GameInput in;
		const bool onMover = sim.standingPlatform == mover;
		const float vy = mover->bounds.bottom - mover->previousBounds.bottom;

		// Jump onto the platform near its lowest point...
		if (!onMover && !sim.jumping && sim.standingPlatform && mover->bounds.top >= 440 && vy <= 0)
			in.jump = true;

		// ...then jump off it while it is moving up quickly
		if (onMover && !sim.jumping && vy < -4)
		{
			in.jump = true;
			ridingJumps++;
		}

		Run(sim, in, 1);
	}
	return ridingJumps;
}

// Part 11: "Jumping while on a fast upwards-moving platform" (jez01.ssf).
// The article's fix makes the jump relative to the platform and keeps the platform
// you jumped from solid underneath you, so the player keeps riding it.
static void TestJumpFromFastPlatform(const char* dir)
{
	PlatformerSim sim;
	const int ridingJumps = RunJez(sim, dir);
	CHECK(ridingJumps >= 5);
	CHECK(sim.deaths == 0);
}

// Switching Part 11 fixes off brings their problems back
static void TestFixSwitches(const char* dir)
{
	// Defaults are the published Part 11 code
	const CollisionOptions defaults;
	CHECK(defaults.thickPassThrough && defaults.steepPassThrough && defaults.crushOnlyByMoving && defaults.wedgeRestorePosition
		&& defaults.ladderSideEntry && defaults.flightAcceleration && defaults.jumpRelativeToPlatform);
	CHECK(defaults.crushTest == CollisionOptions::CrushTest::Counts);
	CHECK(defaults.iterations == 3);

	// Without "only moving platforms crush", walking into the wedge kills the player
	{
		CollisionOptions o;
		o.crushOnlyByMoving = false;
		PlatformerSim sim;
		if (RunWedge(sim, dir, o))
			CHECK(sim.deaths >= 1);
	}

	// With a single contact solver iteration the wedge can't be resolved: the player is
	// pushed out through the bottom of the ramp and walks on along the floor beneath it,
	// instead of stopping in the gap at x ~425 (and soon walks off the end of the level)
	{
		CollisionOptions o;
		o.iterations = 1;
		PlatformerSim sim;
		if (RunWedge(sim, dir, o))
			CHECK(sim.playerX > 600);
	}

	// Without the jez01 fix the player loses the platform: it overtakes them during the
	// jump and they fall through it instead of landing on it again
	{
		PlatformerSim withFix, withoutFix;
		CollisionOptions o;
		o.jumpRelativeToPlatform = false;
		const int ridesWith = RunJez(withFix, dir);
		const int ridesWithout = RunJez(withoutFix, dir, o);
		CHECK(ridesWithout >= 0 && ridesWithout < ridesWith);
	}
}

// The solver debug capture records what happened in a step
static void TestSolverDebug(const char* dir)
{
	PlatformerSim sim;
	if (!Load(sim, dir, "level1.ssf")) { CHECK(false); return; }

	// Not recording by default
	Run(sim, {}, 1);
	CHECK(sim.debug.contacts.empty() && sim.debug.iterationsRun == 0);

	// Fall onto the floor while recording: the landing shows up as a contact where
	// the feet collision points (2 and 3) are inside the intersection
	sim.captureDebug = true;
	bool sawLanding = false;
	for (int i = 0; i < 60 && !sawLanding; i++)
	{
		Run(sim, {}, 1);
		CHECK(sim.debug.iterationsRun >= 1);
		for (const SolverDebug::Contact& c : sim.debug.contacts)
			if ((c.pointsHit & 0x0C) && c.moveOutY < c.moveInY)
				sawLanding = true;
	}
	CHECK(sawLanding);
	CHECK(sim.standingPlatform != nullptr);
}

// The simulation is deterministic: the same inputs give the same result
static void TestDeterminism(const char* dir)
{
	float x[2] = {}, y[2] = {};
	for (int run = 0; run < 2; run++)
	{
		PlatformerSim sim;
		if (!Load(sim, dir, "default (2).ssf")) { CHECK(false); return; }
		for (int i = 0; i < 6 * GameClock::StepsPerSecond; i++)
		{
			GameInput in;
			in.right = (i / 90) % 2 == 0;
			in.left = !in.right;
			in.jump = (i % 47) < 5;
			Run(sim, in, 1);
		}
		x[run] = sim.playerX;
		y[run] = sim.playerY;
	}
	CHECK(x[0] == x[1]);
	CHECK(y[0] == y[1]);
}

void RunSimTests(const char* levelsDir)
{
	TestEveryLevelLands(levelsDir);
	TestBasicMovement(levelsDir);
	TestWedge(levelsDir);
	TestJumpFromFastPlatform(levelsDir);
	TestFixSwitches(levelsDir);
	TestSolverDebug(levelsDir);
	TestDeterminism(levelsDir);
}
