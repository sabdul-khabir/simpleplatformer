// SimpleLevelFile.h - level data types and the .ssf level file reader/writer.
//
// Shared by simpleplatformer (the game) and Simple2DPlatformLevelEditor.
// This header is dependency free (standard library only). An identical copy
// lives in both repositories - keep them in sync.
//
// Based on the GeometryDefinition / level format from Katy Coe's
// "2D Platform Games" series (www.djkaty.com).
//
// .ssf format: one "key:value" pair per line, read back in the order written.
// Each read checks the key name, so a missing, extra or re-ordered field is
// reported rather than silently shifting every following value.

#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Level data types
// ---------------------------------------------------------------------------

// Number of surface types
constexpr int SurfaceTypes = 5;

enum class SurfaceType : int
{
	None = -1,
	Normal = 0,
	Frictionless = 1,
	Sticky = 2,
	Ladder = 3,
	JumpThrough = 4
};

constexpr const char* surfaceTypeToString(const SurfaceType surfType)
{
	switch (surfType) {
	case SurfaceType::None:         return "None";
	case SurfaceType::Normal:       return "Normal";
	case SurfaceType::Frictionless: return "Frictionless";
	case SurfaceType::Sticky:       return "Sticky";
	case SurfaceType::Ladder:       return "Ladder";
	case SurfaceType::JumpThrough:  return "JumpThrough";
	default:                        return "???";
	}
}

// Geometry types
enum GeometryType { GT_Rectangle, GT_Freeform };

// Movement types
enum MovementType
{
	MT_Unknown = 0,
	MT_Linear = 1,
	MT_Cosine = 2,
	MT_Sine = 3
};

// A transformation point (relative to the untransformed shape)
enum GeometryTransformPoint
{
	PointCenter, PointTopLeft, PointTopRight, PointBottomLeft, PointBottomRight
};

// How a moving platform's animation behaves at the end of each interval
// (same values as Simple2D's Animation::CycleType)
enum class CycleType : int
{
	Repeat = 0,
	Clamp = 1,
	Reverse = 2
};

// Everything needed to build one landscape object (platform, wall, ladder...)
struct GeometryDefinition
{
	// Settings for rectangle geometry
	int width;
	int height;

	// Geometry type
	GeometryType shape;

	// Geometry transforms (angles in degrees)
	float scaleX;
	float scaleY;
	GeometryTransformPoint scalePoint;
	float skewAngleX;
	float skewAngleY;
	GeometryTransformPoint skewPoint;
	float rotAngle;
	GeometryTransformPoint rotPoint;

	// Geometry location
	int topLeftX;
	int topLeftY;

	// Surface type
	SurfaceType surface;

	// Moving geometry
	bool moving;

	// Movement function
	MovementType moveFuncX, moveFuncY;

	// Movement parameters
	int moveIntervalX, moveIntervalY;
	double moveBaseX, moveBaseY;
	double moveAmplitudeX, moveAmplitudeY;
	double moveCropLowerX, moveCropLowerY;
	double moveCropUpperX, moveCropUpperY;
	CycleType moveCycleTypeX, moveCycleTypeY;

	GeometryDefinition() { Reset(); }

	// Defaults match a newly created platform in the editor
	void Reset(void)
	{
		width = height = 0;
		shape = GT_Rectangle;
		scaleX = scaleY = 1.0f;
		scalePoint = PointTopLeft;
		skewAngleX = skewAngleY = 0.0f;
		skewPoint = PointTopLeft;
		rotAngle = 0.0f;
		rotPoint = PointTopLeft;
		topLeftX = topLeftY = 0;
		surface = SurfaceType::None;
		moving = false;
		moveFuncX = moveFuncY = MT_Linear;
		moveIntervalX = moveIntervalY = 1000;
		moveBaseX = moveBaseY = 0.0;
		moveAmplitudeX = moveAmplitudeY = 0.0;
		moveCropLowerX = moveCropLowerY = 0.0;
		moveCropUpperX = moveCropUpperY = 1.0;
		moveCycleTypeX = moveCycleTypeY = CycleType::Repeat;
	}
};

// ---------------------------------------------------------------------------
// Line based "key:value" reader/writer
// ---------------------------------------------------------------------------

