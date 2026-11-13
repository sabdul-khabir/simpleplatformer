#include "Animation.h"
#include "GameClock.h"

#include <algorithm>
#include <cmath>

namespace
{
	constexpr double TwoPi = 2.0 * 3.14159265358979323846;
}

namespace Animations
{
	double WaitZero(double) { return 0.0; }
	double WaitOne(double) { return 1.0; }
	double Linear(double pos) { return pos; }
	double Sin(double pos) { return std::sin(TwoPi * pos); }
	double Cos(double pos) { return std::cos(TwoPi * pos); }

	AnimFunc ForMovementType(MovementType type)
	{
		switch (type)
		{
		case MT_Linear: return Linear;
		case MT_Cosine: return Cos;
		case MT_Sine:   return Sin;
		default:        return WaitZero;   // the original would have called an empty function
		}
	}
}

Animation::Animation()
	: Animation(Animations::WaitZero, 1000, 0.0, 0.0, 0.0, 1.0, Clamp, true)
{
}

Animation::Animation(AnimFunc f, int interval, double amp, double b, CycleType ct, bool startPaused)
	: Animation(f, interval, amp, b, 0.0, 1.0, ct, startPaused)
{
}

Animation::Animation(AnimFunc f, int interval, double amp, double b, double cL, double cU, CycleType ct, bool startPaused)
	: func(f ? f : Animations::WaitZero), intervalMs(interval), amplitude(amp), base(b),
	  cropLower(cL), cropUpper(cU), cycleType(ct), paused(startPaused), startTimeMs(0.0), posAtPauseTime(0.0)
{
	Reset(startPaused);
}

Animation Animation::FromTo(double start, double end, int interval, bool startPaused)
{
	return Animation(Animations::Linear, interval, end - start, start, Repeat, startPaused);
}

double Animation::Crop(double pos) const
{
	if (cropUpper >= cropLower)
		return (cropUpper - cropLower) * pos + cropLower;
	else
		return cropLower - (cropLower - cropUpper) * pos;
}

double Animation::GetAnimPos(double offset) const
{
	double pos;
	if (paused)
		pos = posAtPauseTime;
	else if (intervalMs > 0)
		pos = (GameClock::NowMs() - startTimeMs) / intervalMs + posAtPauseTime;
	else
		pos = posAtPauseTime;   // a zero interval would divide by zero in the original

	pos += offset;

	switch (cycleType)
	{
	case CycleType::Repeat:
		pos -= static_cast<int>(pos);
		break;

	case CycleType::Clamp:
		pos = std::min(pos, 1.0);
		break;

	case CycleType::Reverse:
	{
		const bool reverseSection = (static_cast<int>(pos) % 2 == 1);
		pos -= static_cast<int>(pos);
		if (reverseSection)
			pos = 1.0 - pos;
		break;
	}
	}

	return pos;
}

double Animation::GetAnimOffset(double offset) const
{
	return func(Crop(GetAnimPos(offset))) * amplitude + base;
}

void Animation::Reset(bool pause)
{
	startTimeMs = GameClock::NowMs();
	posAtPauseTime = 0.0;
	paused = pause;
}

void Animation::Pause(bool pause)
{
	if (pause && !paused)
		posAtPauseTime = GetAnimPos();
	else if (!pause && paused)
		startTimeMs = GameClock::NowMs();

	paused = pause;
}

bool Animation::Done() const
{
	return cycleType == CycleType::Clamp && GetAnimPos() == 1.0;
}

void Animation::SetPos(double pos)
{
	posAtPauseTime = pos;
	startTimeMs = GameClock::NowMs();
}
