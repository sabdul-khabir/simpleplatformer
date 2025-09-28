#pragma
#include "GeometryDefinition.h"
#include <string>
#include <vector>
#include "SimpleGeometry.h"
#include <set>
#include "SimpleImage.h"

// Main game class
class MyProgram 
{
private:
	// API entry points
	bool SetupResources();
	void DrawScene();
	void UpdateObjects();

	// Surface type definitions
	void CreateSurfaceDefinitions();

	// Load a level
	void LoadLevel(std::string filename);

	// Default level name to load
	std::string levelFilename;

	// Platform type definitions
	Surface surfaces[5];

	// The sprite to use for the player
	SimpleImage player;

	// Player movement animation functions and flags
	Animation playerXanim;
	Animation playerJumpAnim;
	Animation playerLadderAnim;
	int playerXfacing;

	// The background and 'mediumground' images
	SimpleImage background;
	SimpleImage mediumground;

	// Collision points to test on the player sprite
	//D2D1_POINT_2F collisionPoint[8];

	// Geometric version of player
	SimpleGeometry playerGeom;
	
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
	Platform *standingPlatform;
	bool standingL, standingR, standingT, standingB;

	// The platform we were previously standing on (if we are currently on a platform,
	// this will be the same as standingPlatform)
	Platform *previousPlatform;

	// True if currently jumping (prevents the player jumping while in mid-air)
	bool jumping;

	// True if the jump key is currently held down (key must be released to allow a new jump)
	bool jumpKeyDown;

	// The platform we jumped from (if currently jumping). This is only needed for platforms
	// with no collision detection (eg. ladders) to allow its physics model to be ignored
	// while we are jumping while still inside them, otherwise you get strange effects.
	Platform *jumpPlatform;

	// Is the player dead?
	bool dead;

	// The maximum number of iterations for the contact solver to run per frame
	static const int iterations = 3;

	// A list of objects this frame for which the player is currently within the bounding boxes of
	// (these are the only objects that will be tested for collision)
	std::set<Platform *> boundObjects;

	// Re-spawn the player if he/she dies
	void spawnPlayer();

	// Statistics on the contact solver per frame (for information only)
	typedef struct {
		int boundConstraints;
		int penetrationCorrections;
		int specSteps;
		int specDiscards;
		int contacts;
	} CollisionData;
	
	CollisionData CollisionStats[iterations];

	// Movement vector candidates from the collision detection code (for information only)
	std::vector<std::pair<float, float> > nextMoveCandidate[iterations];

	// True if the bounding boxes should be rendered (for debugging)
	bool showBoundingBoxes;

	// Show statistics
	bool showStats;

#ifdef _ENABLE_MUSIC
	SimpleFMOD audioEngine;
	Song music;
#endif

public:
	// Game code entry point
	MyProgram();

};
