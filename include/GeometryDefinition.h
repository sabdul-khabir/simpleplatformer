#pragma once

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

// A transformation point
enum GeometryTransformPoint 
{ 
   PointCenter, PointTopLeft, PointTopRight, PointBottomLeft, PointBottomRight 
};

class Animation {
public:enum CycleType { Repeat, Clamp, Reverse };
};

// This structure allows us to quickly define the layout of each landscape object
struct GeometryDefinition {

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
};