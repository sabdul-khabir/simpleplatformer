#pragma once
#include <vector>
#include <string>
#include "GeometryDefinition.h"

class SimpleReader
{
   std::vector<std::string> lines;
   int curline;

   // Get value pass colon in a line
   const char* GetValue(void)
   {
      const char* ptr = strrchr(lines[curline].c_str(), ':');
      if (ptr == NULL) return NULL;
      return ptr + 1;
   }
public:
   bool Read(const char* filename)
   {
      FILE* fptr = NULL;
      errno_t err = fopen_s(&fptr, filename, "rt");
      if (err != 0)
      {
         return false;
      }

      curline = 0;
      lines.clear();

      char line_buffer[1024];
      // Read the file line by line using fgets()
      while (fgets(line_buffer, 1024, fptr) != NULL) {
         // Print the read line
        // printf("%s", line_buffer);
         lines.push_back(line_buffer);
      }

      fclose(fptr);
      fptr = NULL;

      return true;
   }

   void Reset(void)
   {
      curline = 0;
   }


   int GetInt(void)
   {
      const char* p = GetValue();
      if (p == NULL) return 0;

      return atoi(p);
   }

   double GetDouble(void)
   {
      const char* p = GetValue();
      if (p == NULL) return 0.0;

      return atof(p);
   }

   float GetFloat(void)
   {
      return (float)GetDouble();
   }

   const char* GetString(void)
   {
      return GetValue();
   }
};
class SimpleLevelDefinition
{
   static void LoadGeometryDefinition( GeometryDefinition& d, SimpleReader& sr)
   {
      d.surface = (SurfaceType)sr.GetInt();

      d.topLeftX = sr.GetInt();  d.topLeftY = sr.GetInt();
      d.width = sr.GetInt(); d.height = sr.GetInt();
      d.shape = (GeometryType)sr.GetInt();
      d.scaleX = sr.GetFloat();  d.scaleY = sr.GetFloat();  d.scalePoint = (GeometryTransformPoint)sr.GetInt();
      d.skewAngleX = sr.GetFloat(); d.skewAngleY = sr.GetFloat(); d.skewPoint = (GeometryTransformPoint)sr.GetInt();
      d.rotAngle = sr.GetFloat(); d.rotPoint = (GeometryTransformPoint)sr.GetInt();

      d.moving = (bool)sr.GetInt();

      d.moveFuncX = (MovementType)sr.GetInt();  d.moveIntervalX = sr.GetInt();
      d.moveAmplitudeX = sr.GetDouble(); d.moveBaseX = sr.GetDouble();
      d.moveCropLowerX = sr.GetDouble();  d.moveCropUpperX = sr.GetDouble();
      d.moveCycleTypeX = (Animation::CycleType)sr.GetInt();

      d.moveFuncY = (MovementType)sr.GetInt(); d.moveIntervalY = sr.GetInt();
      d.moveAmplitudeY = sr.GetDouble(); d.moveBaseY = sr.GetDouble();
      d.moveCropLowerY = sr.GetDouble(); d.moveCropUpperY = sr.GetDouble();
      d.moveCycleTypeY = (Animation::CycleType)sr.GetInt();
   }
public:
   int playerStartX;
   int playerStartY;
   int numWorldObjects;
   std::vector<GeometryDefinition> defs;

   char backgroundFilename[1024];
   char mediumgroundFilename[1024];

	bool Load(const char* filename)
	{
      SimpleReader sr;
      if (!sr.Read(filename))
      {
         return false;
      }

      int version = sr.GetInt();
      playerStartX = sr.GetInt();
      playerStartY = sr.GetInt();
      numWorldObjects = sr.GetInt();

      defs.clear();
      for (int i = 0; i < numWorldObjects; i++)
      {
         auto def = defs[i];
         LoadGeometryDefinition(def, sr);
         defs.push_back(def);
      }

      strcpy_s(backgroundFilename, 1000, sr.GetString());
      strcpy_s(mediumgroundFilename, 1000, sr.GetString());
	}
};