class LevelFileIO
{
	std::vector<std::string> lines;
	size_t curline = 0;
	bool failed = false;
	std::string error;

	static std::string Trim(const std::string& s)
	{
		const char* ws = " \t\r\n";
		const size_t b = s.find_first_not_of(ws);
		if (b == std::string::npos) return std::string();
		const size_t e = s.find_last_not_of(ws);
		return s.substr(b, e - b + 1);
	}

	void Fail(const std::string& msg)
	{
		if (!failed)
		{
			failed = true;
			error = msg + " (line " + std::to_string(curline + 1) + ")";
		}
	}

	// Get the value after the first colon of the current line, checking the key name
	const char* GetValue(const char* name)
	{
		if (failed) return NULL;

		if (curline >= lines.size())
		{
			Fail(std::string("Unexpected end of file, expected '") + name + "'");
			return NULL;
		}

		const std::string& line = lines[curline];
		const size_t colon = line.find(':');
		if (colon == std::string::npos)
		{
			Fail(std::string("Missing ':' while reading '") + name + "'");
			return NULL;
		}

		if (line.compare(0, colon, name) != 0 || strlen(name) != colon)
		{
			Fail(std::string("Expected '") + name + "' but found '" + line.substr(0, colon) + "'");
			return NULL;
		}

		curline++;
		return line.c_str() + colon + 1;
	}

	void SetValue(const char* name, const std::string& value)
	{
		lines.push_back(std::string(name) + ":" + value);
	}

	static FILE* Open(const char* filename, const char* mode)
	{
#ifdef _MSC_VER
		FILE* fptr = NULL;
		if (fopen_s(&fptr, filename, mode) != 0) return NULL;
		return fptr;
#else
		return fopen(filename, mode);
#endif
	}

public:
	bool Failed(void) const { return failed; }
	const std::string& Error(void) const { return error; }

	//Fill the lines array then call this to write them to a file
	bool Write(const char* filename)
	{
		FILE* fptr = Open(filename, "wt");
		if (fptr == NULL) return false;

		bool ok = true;
		for (const std::string& line : lines)
		{
			if (fputs(line.c_str(), fptr) < 0 || fputc('\n', fptr) == EOF)
			{
				ok = false;
				break;
			}
		}

		if (fclose(fptr) != 0) ok = false;
		return ok;
	}

	//Read in lines that were written to a file
	bool Read(const char* filename)
	{
		FILE* fptr = Open(filename, "rt");
		if (fptr == NULL) return false;

		curline = 0;
		failed = false;
		error.clear();
		lines.clear();

		// Read the file line by line, allowing for lines longer than the buffer
		char line_buffer[1024];
		std::string current;
		while (fgets(line_buffer, sizeof(line_buffer), fptr) != NULL)
		{
			current += line_buffer;
			if (!current.empty() && current.back() == '\n')
			{
				current = Trim(current);
				if (!current.empty()) lines.push_back(current);
				current.clear();
			}
		}
		current = Trim(current);
		if (!current.empty()) lines.push_back(current);

		fclose(fptr);
		return true;
	}

	void Reset(void)
	{
		curline = 0;
		failed = false;
		error.clear();
	}

	int GetInt(const char* name)
	{
		const char* p = GetValue(name);
		if (p == NULL) return 0;
		return atoi(p);
	}

	void SetInt(const char* name, int i)
	{
		SetValue(name, std::to_string(i));
	}

	double GetDouble(const char* name)
	{
		const char* p = GetValue(name);
		if (p == NULL) return 0.0;
		return atof(p);
	}

	void SetDouble(const char* name, double d)
	{
		// Full round-trip precision (std::to_string only keeps 6 decimals)
		char buf[64];
		snprintf(buf, sizeof(buf), "%.17g", d);
		SetValue(name, buf);
	}

	float GetFloat(const char* name)
	{
		return (float)GetDouble(name);
	}

	void SetFloat(const char* name, float f)
	{
		char buf[64];
		snprintf(buf, sizeof(buf), "%.9g", f);
		SetValue(name, buf);
	}

