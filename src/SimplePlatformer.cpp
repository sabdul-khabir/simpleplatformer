// Simple 2D platform game
// Written by Katy Coe
// (c) Katy Coe 2013
// No unauthorized copying or re-distribution.
// www.djkaty.com
//
// SDL3 port: the simulation half of the Part 11 game. The collision code in Step()
// is the original UpdateObjects() with only these changes:
//   - Direct2D geometry calls -> Geometry2D (ConvexPolygon / PlatformShape)
//   - LinearMovement(x, updateTick) -> GameClock::LinearMovement(x) (fixed timestep)
//   - GetAsyncKeyState() -> GameInput
//   - min/max macros -> std::min/std::max
// The logic, its order and the original comments are unchanged.

#include "SimplePlatformer.h"
#include "GameClock.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using std::max;
using std::min;

namespace
{
	// Shorthand matching the original's surfaces[(*it)->surface]
	inline const Surface& S(const Platform* p) { return surfaces[static_cast<int>(p->surface)]; }
	inline const Surface& S(SurfaceType t) { return surfaces[static_cast<int>(t)]; }

	inline float LinearMovement(float pixelsPerSecond) { return GameClock::LinearMovement(pixelsPerSecond); }
}

// Main game entry point
PlatformerSim::PlatformerSim()
{
	// Set default player position and width/height
	playerW = PlayerShape::Width;
	playerH = PlayerShape::Height;

	// Set jump force
	mScale = 60.f;

	jumpStartSpeedY = 8.f * mScale;

	jumpKeyDown = false;

	// Set collision points to test on the player sprite
	for (int i = 0; i < 8; i++)
		collisionPoint[i] = PlayerShape::CollisionPoints[i];

	// Setup player movement animations
	playerXanim = Animation::FromTo(0, 7, 500);
	playerJumpAnim = Animation(Animations::Linear, 200, 2.f, 0.f, Animation::Clamp);
	playerLadderAnim = Animation::FromTo(0, 7, 500);

	levelExtentX = levelExtentY = 0;
	playerStartX = playerStartY = 0;
	deaths = 0;

	memset(&CollisionStats, 0, sizeof(CollisionStats));

	spawnPlayer();
}

// Load a level
bool PlatformerSim::LoadLevel(const std::string& filename, int resolutionY)
{
	LevelFile level;
	if (!level.Load(filename.c_str()))
	{
		loadError = level.error;
		return false;
	}

	loadError.clear();
	LoadLevel(level, resolutionY);
	return true;
}

void PlatformerSim::LoadLevel(const LevelFile& level, int ResolutionY)
{
	// Platform animations run on simulation time, which restarts with the level
	GameClock::Reset();

	// Set player start position
	playerStartX = static_cast<float>(level.playerStartX);
	playerStartY = static_cast<float>(level.playerStartY);

	// Configure platforms
	// (the pointers below point into worldGeometry, so clear them first)
	standingPlatform = previousPlatform = jumpPlatform = nullptr;
	boundObjects.clear();
	worldGeometry.clear();
	for (auto it = level.defs.begin(); it != level.defs.end(); it++)
		worldGeometry.push_back(Platform(*it));

	// Configure backgrounds
	backgroundFile = level.backgroundFilename;
	mediumgroundFile = level.mediumgroundFilename;

	// Calculate total bounding box of world
	// (note this starts at 0,0 so the world origin is always included, as in the original)
	struct { long left, top, right, bottom; } worldBounds = { 0, 0, 0, 0 };

	for (auto it = worldGeometry.begin(); it != worldGeometry.end(); it++)
	{
		worldBounds.left = min(static_cast<long>(it->bounds.left), worldBounds.left);
		worldBounds.right = max(static_cast<long>(it->bounds.right), worldBounds.right);
		worldBounds.top = min(static_cast<long>(it->bounds.top), worldBounds.top);
		worldBounds.bottom = max(static_cast<long>(it->bounds.bottom), worldBounds.bottom);
	}

	// Set level extents
	levelExtentX = static_cast<float>(worldBounds.right - worldBounds.left);
	levelExtentY = static_cast<float>(worldBounds.bottom - worldBounds.top);

	// Move game world so that the bottom left is at the world origin (0, ResolutionY)
	long originX = 0, originY = ResolutionY;

	long offsetX = -worldBounds.left + originX;
	long offsetY = -worldBounds.bottom + originY;

	playerStartX += offsetX;
	playerStartY += offsetY;

	for (auto it = worldGeometry.begin(); it != worldGeometry.end(); it++)
		it->Offset(static_cast<int>(offsetX), static_cast<int>(offsetY));

	deaths = 0;

	// Set player defaults
	spawnPlayer();
}

