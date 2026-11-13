// GameClock.h - simulation time for the game.
//
// The original game (Simple2D) moved everything by the real time since the last
// frame: LinearMovement(pixelsPerSecond) = lastFrameSeconds * pixelsPerSecond, and
// animations read GetTickCount(). That makes every run slightly different.
//
// Here the simulation advances in fixed steps instead:
//   - GameClock holds the simulation time; it only moves when Step() is called
//   - LinearMovement() uses the fixed step length, so a level plays out identically
//     every time (useful when studying collision edge cases)
//   - Animations read GameClock::NowMs() instead of the wall clock, so pausing or
//     single-stepping the simulation also pauses/steps moving platforms
//   - FixedStepper turns real elapsed time into a number of steps to run, with an
//     optional time scale for slow motion

#pragma once

#include <cstdint>

class GameClock
{
public:
	// Simulation steps per simulated second
	static constexpr int StepsPerSecond = 60;
	static constexpr double StepSeconds = 1.0 / StepsPerSecond;
	static constexpr double StepMs = 1000.0 / StepsPerSecond;

	// Current simulation time in milliseconds
	static double NowMs() { return nowMs; }

	// Number of steps taken since the last Reset()
	static int64_t StepCount() { return steps; }

	// Advance the simulation by one fixed step
	// (computed from the step count so whole multiples of 50ms are exact)
	static void Step() { steps++; nowMs = static_cast<double>(steps) * 1000.0 / StepsPerSecond; }

	// Restart simulation time (e.g. when a level is loaded)
	static void Reset() { steps = 0; nowMs = 0.0; }

	// Distance covered in one step at the given speed (Simple2D's LinearMovement)
	static float LinearMovement(float pixelsPerSecond) { return static_cast<float>(pixelsPerSecond * StepSeconds); }

private:
	static inline double nowMs = 0.0;
	static inline int64_t steps = 0;
};

// Converts real (wall clock) time into fixed simulation steps
class FixedStepper
{
public:
	// Never run more than this many steps per frame (avoids a "spiral of death"
	// after a long stall such as dragging the window)
	static constexpr int MaxStepsPerFrame = 8;

	// Add real elapsed time; returns how many simulation steps to run now
	int Advance(double realSeconds)
	{
		if (realSeconds < 0.0) realSeconds = 0.0;
		accumulator += realSeconds * timeScale;

		int n = static_cast<int>(accumulator / GameClock::StepSeconds);
		accumulator -= n * GameClock::StepSeconds;

		if (n > MaxStepsPerFrame)
		{
			n = MaxStepsPerFrame;
			accumulator = 0.0;
		}
		return n;
	}

	// 1 = real time, 0.25 = quarter speed, 0 = frozen
	void SetTimeScale(double scale) { timeScale = scale < 0.0 ? 0.0 : scale; }
	double TimeScale() const { return timeScale; }

	void Reset() { accumulator = 0.0; }

private:
	double accumulator = 0.0;
	double timeScale = 1.0;
};
