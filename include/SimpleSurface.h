#pragma once
// Properties of each platform type
struct Surface {

	// Creation function
	Surface() {}
	Surface(Simple2D* r,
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