// Per-frame game world update / physics
void PlatformerSim::Step(const GameInput& input)
{
	// The original took a fixed time reference (updateTick) here so that the movement
	// vector was the same each time it was re-calculated during the update. With a fixed
	// timestep, GameClock::LinearMovement() is constant for the whole step anyway.

	// Update the position of any moving platforms
	for (auto it = worldGeometry.begin(); it != worldGeometry.end(); it++)
		it->Update();

	// Flags to specify what kind of collision has occurred
	bool contactXleft = true, contactXright = true, contactYbottom = true, contactYtop = true;

	// Reset collision statistics for this frame
	memset(&CollisionStats, 0, sizeof(CollisionStats));

	// If the player is standing on a moving platform, specify an offset to the desired
	// movement vector to also move him/her relative to the platform's speed
	float nextMoveXextras = 0, nextMoveYextras = 0;

	if (standingPlatform)
		if (standingPlatform->moving)
		{
			// Compute how many pixels the platform has moved by since the last frame
			nextMoveXextras = (standingPlatform->bounds.left - standingPlatform->previousBounds.left);
			nextMoveYextras = (standingPlatform->bounds.bottom - standingPlatform->previousBounds.bottom);
		}

	// Remember how much movement the moving platform caused in Y because of we jump off it,
	// we will need to add this to our vertical speed to stay at a speed relative to the platform
	float originalNextMoveYextras = nextMoveYextras;

	// We shall re-calculate which platform we are standing on
	// We need the platform we were previously standing on to detect transitions
	// between flight and standing on a platform (generally for objects with disabled collision detection)
	Platform* previousFramePlatform = standingPlatform;
	standingPlatform = nullptr;

	Platform* standing = nullptr;

	// Also store which part of the platform is touching the player
	// Used to alter the player's allowed movements for eg. ladders
	standingL = standingR = standingT = standingB = false;

	// Store the original position of the player
	// This is for if we find ourself in a situation where the player is wedged
	// horizontally or vertically by two objects, and shouldn't be allowed to
	// move in the desired axes at all
	float originalPlayerX = playerX;
	float originalPlayerY = playerY;

	// Reset the player collision point hit checks for crushing
	// Unlike the contact* variables, these are not reset after each object is tested
	// as we need to know whether the player is colliding with multiple objects from
	// different directions at the same time to detect being crushed or squashed
	int cPtop = 0, cPbottom = 0, cPleft = 0, cPright = 0;

	// We also need to know if at least one (or more) of the objects the player collides
	// with are moving, since you cannot be crushed by non-moving platforms (your
	// movement is blocked instead as per normal)
	bool cPmoving = false;

	// Exploration: record what the solver does this step
	if (captureDebug)
	{
		debug = SolverDebug();
		debug.startX = playerX;
		debug.startY = playerY;
	}

	// The number of solver iterations is configurable (3 in the original)
	const int iterations = std::clamp(options.iterations, 1, static_cast<int>(MaxIterations));

	// Keep iterating the contact solver until the maximum number of iterations is reached
	// or no collisions are detected
	int iteration;
	for (iteration = 0; iteration < MaxIterations; iteration++)
		nextMoveCandidate[iteration].clear();

	for (iteration = 0; iteration < iterations && (contactXleft || contactXright || contactYbottom || contactYtop); iteration++)
	{
		// Clear list of bounding boxes the player is within
		boundObjects.clear();

		// Calculate the amount of X and Y movement expected by the player this frame
		// including any movement due to standing on a moving platform
		float nextMoveX = LinearMovement(speedX) + nextMoveXextras;
		float nextMoveY = LinearMovement(speedY) + nextMoveYextras;

		// Store the candidate move (for information only - not used in calculations)
		nextMoveCandidate[iteration].push_back(std::pair<float, float>(nextMoveX, nextMoveY));

		// Calculate the total bounding box of the player's current position
		// and his/her expected movement this frame

		// IMPORTANT! We must include the expected movement within the bounding box
		// so that we can correctly select which landscape objects to consider for
		// a potential collision
		RectF playerBounds = {
			min(playerX, playerX + nextMoveX),
			min(playerY, playerY + nextMoveY),
			max(playerX + playerW, playerX + playerW + nextMoveX),
			max(playerY + playerH, playerY + playerH + nextMoveY)
		};

		if (captureDebug)
		{
			debug.sweptBounds[iteration] = playerBounds;
			debug.iterationsRun = iteration + 1;
		}

		// Check each object to see whether it intersects with the player's bounding box
		for (auto it = worldGeometry.begin(); it != worldGeometry.end(); it++)
		{
			// We don't need to check all four corners on each object and player by hand
			// Using a neat quirk of mathematics, we can take the combined bounding box
			// of the player and the object. If it's width or height exceeds the total
			// width or height of the object + the player, then the bounding boxes do
			// not intersect, otherwise they do.
			RectF bounds = {
				min(playerBounds.left, it->bounds.left),
				min(playerBounds.top, it->bounds.top),
				max(playerBounds.right, it->bounds.right),
				max(playerBounds.bottom, it->bounds.bottom)
			};

			// If a bounding box intersects with the player's bounding box, add the
			// geometry to the list of geometries to check for collisions
			if (bounds.right - bounds.left < it->bounds.right - it->bounds.left + playerBounds.right - playerBounds.left
				&& bounds.bottom - bounds.top < it->bounds.bottom - it->bounds.top + playerBounds.bottom - playerBounds.top)
			{
				boundObjects.push_back(&(*it));
				CollisionStats[iteration].boundConstraints++;
			}
		}

		// No collisions found yet
		contactXleft = contactXright = contactYbottom = contactYtop = false;

		float projectedMoveX, projectedMoveY, originalMoveX, originalMoveY;
		float vectorLength;
		int segments;

		// Store the original final expected movement of the player so we can
		// see if it has been modified due to a collision or potential collision later
		originalMoveX = nextMoveX;
		originalMoveY = nextMoveY;

		// Iterate over each object whose bounding box intersects with the player's bounding box
		// until a collision is found
		for (auto it = boundObjects.begin(); it != boundObjects.end() && !contactXleft && !contactXright && !contactYbottom && !contactYtop; it++)
		{
			// Exploration: movement vector before this object is processed
			const float debugMoveInX = nextMoveX, debugMoveInY = nextMoveY;

			// If collision resolution is disabled for the object, skip speculative contacts altogether
			// since we don't need to know if a collision is coming up

			if (!S(*it).allowInside)
			{
				// ================================================================================
				// Speculative contacts section
				//
				// We will traverse along the movement vector of the player from his/her current
				// position until the final position for the frame to check if any geometry lies
				// in the way. If so, the vector is adjusted to end at the geometry's intersection
				// with the player's movement vector. This solves the so-called 'bullet through
				// paper' problem.
				// ================================================================================

				ConvexPolygon specAABB = ConvexPolygon::FromRect(playerBounds);
				ConvexPolygon specIntersection = (*it)->geom.world.Intersect(specAABB);

				RectF specIntBounds = specIntersection.Bounds();

				if (specIntBounds.bottom - specIntBounds.top >= 1 && specIntBounds.right - specIntBounds.left >= 1)
				{
					// We will test the four possible directions of player movement individually
					// dir: 0 = top, 1 = bottom, 2 = left, 3 = right
					for (int dir = 0; dir < 4; dir++)
					{
						// Skip the test if the expected direction of movement makes the test irrelevant
						// For example, we only want to test the top of the player's head when movement is
						// upwards, not downwards. This is really important! If we don't do this, we can
						// get stuck in a ceiling when falling for example.

						if (dir == 0 && nextMoveY > 0) continue;
						if (dir == 1 && nextMoveY < 0) continue;
						if (dir == 2 && nextMoveX > 0) continue;
						if (dir == 3 && nextMoveX < 0) continue;

						// Skip the test if we are allowed to collide with the object from the current
						// direction of movement

						if (dir == 0 && S(*it).allowFromBelow) continue;
						if (dir == 1 && S(*it).allowFromAbove) continue;
						if (dir == 2 && S(*it).allowFromRight) continue;
						if (dir == 3 && S(*it).allowFromLeft)  continue;

						float safeMoveX = max(max(specIntBounds.left - (playerX + playerW), playerX - specIntBounds.right), 0.0f);
						float safeMoveY = max(max(specIntBounds.top - (playerY + playerH), playerY - specIntBounds.bottom), 0.0f);
						float safeVecLen = std::sqrt(safeMoveX * safeMoveX + safeMoveY * safeMoveY);

						// Calculate the length of the movement vector using Pythagoras
						vectorLength = std::sqrt(nextMoveX * nextMoveX + nextMoveY * nextMoveY);

						// Our current position along the anticipated movement vector of the player this frame
						projectedMoveX = nextMoveX * (safeVecLen / vectorLength);
						projectedMoveY = nextMoveY * (safeVecLen / vectorLength);

						vectorLength -= safeVecLen;

						segments = 0;

						// Advance along the vector until it intersects with some geometry
						// or we reach the end
						while (!(*it)->geom.world.ContainsPoint(static_cast<float>(static_cast<int>(collisionPoint[dir * 2].x + playerX + projectedMoveX)),
																static_cast<float>(static_cast<int>(collisionPoint[dir * 2].y + playerY + projectedMoveY)))
							&& !(*it)->geom.world.ContainsPoint(static_cast<float>(static_cast<int>(collisionPoint[dir * 2 + 1].x + playerX + projectedMoveX)),
																static_cast<float>(static_cast<int>(collisionPoint[dir * 2 + 1].y + playerY + projectedMoveY)))
							&& segments < vectorLength)
						{
							projectedMoveX += nextMoveX / vectorLength;
							projectedMoveY += nextMoveY / vectorLength;
							segments++;

							CollisionStats[iteration].specSteps++;
						}

						// If an intersection occurred...
						if (segments < vectorLength)
						{
							// Apply correction for over-movement
							if (segments > 0)
							{
								projectedMoveX -= nextMoveX / vectorLength;
								projectedMoveY -= nextMoveY / vectorLength;
							}

							// Adjust the X or Y component of the vector depending on
							// which direction we are currently testing
							if (dir >= 2 && dir <= 3) nextMoveX = projectedMoveX;
							if (dir >= 0 && dir <= 1) nextMoveY = projectedMoveY;
						}
					}
				}
				else
					CollisionStats[iteration].specDiscards++;
			}

			// ================================================================================
			// Penetration resolution
			//
			// Here we look for existing collisions and nudge the player in the opposite
			// direction until the collision is solved. The purpose of iteration is because
			// the correction may cause collisions with other pieces of geometry. Iteration
			// also solves the so-called 'jitter' problem where a collision between the
			// player and the geometry is constantly solved and then re-introduced as the
			// player's position is nudged backwards and forwards between the same two points
			// repeatedly, creating jitter in the player's movement.
			//
			// NOTE: This code is executed even for objects with collision resolution disabled,
			// and just does hit testing instead. We need this information to determine what
			// platform we are on/in (in = ladders for example) and which parts are touching
			// the player.
			// ================================================================================

			ConvexPolygon intersection = (*it)->geom.world.Intersect(
				PlayerShape::OutlineAt(playerX + nextMoveX, playerY + nextMoveY));

			RectF intersectedBounds = intersection.Bounds();

			// Convert to int to prevent juddering of the character due to floating point rounding errors
			float intX = intersectedBounds.right - intersectedBounds.left;
			float intY = intersectedBounds.bottom - intersectedBounds.top;

			// If collision resolution is disabled for the object, we aren't going to change the movement vector
			// so we store a copy so we can restore it after the hit testing is completed
			float preresMoveX = nextMoveX, preresMoveY = nextMoveY;

			// Exploration: record this intersection and which collision points are inside it
			SolverDebug::Contact debugContact;
			if (captureDebug && !intersection.IsEmpty())
			{
				debugContact.iteration = iteration;
				debugContact.platformIndex = static_cast<int>(*it - worldGeometry.data());
				debugContact.intersection = intersection;
				debugContact.intX = intX;
				debugContact.intY = intY;
				for (int i = 0; i < 8; i++)
					if (intersection.ContainsPoint(collisionPoint[i].x + playerX + preresMoveX, collisionPoint[i].y + playerY + preresMoveY))
						debugContact.pointsHit |= 1u << i;
				debugContact.moveInX = debugMoveInX;
				debugContact.moveInY = debugMoveInY;
			}

			// Process each possible direction of movement
			for (int dir = 0; dir < 4; dir++)
			{
				// Check if a player's collision point intersects with the object
				if (intersection.ContainsPoint(collisionPoint[dir * 2].x + playerX + preresMoveX,
												collisionPoint[dir * 2].y + playerY + preresMoveY)
					|| intersection.ContainsPoint(collisionPoint[dir * 2 + 1].x + playerX + preresMoveX,
												collisionPoint[dir * 2 + 1].y + playerY + preresMoveY))
				{
					// For each case, the movement vector is corrected to avoid a penetration collision

					// Falling into an object with collision resolution disabled is a special case (case 1).
					// If we have just landed on the object from flight (falling), we can either be
					// allowed to continue falling into the object or to stop at the object's
					// surface. The latter is the desired behaviour for ladders. In other words,
					// downward collision detection is temporarily turned on when falling into
					// such an object from flight. When already touching or inside the object,
					// moving downwards is allowed so no penetration resolution is applied.
					switch (dir) {

					case 0: if (!S(*it).allowInside && !S(*it).allowFromBelow)
							{
								nextMoveY += intY;
								cPmoving |= ((*it)->moving);
								cPtop++;
							}
							else
								contactYtop = true;
							break;

					case 1: if ((!S(*it).allowInside || (!previousFramePlatform && !S(*it).allowFallThrough)) && !S(*it).allowFromAbove)
							{
								nextMoveY -= intY;
								cPmoving |= ((*it)->moving);
								cPbottom++;

								if (S(*it).allowInside)
									contactYbottom = true;
							}
							else
								contactYbottom = true;
							break;

					case 2: if (!S(*it).allowInside && !S(*it).allowFromRight)
							{
								nextMoveX += intX;
								cPmoving |= ((*it)->moving);
								cPleft++;
							}
							else
								contactXleft = true;
							break;

					case 3: if (!S(*it).allowInside && !S(*it).allowFromLeft)
							{
								nextMoveX -= intX;
								cPmoving |= ((*it)->moving);
								cPright++;
							}
							else
								contactXright = true;
							break;
					}
				}
			} // End of directional checking

			// Check for contacts
			// IMPORTANT! We can't do this inside the directional loop because we have to make all the
			// adjustments first. Note this contact flag assignment also includes the results of the
			// speculative contacts section.

			// NOTE! We check the original move vector from before any objects were processed
			// rather than the one stored before this object's penetration resolution,
			// since we want to know if we have been displaced from the desired final position but
			// don't care about any intermediate corrections calculated during the processing
			// of previous objects.

			// While the contact* flags are reset for each object to be tested, the cP* flags are
			// aggregated over the whole iteration (all objects to be tested). They are used to test
			// if the player has been crushed by objects in the game world (death). Note you can
			// only be crushed by objects that are moving: if the player walks between two sloping
			// platforms which intersect to a point where both the top and bottom of him/her are
			// touching them, he is simply blocked from walking further.

			// Allowed pass-through directions on pass-through platforms are not considered as
			// collisions overall but the contact* flags are retained temporarily so we can use
			// them in pass-through platform handling below. They are cancelled out afterwards.
			// Note that for pass-through platforms, this code segment only sets contact* flags
			// for sides where pass-through is not allowed. For sides where pass-through is allowed,
			// the flags are set in the loop above.
			if (!S(*it).allowInside)
			{
				if (nextMoveY > originalMoveY) { contactYtop = true; }
				if (nextMoveY < originalMoveY) { contactYbottom = true; }
				if (nextMoveX > originalMoveX) { contactXleft = true; }
				if (nextMoveX < originalMoveX) { contactXright = true; }
			}

			// Pass-through platform handling
			// At this point, we know which edges of the pass-through platform the player is touching,
			// and penetration resolution has been applied to only the sides where pass-through is not
			// allowed. We must now therefore consider which corrections to reverse if we are still
			// passing through the platform.

			// We leverage the fact that standingPlatform is not set (set to in flight) even when moving
			// through a pass-through platform.

			// It's important not to do these tests for objects you are allowed to collide with
			// as they can turn off contacts that should be registered

			// The preresMove* conditions are needed (mostly on contactYbottom) to prevent eg. a jump
			// or other quick move from being interrupted and the player abruptly stopped on the platform
			// just as he/she finishes passing through it.
			if (!S(*it).allowInside)
			{
				// If the top side is solid but we are not yet all the way through the platform,
				// don't apply penetration resolution to force the player up to the surface. We determine
				// this by seeing if the bottom of the player is touching the platform, plus either the
				// top or one of their sides.

				// Contact on the player's left and right sides only count when they are either
				// not moving sideways, or moving away from that side; otherwise if we are not also moving
				// upwards, then we are travelling towards the object (at a downward angle from above)
				// and want collisions to be enabled.

				// If all conditions are satisfied so far, collisions are disabled if the player is either
				// jumping (including when a jump plateaus while the player is inside the platform and
				// begins to fall), or the Y-correction would be more than 5 pixels upwards. This serves a
				// dual purpose: it gives a buffer when falling onto a sloped platform at an angle:
				// speculative contacts is not applied, so if we are falling, and penetrate by 5 pixels or less,
				// correct. Second, if we have landed on another platform but are still standing completely
				// inside a pass-through platform (because it is large or intersects the other platform), the
				// bottom of the player will still be inside it, so we don't want to snap him up to the surface
				// unless the correction is less than 5 pixels.

				// Note that collision detection on the top side is never disabled for the platform we just jumped from,
				// if jumping and the platform has a solid top side, because if it is accelerating fast towards the player
				// we may fall through it, ie. the bullet-through paper problem
				// Exploration switches. With every fix on, these reduce to the Part 11 code:
				//   if (contactYbottom && (contactYtop || (contactXleft && preresMoveX >= 0) || (contactXright && preresMoveX <= 0) || preresMoveY < 0) && ((jumping && previousPlatform != *it) || intY > 5) && ...)
				//
				// steepPassThrough off -> side contacts count whichever way the player moves (Part 8):
				//   (contactYtop || contactXleft || contactXright || preresMoveY < 0)
				// (These must read the contact flags at the point of use: each 'if' below can
				// clear a flag that the following ones test, exactly as in the original.)
				const bool steep = options.steepPassThrough;
				auto sideL = [&] { return steep ? (contactXleft && preresMoveX >= 0) : contactXleft; };
				auto sideR = [&] { return steep ? (contactXright && preresMoveX <= 0) : contactXright; };
				auto vertT = [&] { return steep ? (contactYtop && preresMoveY >= 0) : contactYtop; };
				auto vertB = [&] { return steep ? (contactYbottom && preresMoveY <= 0) : contactYbottom; };

				// thickPassThrough off -> no 5px buffer and no jumping condition (Part 8)
				// jumpRelativeToPlatform off -> (jumping || intY > 5): the platform we jumped from
				//                                can be fallen through while it overtakes us
				const bool jumpingCondition = options.jumpRelativeToPlatform ? (jumping && previousPlatform != *it) : jumping;
				const bool thickCondition = options.thickPassThrough ? (jumpingCondition || intY > 5) : true;

				if (contactYbottom && (contactYtop || sideL() || sideR() || preresMoveY < 0) && thickCondition && !S(*it).allowFromAbove && !standingPlatform)
					contactYbottom = false;

				// Same as above but in reverse for pass-through floors
				if (contactYtop && (contactYbottom || sideL() || sideR() || preresMoveY > 0) && !S(*it).allowFromBelow && !standingPlatform)
					contactYtop = false;

				// The same for one-way left and right 'doors'
				if (contactXleft && (contactXright || vertT() || vertB() || preresMoveX > 0) && !S(*it).allowFromRight && !standingPlatform)
					contactXleft = false;

				if (contactXright && (contactXleft || vertT() || vertB() || preresMoveX < 0) && !S(*it).allowFromLeft && !standingPlatform)
					contactXright = false;
			}

			// Finally, cancel out any detected collisions from directions allowed for pass-through
			// If we don't do this, unwanted corrections may be applied to the movement vector
			// causing the pass-through platforms not to work
			contactYtop &= !S(*it).allowFromBelow;
			contactYbottom &= !S(*it).allowFromAbove;
			contactXleft &= !S(*it).allowFromRight;
			contactXright &= !S(*it).allowFromLeft;

			// If we have just hit the surface of a platform from falling and
			// collisions are enabled for the object, reset the jumping flag
			// to allow a new jump.
			// (works also for pass-through platforms due to the manipulation of contactYbottom in the above code)
			if (contactYbottom && !previousFramePlatform && !S(*it).allowInside && !S(*it).allowFromAbove)
				jumping = false;

			// If we have just hit *any* surface of a platform from anywhere
			// else and collisions are disabled for the object,
			// reset the jumping flag to allow a new jump. Once we touch such
			// an object we are considered to be 'inside' it, causing the jump
			// to end (eg. ladders)

			// The check to make sure the platform we have just hit is not the
			// last one we are standing on is important. If we jumped away from
			// a platform with disabled collision detection, we don't want to
			// be 'caught' in it before the jump has brought us far enough away
			// from it to no longer be touching the player
			if ((contactYtop || contactYbottom || contactXleft || contactXright) && previousFramePlatform != (*it) && S(*it).allowInside)
				jumping = false;

			// The player can't continue jumping if we hit the side of something, must fall instead
			// Without this, a player hiting a wall during a jump will continue trying to travel
			// upwards. You may or may not want this behaviour.
			if ((contactXleft || contactXright) && contactYtop && speedY < 0 && !S(*it).allowInside && !S(*it).allowFromBelow)
				speedY = nextMoveY = 0;

			// If we are in contact with a platform's top edge, note which one
			// Note for pass-through platforms, contactYbottom will be false until
			// the platform has been passed all the way through and landed on,
			// so no false positive pass-through platform will be set here
			if (contactYbottom && !contactYtop && !contactXleft && !contactXright)
			{
				standing = *it;
				standingB = true;
				standingL = standingR = standingT = false;
			}

			if (S(*it).allowInside)
			{
				// If collisions are disabled for the object but we are touching it,
				// we consider ourselves to be standing on it (eg. ladders)
				if (contactXleft || contactXright || contactYtop || contactYbottom)
				{
					standing = *it;
					standingT = contactYtop;
					standingB = contactYbottom;
					standingL = contactXleft;
					standingR = contactXright;
				}

				// If we have just touched down on the surface of a platform where fall-through
				// is not allowed, allow the player's Y position to be corrected.
				// (Exploration: ladderSideEntry off drops the !contactYtop test, as before Part 11)
				if (previousFramePlatform != (*it) && contactYbottom && (!contactYtop || !options.ladderSideEntry) && !S(*it).allowFallThrough)
				{
				}

				// In all other cases, ie. when standing on/in the same platform as the last frame,
				// or fall-through is allowed, do not apply penetration correction
				else
					contactXleft = contactXright = contactYtop = contactYbottom = false;
			}

			// Update stats if there was a collision
			if (contactXleft || contactXright || contactYtop || contactYbottom)
			{
				CollisionStats[iteration].contacts++;
			}
			nextMoveCandidate[iteration].push_back(std::pair<float, float>(nextMoveX, nextMoveY));

			// Exploration: keep the record of this object's intersection with the final move
			if (captureDebug && debugContact.platformIndex >= 0)
			{
				debugContact.moveOutX = nextMoveX;
				debugContact.moveOutY = nextMoveY;
				debug.contacts.push_back(debugContact);
			}
		} // End of object hit-testing

		// If a contact has been detected, apply the re-calculated movement vector
		// and disable any further movement this frame (in either X or Y as appropriate)
		if (contactYbottom || contactYtop)
		{
			playerY += nextMoveY;
			nextMoveYextras = 0;
			speedY = 0;
		}

		if (contactXleft || contactXright)
		{
			playerX += nextMoveX;
			nextMoveXextras = 0;
			speedX = 0;
		}

	} // End of iterations

	// Check if the player is dead from being crushed by/on a moving object
	// The idea of the additions instead of using flags is that you can end up
	// in both the top and bottom (for example) of a platform if it is
	// accelerating very fast in the direction of the player
	// (cpTop + cpBottom = 2), but it will be corrected on the 2nd
	// contact solver iteration. If you are wedged between platforms with
	// nowhere to go, the contact solver will keep trying to re-solve the
	// contact and fail (cpTop + cpBottom > 2), indicating a crush.
	//
	// Exploration: options.crushTest chooses between these counts and the article's flags
	// ((cPleft && cPright) || (cPtop && cPbottom)), and crushOnlyByMoving off drops the
	// cPmoving condition (as before Part 11, so static platforms can kill you).
	const bool crushContacts = (options.crushTest == CollisionOptions::CrushTest::Counts)
		? (cPleft + cPright > 2 || cPtop + cPbottom > 2)
		: ((cPleft && cPright) || (cPtop && cPbottom));

	if (crushContacts && (cPmoving || !options.crushOnlyByMoving))
		dead = true;

	if (captureDebug)
	{
		debug.crushed = dead;
		debug.wedged = ((cPtop && cPbottom) || (cPleft && cPright));
	}

	// If we have walked to a place where we are wedged between two platforms
	// (for example two platforms which slope and intersect each other, with
	// the player walking in between), ignore any corrections and don't let the
	// player move in any direction at all, because there is no correct position
	// beyond where the player is currently standing

	// Why not check one axis at a time? If the player walks between two
	// intersecting slopes (horizontally), therefore touching the top and the
	// bottom of the player, he/she should not be allowed to continue walking in X,
	// as well as not being pinged backwards and forwards in Y due to failed
	// penetration resolution.
	// (Exploration: wedgeRestorePosition off keeps the solver's correction, as before Part 11)
	if (((cPtop && cPbottom) || (cPleft && cPright)) && options.wedgeRestorePosition)
	{
		playerX = originalPlayerX;
		playerY = originalPlayerY;
	}

	// Update the player's position including any movement due to standing on a moving platform,
	// but only if the movement due to a platform will not cause a collision.
	// IMPORTANT! This must be done after the contact solver
	playerX += LinearMovement(speedX) + (!contactXleft && !contactXright ? nextMoveXextras : 0);
	playerY += LinearMovement(speedY) + (!contactYtop && !contactYbottom ? nextMoveYextras : 0);

	// Update which platform we are standing on
	standingPlatform = standing;

	if (standingPlatform)
		previousPlatform = standingPlatform;

	// The physics applied to the player depend on the type of surface we are standing on
	if (standingPlatform)
	{
		accXf = S(standingPlatform).accXf;
		accXb = S(standingPlatform).accXb;
		decX = S(standingPlatform).decX;
		accY = S(standingPlatform).accY;
		decY = S(standingPlatform).decY;
		maxSpeedX = S(standingPlatform).maxSpeedX;
		maxSpeedY = S(standingPlatform).maxSpeedY;
	}

	// We are in flight. Use standard gravity.
	// Including the Y-deceleration is also important here because transitioning from a platform
	// such as a ladder with no Y-deceleration to flight will cause gravity to malfunction
	// if the Y-deceleration is not reset.
	else
	{
		/* These two lines prevent a player moving slightly on eg. ice, then jumping
		and accelerating really fast in X to cheat. They also prevent too much in-flight
		time when moving down a high-acceleration slope (eg. ice) which can prevent the
		player from jumping since jumping is disallowed when in flight */
		// (Exploration: flightAcceleration off keeps the last surface's X acceleration in flight)
		if (options.flightAcceleration)
		{
			accXf = S(SurfaceType::Normal).accXf;
			accXb = S(SurfaceType::Normal).accXb;
		}

		accY = S(SurfaceType::Normal).accY;
		decY = S(SurfaceType::Normal).decY;
	}

	// If we are jumping from a platform with no collision detection (eg. ladder),
	// use normal physics rather than the physics of the platform. If we don't do this
	// for ladders, there will be no gravity until we are no longer touching the ladder.
	if (jumping && jumpPlatform)
		if (S(jumpPlatform).allowInside)
		{
			accXf = S(SurfaceType::Normal).accXf;
			accXb = S(SurfaceType::Normal).accXb;
			decX = S(SurfaceType::Normal).decX;
			accY = S(SurfaceType::Normal).accY;
			decY = S(SurfaceType::Normal).decY;
			maxSpeedX = S(SurfaceType::Normal).maxSpeedX;
			maxSpeedY = S(SurfaceType::Normal).maxSpeedY;
		}

	// Store current movement vector
	// We will use this to determine how to animate the player
	float prevSpeedX = speedX, prevSpeedY = speedY;

	// Process player keyboard input
	bool moveRequestX = false, moveRequestY = false;

	{
		// Move (accelerate) leftwards
		if (input.left)
		{
			// How much acceleration to apply depends on whether we are trying to move
			// in the same direction as now, or the opposite way
			if (speedX <= 0)
				speedX -= LinearMovement(accXf);
			else
				speedX -= LinearMovement(accXb);

			moveRequestX = true;
		}

		// Move (accelerate) rightwards
		if (input.right)
		{
			// How much acceleration to apply depends on whether we are trying to move
			// in the same direction as now, or the opposite way
			if (speedX >= 0)
				speedX += LinearMovement(accXf);
			else
				speedX += LinearMovement(accXb);

			moveRequestX = true;
		}

		// Walk up and down platforms which allow it (eg. ladders)
		if (input.up)
		{
			// The standing* flags are important here. We don't want to allow upwards movement on a
			// platform which we are standing on the upper edge of (eg. ladder). Therefore the contact
			// the bottom of the player is making with the platform is ignored, but some other part of
			// the player must be touching the platform. When standing at the top of the platform,
			// this will not be the case and upwards movement will be prevented.
			if (standingPlatform)
			{
				if (S(standingPlatform).speedUp != 0.f && (standingL || standingR || standingT))
					speedY = -LinearMovement(S(standingPlatform).speedUp);

				moveRequestY = true;
			}
		}

		if (input.down)
		{
			// Moving downards does not have the same complications as moving upwards, since when the
			// player moves beyond the bottom edge they will simply start to fall.
			if (standingPlatform)
			{
				if (S(standingPlatform).speedDown != 0.f)
					speedY = LinearMovement(S(standingPlatform).speedDown);

				moveRequestY = true;
			}
		}

		// Jump if not already jumping and the jump key was released earlier
		if (input.jump && !jumping && !jumpKeyDown)
		{
			// We are allowed to jump under three conditions:
			// 1. We are not already jumping (prevents re-jumping in mid-air)
			// and either:
			// 2a. We are standing on the top of a platform's surface
			// or:
			// 2b. We are standing inside a platform with collision detection disabled (eg. ladder)
			// and attempting to jump left or right. Jumping straight upwards while in a vertical
			// platform is prevented. Note this condition can only be true for platforms without
			// collision detection, since if we are standing in both the top and bottom of a normal
			// platform, we have been crushed and are dead
			if ((standingB && !standingT)
				|| (standingB && standingT && speedX != 0))
			{
				jumping = true;
				jumpKeyDown = true;
				jumpPlatform = standingPlatform;

				speedY = -jumpStartSpeedY;

				// Include the speed of a moving platform we just jumped from to keep our
				// jump movement relative to the speed of the platform
				// (Exploration: jumpRelativeToPlatform off ignores the platform's speed)
				if (originalNextMoveYextras < 0 && options.jumpRelativeToPlatform)
					speedY += originalNextMoveYextras * mScale * mScale;

				// Start jumping animation from the first frame
				playerJumpAnim.Reset();
			}
		}

		// Jump key released
		if (!input.jump)
			jumpKeyDown = false;
	}

	// Limit the sideways acceleration of the player
	if (speedX > maxSpeedX) speedX = maxSpeedX;
	if (speedX < -maxSpeedX) speedX = -maxSpeedX;

	// Limit the force of gravity (terminal velocity)
	if (speedY > maxSpeedY) speedY = maxSpeedY;
	if (speedY < -maxSpeedY) speedY = -maxSpeedY;

	// Apply the force of gravity
	speedY += LinearMovement(accY);

	// Decelerate the player's sideways movement if left or right wasn't pressed
	if (!moveRequestX)
	{
		if (speedX < 0) speedX += LinearMovement(decX);
		if (speedX > 0) speedX -= LinearMovement(decX);

		// Deceleration may produce a speed that is greater than zero but
		// smaller than the smallest unit of deceleration. These lines ensure
		// that the player does not keep travelling at slow speed forever after
		// decelerating.
		if (speedX > 0 && speedX < LinearMovement(decX)) speedX = 0;
		if (speedX < 0 && speedX > LinearMovement(-decX)) speedX = 0;
	}

	// Decelerate the player's vertical movement if up or down wasn't pressed
	// AND we are not jumping
	// Applying vertical deceleration while jumping distorts the effect of gravity
	if (!moveRequestY && !jumping)
	{
		if (speedY < 0) speedY += LinearMovement(decY);
		if (speedY > 0) speedY -= LinearMovement(decY);

		// Deceleration may produce a speed that is greater than zero but
		// smaller than the smallest unit of deceleration. These lines ensure
		// that the player does not keep travelling at slow speed forever after
		// decelerating.
		if (speedY > 0 && speedY < LinearMovement(decY)) speedY = 0;
		if (speedY < 0 && speedY > LinearMovement(-decY)) speedY = 0;
	}

	// Player movement animations

	// If we just started moving in X, start the X animation at the first frame
	if (speedX != 0 && prevSpeedX == 0)
		playerXanim.Reset();

	// If we just stopped moving in X, clamp the X animation to the first frame
	if (speedX == 0)
		playerXanim.Reset(true);

	// Which way the player is facing (used when still)
	if (speedX != 0)
		playerXfacing = (speedX > 0 ? 1 : -1);

	// Optional code (from DrawScene() in the original, moved here because it changes state)
	// This sets the speed of the player's walking animation according to how fast he/she is moving.
	// The faster the player's movement, the smaller the repeat interval of the animation.
	// To avoid weird animation effects when decelerating, we first get the current animation position
	// and then set it to the same after changing the interval, since deceleration increases the
	// interval and therefore puts us earlier in the animation.
	// (Skipped when standing still: the original divided by zero there.)
	if (speedX != 0)
	{
		double animPos = playerXanim.GetAnimPos();
		playerXanim.SetInterval(static_cast<int>(150000 / std::fabs(speedX)));
		playerXanim.SetPos(animPos);
	}

	// Player ladder animation

	// If we just arrived on a ladder, reset the ladder animation to the first frame
	if (standingPlatform)
		if (standingPlatform->surface == SurfaceType::Ladder)
		{
			if (!previousFramePlatform)
				playerLadderAnim.Reset(true);
			else if (previousFramePlatform->surface != SurfaceType::Ladder)
				playerLadderAnim.Reset(true);
		}

	// If we're on a ladder but just stopped moving in Y, pause the animation
	if (standingPlatform)
		if (standingPlatform->surface == SurfaceType::Ladder)
			if (speedY == 0 && prevSpeedY != 0)
				playerLadderAnim.Pause();

	// If we're on a ladder and just start moving in Y, unpause the animation
	if (standingPlatform)
		if (standingPlatform->surface == SurfaceType::Ladder)
			if (speedY != 0 && prevSpeedY == 0)
				playerLadderAnim.Pause(false);

	// If the player is dead, re-spawn
	if (dead)
	{
		deaths++;
		spawnPlayer();
	}
}

// Spawn the player
void PlatformerSim::spawnPlayer()
{
	// Set starting position
	playerX = playerStartX;
	playerY = playerStartY;

	// No starting movement
	speedX = 0.f;
	speedY = 0.f;

	// Set defaults before we are standing on any platform
	accXf = S(SurfaceType::Normal).accXf;
	accXb = S(SurfaceType::Normal).accXb;
	decX = S(SurfaceType::Normal).decX;
	accY = S(SurfaceType::Normal).accY;
	decY = S(SurfaceType::Normal).decY;
	maxSpeedX = S(SurfaceType::Normal).maxSpeedX;
	maxSpeedY = S(SurfaceType::Normal).maxSpeedY;

	// This will be set during the first frame following spawning
	standingPlatform = nullptr;
	standingL = standingR = standingT = standingB = false;

	// No previous platform
	previousPlatform = nullptr;

	// We are not dead
	dead = false;

	// We are not jumping
	jumping = false;
	jumpPlatform = nullptr;

	// Facing right to start with
	playerXfacing = 1;
}
