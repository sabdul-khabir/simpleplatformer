// SimplePlatformer.h - the game simulation from Katy Coe's
// "2D Platform Games Part 11: Collision Detection Edge Cases for The Uninitiated"
//
// Port notes:
//   - This is the physics/collision half of the original MyProgram class. It has no
//     dependency on SDL or any renderer, so it can be unit tested and driven by
//     scripted input. Drawing reads the public state below.
//   - Step() is the original UpdateObjects(), run once per fixed GameClock step.
//   - Direct2D geometry calls are replaced with Geometry2D (see Geometry2D.h).
//   - GetAsyncKeyState() is replaced with a GameInput passed to Step().
//   - The B/S debug toggles (which busy-waited for the key to be released) are the
//     app's job now and are not part of the simulation.

#pragma once

#include <string>
#include <vector>

#include "Animation.h"
#include "Geometry2D.h"
#include "SimpleLevelFile.h"
#include "SimplePlatform.h"
#include "SimpleSurface.h"

// Player controls held down during a simulation step
struct GameInput
{
	bool left = false;
	bool right = false;
	bool up = false;
	bool down = false;
	bool jump = false;
};

// Switches for exploring the collision code.
// With everything at its default the simulation is exactly the Part 11 code. Turning a
// fix off restores the code as it was *before* the article changed it, so the bug it
// describes comes back (the article's section and test level are listed for each).
struct CollisionOptions
{
	static constexpr int MaxIterations = 8;

	// "Thick and Steep-incline pass-through platforms" - thick platforms
	// (big-pass-thru-test): only snap the player up onto a pass-through platform when
	// the correction is 5px or less, or not while jumping. Off: the Part 8 condition.
	bool thickPassThrough = true;

	// Same section - steep platforms (big-pass-thru-test-2): only count side contacts
	// when moving away from that side. Off: any side contact counts (Part 8).
	bool steepPassThrough = true;

	// "Being killed by crush detection when the player is really just stuck" (wedge):
	// only moving platforms can crush the player. Off: any platforms can.
	bool crushOnlyByMoving = true;

	// "Over-correction when the player is wedged between platforms" (wedge): when
	// wedged, stay where you were. Off: the solver's (bad) correction is kept.
	bool wedgeRestorePosition = true;

	// "Being propelled up a ladder when entering it from the side and jumping"
	// (1-default): only snap onto a ladder top when the player's top isn't touching it.
	bool ladderSideEntry = true;

	// "Inability to jump when moving down a steep slope / Cheating acceleration on
	// low-friction platforms" (test world 1-v1): use normal X acceleration in flight.
	bool flightAcceleration = true;

	// "Jumping while on a fast upwards-moving platform" (jez01): add the platform's
	// speed to the jump, and keep landing on the platform you jumped from.
	bool jumpRelativeToPlatform = true;

	// How to decide the player was crushed. The repository code counts contacts per
	// side over all solver iterations (top + bottom > 2); the article shows flags
	// (top && bottom).
	enum class CrushTest { Counts, Flags };
	CrushTest crushTest = CrushTest::Counts;

	// Contact solver iterations per step (3 in the original), 1..MaxIterations
	int iterations = 3;
};

// What the contact solver did during the last Step(), for drawing and inspection.
// Only filled in when PlatformerSim::captureDebug is true.
struct SolverDebug
{
	struct Contact
	{
		int iteration = 0;
		int platformIndex = -1;            // index into worldGeometry
		ConvexPolygon intersection;        // player outline (after this object's speculative step) vs the platform
		float intX = 0, intY = 0;          // size of the intersection's bounds (the penetration depths)
		unsigned pointsHit = 0;            // bit i set: collision point i is inside the intersection
		float moveInX = 0, moveInY = 0;    // movement vector before this object was processed
		float moveOutX = 0, moveOutY = 0;  // ... and after
	};

	float startX = 0, startY = 0;          // player position before the step
	int iterationsRun = 0;
	RectF sweptBounds[CollisionOptions::MaxIterations];   // player bounds + this step's movement, per iteration
	std::vector<Contact> contacts;
	bool crushed = false;
	bool wedged = false;
};

// Main game simulation
class PlatformerSim
{
public:
	PlatformerSim();

