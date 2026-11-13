// Minimal test helpers shared by the CoreTests files
#pragma once

#include <cmath>
#include <cstdio>

extern int g_checks;
extern int g_failures;

#define CHECK(cond) \
	do { g_checks++; if (!(cond)) { g_failures++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

#define CHECK_NEAR(a, b, eps) \
	do { g_checks++; const double va_ = (a), vb_ = (b); if (std::fabs(va_ - vb_) > (eps)) { g_failures++; \
		std::printf("FAIL %s:%d: %s = %g, expected %s = %g\n", __FILE__, __LINE__, #a, va_, #b, vb_); } } while (0)

// Test suites (one per source file)
void RunGeometryTests(const char* levelsDir);
void RunAnimationTests();
void RunPlatformTests(const char* levelsDir);
void RunSimTests(const char* levelsDir);
