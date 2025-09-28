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

   // Create geometry from a geometry definition
// The shape type, pos/width/height and all transform parameters and surface type must be filled in
// Remaining members of GeometryDefinition are ignored
   Geometry SharedTools::CreateGeometry(GeometryDefinition& obj)
   {
      Geometry g;

      // Create geometry
      if (obj.shape == GT_Rectangle)
         g = renderer->MakeRectangleGeometry(obj.width, obj.height);

      // Transform geometry
      g.SetTransform(
         g.Scale(obj.scaleX, obj.scaleY, obj.scalePoint)
         * g.Skew(obj.skewAngleX, obj.skewAngleY, obj.skewPoint)
         * g.Rotate(obj.rotAngle, obj.rotPoint)
         * g.Move(obj.topLeftX, obj.topLeftY));

      // Make sure tiles render aligned to geometry shape
      g.SetAutoAdjustBrushTransform(true);

      return g;
   }
};

// Properties of each platform type
struct Surface {

   // The image to use as a tile
   //ImageBrush tile;
};


// An individual platform or surface
struct Platform {

   // The geometry (shape) of the surface
  // Geometry geom;

   // The geometry description of the surface
   // This is the stuff that's saved and encapsulates everything in Platform in numerical format
   GeometryDefinition def;
};