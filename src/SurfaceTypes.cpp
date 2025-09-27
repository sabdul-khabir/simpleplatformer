#include "SimplePlatformer.h"

void MyProgram::CreateSurfaceDefinitions()
{
	float mScale = 60.f;

	surfaces[Normal] = Surface(this,
		12.f * mScale, 12.f * mScale, 15.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 5.0f * mScale, 10.0f * mScale,
		false, false,
		false, false, false, false,
		L"tile.png", D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_CLAMP);

	surfaces[Frictionless] = Surface(this,
		24.f * mScale, 24.f * mScale, 0.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 12.0f * mScale, 30.0f * mScale,
		false, false,
		false, false, false, false,
		L"ice-tile.png", D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_CLAMP);

	surfaces[Sticky] = Surface(this,
		1.f * mScale, 15.f * mScale, 20.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 2.0f * mScale, 10.0f * mScale,
		false, false,
		false, false, false, false,
		L"glue-tile.png", D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_CLAMP);

	surfaces[Ladder] = Surface(this,
		12.f * mScale, 12.f * mScale, 60.f * mScale, 0.f * mScale, 1000.f * mScale,
		120.f * mScale, 120.f * mScale, 5.0f * mScale, 10.0f * mScale,
		true, false,
		false, false, false, false,
		L"ladder.png", D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_WRAP);

	surfaces[JumpThrough] = Surface(this,
		12.f * mScale, 12.f * mScale, 15.f * mScale, 30.f * mScale, 0.f * mScale,
		0.f, 0.f, 5.0f * mScale, 10.0f * mScale,
		false, false,
		true, true, false, true,
		L"thru-tile.png", D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_CLAMP);
}
