// Animation.h - port of Simple2D's Animation (TypedAnimation<double>).
//
// Used for moving platforms (driven by each GeometryDefinition's movement settings)
// and for the player's sprite animations. The maths is unchanged from Simple2D:
//
//   pos    = elapsed / interval (+ position held while paused), then
//            Repeat:  wrap to 0..1      Clamp: stop at 1      Reverse: 0..1..0..1
//   offset = func(Crop(pos)) * amplitude + base
//   Crop(pos) maps 0..1 onto cropLower..cropUpper (backwards if cropUpper < cropLower)
//
// The only difference is the time source: GameClock::NowMs() (simulation time)
// instead of GetTickCount(). Start-event callbacks and the millisecond-offset
// variants of the API were not used by the game and are left out.

#pragma once

#include "SimpleLevelFile.h"   // CycleType

// Animation path: takes a position 0..1, normally returns -1..1
typedef double (*AnimFunc)(double);

namespace Animations
{
	double WaitZero(double pos);
	double WaitOne(double pos);
	double Linear(double pos);
	double Sin(double pos);
	double Cos(double pos);

	// The function for a level file movement type (MT_Unknown -> WaitZero)
	AnimFunc ForMovementType(MovementType type);
}

class Animation
{
public:
	// Same values as the level file's moveCycleTypeX/Y
	using CycleType = ::CycleType;
	static constexpr CycleType Repeat = CycleType::Repeat;
	static constexpr CycleType Clamp = CycleType::Clamp;
	static constexpr CycleType Reverse = CycleType::Reverse;

	// A stopped animation that always returns 0
	Animation();

	Animation(AnimFunc func, int intervalMs, double amplitude = 1.0, double base = 0.0,
		CycleType cycleType = Repeat, bool startPaused = true);

	Animation(AnimFunc func, int intervalMs, double amplitude, double base,
		double cropLower, double cropUpper, CycleType cycleType = Repeat, bool startPaused = true);

	// Linear from start to end over intervalMs, repeating (starts paused, like Simple2D)
	static Animation FromTo(double start, double end, int intervalMs, bool startPaused = true);

	// Current value: func(Crop(pos + offset)) * amplitude + base
	double GetAnimOffset(double offset = 0.0) const;

	// Current position in the cycle, 0..1 (+ offset)
	double GetAnimPos(double offset = 0.0) const;

	// Map a 0..1 position onto the crop range
	double Crop(double pos) const;

	// Restart from the beginning of a cycle, optionally paused there
	void Reset(bool pause = false);

	// Pause (holding the current position) or resume
	void Pause(bool pause = true);
	bool IsPaused() const { return paused; }

	// True for a Clamp animation that has reached the end
	bool Done() const;

	// Jump to a position 0..1 (keeps running if not paused)
	void SetPos(double pos);

	void SetInterval(int ms) { intervalMs = ms; }
	void SetAmplitude(double amp) { amplitude = amp; }
	void SetBase(double b) { base = b; }
	void SetCycleType(CycleType ct) { cycleType = ct; }

	int Interval() const { return intervalMs; }

private:
	AnimFunc func;
	int intervalMs;
	double amplitude;
	double base;
	double cropLower, cropUpper;
	CycleType cycleType;
	bool paused;
	double startTimeMs;
	double posAtPauseTime;
};
