//#define _ENABLE_MUSIC

#include <Simple2DLib.h>

#ifdef _ENABLE_MUSIC
#include <SimpleFMOD.h>
using namespace SFMOD;
#endif 

#include "../LevelEditor/SharedPlatformCode.h"

using namespace S2D;

// Properties of each platform type
struct Surface {

	// Creation function
	Surface() {}
	Surface(Simple2D *r,
			float accXf, float accXb, float decX, float accY, float decY,
			float speedUp, float speedDown, float maxSpeedX, float maxSpeedY,
			bool allowInside, bool allowFallThrough,
			bool allowFromLeft, bool allowFromRight, bool allowFromAbove, bool allowFromBelow,
			PCWSTR tileImage, D2D1_EXTEND_MODE xTile, D2D1_EXTEND_MODE yTile)

			: accXf(accXf), accXb(accXb), decX(decX), accY(accY), decY(decY),
			speedUp(speedUp), speedDown(speedDown), maxSpeedX(maxSpeedX), maxSpeedY(maxSpeedY),
			allowInside(allowInside), allowFallThrough(allowFallThrough),
			allowFromLeft(allowFromLeft), allowFromRight(allowFromRight), allowFromAbove(allowFromAbove), allowFromBelow(allowFromBelow)
	{
		tile = r->MakeBrush(r->MakeImage(tileImage), Custom, xTile, yTile);
	}

	// The image to use as a tile
	ImageBrush tile;

	// X-acceleration when accelerating in the current direction of movement
	float accXf;

	// X-acceleration when accelerating away from the current direction of movement (turning around)
	float accXb;

	// X-deceleration to be applied when player does not attempt to move left or right
	float decX;

	// Y-acceleration to be applied on platforms allowing up/down movement (eg. ladders)
	// and player does not attempt to move up or down, or jump
	float decY;

	// Y-acceleration to be applied due to the force of gravity
	float accY;

	// The absolute Y movement speed of the player on platforms allowing up/down movement (eg. ladders)
	// when the player tries to move up or down
	float speedUp;
	float speedDown;

	// The maximum allowed X and Y movement speeds
	float maxSpeedX;
	float maxSpeedY;

	// For ladders and other objects you should be able to walk through,
	// this flag disables collision resolution and allows the player to move
	// around inside the object
	bool allowInside;

	// For platforms with allowInside set, this flag specifies whether
	// you can enter the object by falling through the top surface
	// (subject to its surface's physics rules)
	// or whether the player should come to rest when landing on it
	// (and may then move downards through it)
	bool allowFallThrough;

	// These flags disable collision detection when the player is moving
	// in a specific direction; note this is not the same as disabling
	// collision detection for a specific side of the object.
	// This can be used to create platforms you can jump through but are
	// solid to walk on, or one-way walls or barriers that you can walk
	// or fall through but not go back the other way again.
	// NOTE: Enabling one or more of these means the player can be inside
	// the object, and must still be allowed to go in the opposite direction
	// until he/she has passed through it completely.
	bool allowFromLeft;
	bool allowFromRight;
	bool allowFromAbove;
	bool allowFromBelow;
};

// An individual platform or surface
class Platform
{
public:
	// Creation function
	Platform(GeometryDefinition &def);

	// The surface type
	SurfaceType surface;

	// The geometry (shape) of the surface
	Geometry geom;

	// The bounding box of the surface
	D2D1_RECT_F bounds;
	
	// Specifies whether the platform is moving and needs a per-frame update
	bool moving;

	// The initial X and Y position of a moving platform
	int defaultX;
	int defaultY;

	// The bounding box of the platform on the previous frame
	// (used to calculate movement distance to adjust the player's position when standing on the platform)
	D2D1_RECT_F previousBounds;

	// The X and Y movement functions
	Animation x;
	Animation y;

	// Update the position of a platform if it is moving
	void Update();
};

// Main game class
class MyProgram : public Simple2D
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
	Image player;

	// Player movement animation functions and flags
	Animation playerXanim;
	Animation playerJumpAnim;
	Animation playerLadderAnim;
	int playerXfacing;

	// The background and 'mediumground' images
	Image background;
	Image mediumground;

	// Collision points to test on the player sprite
	D2D1_POINT_2F collisionPoint[8];

	// Geometric version of player
	Geometry playerGeom;
	
	// All the landscape objects (platforms and walls)
	vector<Platform> worldGeometry;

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
	vector<std::pair<float, float> > nextMoveCandidate[iterations];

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

	// Shared platform code
	static SharedTools Tools;
};