	// Load a level and spawn the player at its start position.
	// The level is moved so that its bottom-left is at (0, resolutionY), as in the
	// original. Returns false (leaving the current level in place) on failure.
	bool LoadLevel(const std::string& filename, int resolutionY);

	// Load from an already parsed level file
	void LoadLevel(const LevelFile& level, int resolutionY);

	// Advance the simulation by one fixed GameClock step (the original UpdateObjects()).
	// The caller is responsible for calling GameClock::Step() first.
	void Step(const GameInput& input);

	// Re-spawn the player if he/she dies
	void spawnPlayer();

	// Description of the last LoadLevel() failure
	std::string loadError;

	// Fix switches and solver settings (see CollisionOptions)
	CollisionOptions options;

	// Record what the solver does each step into 'debug'
	bool captureDebug = false;
	SolverDebug debug;

	// ---------------------------------------------------------------------------
	// State (public so it can be drawn and inspected)
	// ---------------------------------------------------------------------------

	// The background image filenames from the level
	std::string backgroundFile;
	std::string mediumgroundFile;

	// Player movement animation functions and flags
	Animation playerXanim;
	Animation playerJumpAnim;
	Animation playerLadderAnim;
	int playerXfacing;

	// All the landscape objects (platforms and walls)
	std::vector<Platform> worldGeometry;

	// World extents from origin
	float levelExtentX, levelExtentY;

	// The player's start position in the level
	float playerStartX, playerStartY;

	// The player's current position (top-left co-ordinate of sprite)
	float playerX, playerY;

	// The width and height of the player sprite
	int playerW, playerH;

	// Amount to scale all movements by
	float mScale;

	// The amount of X acceleration to apply when the player moves forward (current direction of travel) or backwards (opposite direction)
	// The amount of X deceleration to apply when the player does not attempt to move left or right
	// These are updated depending on the type of the last surface stood on
	float accXf, accXb, decX;

	// The amount of Y acceleration to apply on each frame due to the force of gravity
	// This is updated depending on the type of the last surface stood on, and reset when in mid-air
	float accY;

	// The amount of Y deceleration to apply on each frame when the player does not try to move up or down
	// This is updated depending on the type of the last surface stood on, and reset when in mid-air
	float decY;

	// The amount of X and Y movement to occur on the next frame
	float speedX, speedY;

	// The maximum movement speed allowed for the player
	// This is updated depending on the type of the last surface stood on
	float maxSpeedX, maxSpeedY;

	// The amount of upward force to apply when the player first presses jump
	float jumpStartSpeedY;

	// The platform we are currently standing on and which parts of the player are touching it
	// Used for various calculations and restraints
	Platform* standingPlatform;
	bool standingL, standingR, standingT, standingB;

	// The platform we were previously standing on (if we are currently on a platform,
	// this will be the same as standingPlatform)
	Platform* previousPlatform;

	// True if currently jumping (prevents the player jumping while in mid-air)
	bool jumping;

	// True if the jump key is currently held down (key must be released to allow a new jump)
	bool jumpKeyDown;

	// The platform we jumped from (if currently jumping). This is only needed for platforms
	// with no collision detection (eg. ladders) to allow its physics model to be ignored
	// while we are jumping while still inside them, otherwise you get strange effects.
	Platform* jumpPlatform;

	// Is the player dead?
	bool dead;

	// How many times the player has died (been re-spawned) since the level was loaded
	int deaths;

	// The maximum number of iterations for the contact solver to run per frame is now
	// options.iterations (3 by default, as in the original); the arrays below are sized
	// for the largest setting
	static const int MaxIterations = CollisionOptions::MaxIterations;

	// A list of objects this frame for which the player is currently within the bounding boxes of
	// (these are the only objects that will be tested for collision).
	// The original used std::set<Platform*>, which iterates in address order - the same
	// as worldGeometry order - so a vector in worldGeometry order behaves identically.
	std::vector<Platform*> boundObjects;

	// Statistics on the contact solver per frame (for information only)
	typedef struct {
		int boundConstraints;
		int penetrationCorrections;
		int specSteps;
		int specDiscards;
		int contacts;
	} CollisionData;

	CollisionData CollisionStats[MaxIterations];

	// Movement vector candidates from the collision detection code (for information only)
	std::vector<std::pair<float, float> > nextMoveCandidate[MaxIterations];

	// Collision points to test on the player sprite
	Vec2 collisionPoint[8];
};