	// Returns an empty string if the value could not be read
	std::string GetString(const char* name)
	{
		const char* p = GetValue(name);
		if (p == NULL) return std::string();
		return Trim(p);
	}

	void SetString(const char* name, const char* s)
	{
		SetValue(name, s ? s : "");
	}
};

// ---------------------------------------------------------------------------
// A complete level
// ---------------------------------------------------------------------------

class LevelFile
{
	static void LoadGeometryDefinition(GeometryDefinition& d, LevelFileIO& sr)
	{
		d.surface = (SurfaceType)sr.GetInt("surface");

		d.topLeftX = sr.GetInt("topLeftX");  d.topLeftY = sr.GetInt("topLeftY");
		d.width = sr.GetInt("width"); d.height = sr.GetInt("height");
		d.shape = (GeometryType)sr.GetInt("shape");
		d.scaleX = sr.GetFloat("scaleX");  d.scaleY = sr.GetFloat("scaleY");  d.scalePoint = (GeometryTransformPoint)sr.GetInt("scalePoint");
		d.skewAngleX = sr.GetFloat("skewAngleX"); d.skewAngleY = sr.GetFloat("skewAngleY"); d.skewPoint = (GeometryTransformPoint)sr.GetInt("skewPoint");
		d.rotAngle = sr.GetFloat("rotAngle"); d.rotPoint = (GeometryTransformPoint)sr.GetInt("rotPoint");

		d.moving = sr.GetInt("moving") != 0;

		d.moveFuncX = (MovementType)sr.GetInt("moveFuncX");  d.moveIntervalX = sr.GetInt("moveIntervalX");
		d.moveAmplitudeX = sr.GetDouble("moveAmplitudeX"); d.moveBaseX = sr.GetDouble("moveBaseX");
		d.moveCropLowerX = sr.GetDouble("moveCropLowerX");  d.moveCropUpperX = sr.GetDouble("moveCropUpperX");
		d.moveCycleTypeX = (CycleType)sr.GetInt("moveCycleTypeX");

		d.moveFuncY = (MovementType)sr.GetInt("moveFuncY"); d.moveIntervalY = sr.GetInt("moveIntervalY");
		d.moveAmplitudeY = sr.GetDouble("moveAmplitudeY"); d.moveBaseY = sr.GetDouble("moveBaseY");
		d.moveCropLowerY = sr.GetDouble("moveCropLowerY"); d.moveCropUpperY = sr.GetDouble("moveCropUpperY");
		d.moveCycleTypeY = (CycleType)sr.GetInt("moveCycleTypeY");
	}

	static void SaveGeometryDefinition(const GeometryDefinition& d, LevelFileIO& sr)
	{
		sr.SetInt("surface", (int)d.surface);

		sr.SetInt("topLeftX", d.topLeftX); sr.SetInt("topLeftY", d.topLeftY);
		sr.SetInt("width", d.width); sr.SetInt("height", d.height);
		sr.SetInt("shape", d.shape);
		sr.SetFloat("scaleX", d.scaleX); sr.SetFloat("scaleY", d.scaleY); sr.SetInt("scalePoint", d.scalePoint);
		sr.SetFloat("skewAngleX", d.skewAngleX); sr.SetFloat("skewAngleY", d.skewAngleY); sr.SetInt("skewPoint", d.skewPoint);
		sr.SetFloat("rotAngle", d.rotAngle); sr.SetInt("rotPoint", d.rotPoint);

		sr.SetInt("moving", d.moving ? 1 : 0);

		sr.SetInt("moveFuncX", d.moveFuncX); sr.SetInt("moveIntervalX", d.moveIntervalX);
		sr.SetDouble("moveAmplitudeX", d.moveAmplitudeX); sr.SetDouble("moveBaseX", d.moveBaseX);
		sr.SetDouble("moveCropLowerX", d.moveCropLowerX); sr.SetDouble("moveCropUpperX", d.moveCropUpperX);
		sr.SetInt("moveCycleTypeX", (int)d.moveCycleTypeX);

		sr.SetInt("moveFuncY", d.moveFuncY); sr.SetInt("moveIntervalY", d.moveIntervalY);
		sr.SetDouble("moveAmplitudeY", d.moveAmplitudeY); sr.SetDouble("moveBaseY", d.moveBaseY);
		sr.SetDouble("moveCropLowerY", d.moveCropLowerY); sr.SetDouble("moveCropUpperY", d.moveCropUpperY);
		sr.SetInt("moveCycleTypeY", (int)d.moveCycleTypeY);
	}

