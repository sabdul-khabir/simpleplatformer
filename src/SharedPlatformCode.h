// Data structures that are shared between the game code and the level editor
// Written by Katy Coe
// (c) Katy Coe 2013
// No unauthorized copying or re-distribution
// www.djkaty.com

#ifndef __SHARED_PLATFORM_CODE_INCLUDED_
#define __SHARED_PLATFORM_CODE_INCLUDED_

#include <Simple2DLib.h>
#include <fstream>
#include <boost/archive/text_oarchive.hpp>
#include <boost/archive/text_iarchive.hpp>
#include <boost/serialization/string.hpp>

using namespace S2D;

// Surface types
const int SurfaceTypes = 5;

typedef enum {
	Normal = 0,
	Frictionless = 1,
	Sticky = 2,
	Ladder = 3,
	JumpThrough = 4
} SurfaceType;

// Geometry types
typedef enum { GT_Rectangle, GT_Freeform } GeometryType;

// Movement types
typedef enum {
	MT_Unknown = 0,
	MT_Linear = 1,
	MT_Cosine = 2,
	MT_Sine = 3
} MovementType;

// This structure allows us to quickly define the layout of each landscape object
typedef struct {
	
	// Settings for rectangle geometry
	int width;
	int height;

	// Geometry type
	GeometryType shape;

	// Geometry transforms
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
	Animation::CycleType moveCycleTypeX, moveCycleTypeY;

private:
	// Allow Boost::serialization access to private members
	friend class boost::serialization::access;

	// This template describes how to serialize and deserialize the geometry definition into/from a file
	template <typename Archive>
	void serialize(Archive &ar, const unsigned int version)
	{
		ar & surface;
		ar & topLeftX; ar & topLeftY; ar & width; ar & height; ar & shape;
		ar & scaleX; ar & scaleY; ar & scalePoint;
		ar & skewAngleX; ar & skewAngleY; ar & skewPoint;
		ar & rotAngle; ar & rotPoint;

		if (version == 0)
		{
			int junk;
			for (int i = 0; i < 100; i++)
			{
				ar & junk;
				ar & junk;
			}
		}

		ar & moving;
		ar & moveFuncX; ar & moveIntervalX; ar & moveAmplitudeX; ar & moveBaseX; ar & moveCropLowerX; ar & moveCropUpperX; ar & moveCycleTypeX;
		ar & moveFuncY; ar & moveIntervalY; ar & moveAmplitudeY; ar & moveBaseY; ar & moveCropLowerY; ar & moveCropUpperY; ar & moveCycleTypeY;
	}

} GeometryDefinition;

// Version 0: initial
// Version 1: free-form x/y array removed
BOOST_CLASS_VERSION(GeometryDefinition, 1)

// Prevents warnings from Boost when serializing enums (eg. GeometryTransformPoint)
BOOST_CLASS_TRACKING(GeometryDefinition, boost::serialization::track_never)

// Shared code
class SharedTools
{
	Simple2D *renderer;

public:
	SharedTools() : renderer(nullptr) {}
	SharedTools(Simple2D *r) : renderer(r) {}

	// Create Direct2D geometry from GeometryDefinition description
	Geometry CreateGeometry(GeometryDefinition &obj);
};

#endif