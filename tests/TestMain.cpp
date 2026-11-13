// CoreTests - unit tests for the parts of the game that don't need SDL.
//
// Usage: CoreTests [levels-directory]
//   The levels directory (default ../simplelevels, relative to VisualC/) is used for
//   checks over every object in every .ssf level.
//
// Exit code is the number of failed checks.

#include "TestFramework.h"

int g_checks = 0;
int g_failures = 0;

int main(int argc, char** argv)
{
	const char* levelsDir = argc > 1 ? argv[1] : "../simplelevels";

	RunGeometryTests(levelsDir);
	RunAnimationTests();
	RunPlatformTests(levelsDir);
	RunSimTests(levelsDir);

	std::printf("%d checks, %d failed\n", g_checks, g_failures);
	return g_failures;
}