	// Range checks for one object; returns an empty string if it is valid
	static std::string Validate(const GeometryDefinition& d)
	{
		if ((int)d.surface < 0 || (int)d.surface >= SurfaceTypes) return "invalid surface type " + std::to_string((int)d.surface);
		if (d.shape != GT_Rectangle && d.shape != GT_Freeform) return "invalid shape " + std::to_string((int)d.shape);
		for (int p : { (int)d.scalePoint, (int)d.skewPoint, (int)d.rotPoint })
			if (p < PointCenter || p > PointBottomRight) return "invalid transform point " + std::to_string(p);
		for (int f : { (int)d.moveFuncX, (int)d.moveFuncY })
			if (f < MT_Unknown || f > MT_Sine) return "invalid movement function " + std::to_string(f);
		for (int c : { (int)d.moveCycleTypeX, (int)d.moveCycleTypeY })
			if (c < (int)CycleType::Repeat || c > (int)CycleType::Reverse) return "invalid cycle type " + std::to_string(c);
		return std::string();
	}

public:
	// Highest file format version this code can read/write
	static const int CurrentVersion = 0;

	// Sanity limit so a corrupt count can't trigger a huge allocation
	static const int MaxWorldObjects = 100000;

	int playerStartX = 0;
	int playerStartY = 0;
	int numWorldObjects = 0;
	std::vector<GeometryDefinition> defs;

	std::string backgroundFilename;
	std::string mediumgroundFilename;

	// Description of the last load/save failure
	std::string error;

	bool Save(const char* filename, int version = CurrentVersion)
	{
		LevelFileIO sr;

		numWorldObjects = static_cast<int>(defs.size());

		sr.SetInt("version", version);
		sr.SetInt("playerStartX", playerStartX);
		sr.SetInt("playerStartY", playerStartY);

		sr.SetInt("numWorldObjects", numWorldObjects);
		for (const GeometryDefinition& def : defs)
			SaveGeometryDefinition(def, sr);

		sr.SetString("backgroundFilename", backgroundFilename.c_str());
		sr.SetString("mediumgroundFilename", mediumgroundFilename.c_str());

		if (!sr.Write(filename))
		{
			error = std::string("Unable to write file: ") + filename;
			return false;
		}

		return true;
	}

	bool Load(const char* filename)
	{
		error.clear();

		LevelFileIO sr;
		if (!sr.Read(filename))
		{
			error = std::string("Unable to open file: ") + filename;
			return false;
		}

		sr.Reset();

		const int version = sr.GetInt("version");
		if (!sr.Failed() && (version < 0 || version > CurrentVersion))
		{
			error = "Unsupported level file version " + std::to_string(version);
			return false;
		}

		const int startX = sr.GetInt("playerStartX");
		const int startY = sr.GetInt("playerStartY");
		const int count = sr.GetInt("numWorldObjects");

		if (!sr.Failed() && (count < 0 || count > MaxWorldObjects))
		{
			error = "Invalid object count " + std::to_string(count);
			return false;
		}

		std::vector<GeometryDefinition> loaded;
		for (int i = 0; i < count && !sr.Failed(); i++)
		{
			GeometryDefinition def;
			LoadGeometryDefinition(def, sr);
			if (sr.Failed()) break;

			const std::string problem = Validate(def);
			if (!problem.empty())
			{
				error = "Object " + std::to_string(i) + ": " + problem;
				return false;
			}

			loaded.push_back(def);
		}

		const std::string bg = sr.GetString("backgroundFilename");
		const std::string mg = sr.GetString("mediumgroundFilename");

		if (sr.Failed())
		{
			error = sr.Error();
			return false;
		}

		// Only commit once the whole file has been read successfully
		playerStartX = startX;
		playerStartY = startY;
		numWorldObjects = count;
		defs.swap(loaded);
		backgroundFilename = bg;
		mediumgroundFilename = mg;

		return true;
	}
};
