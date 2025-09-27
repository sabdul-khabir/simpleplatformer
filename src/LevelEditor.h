#ifndef __LEVEL_EDITOR_H_INCLUDED_
#define __LEVEL_EDITOR_H_INCLUDED_

#include <Simple2D.h>
#include "WindowsHelper.h"
#include "SharedPlatformCode.h"
#include <tchar.h>

using namespace S2D;

// Editor modes
typedef enum {
	EM_Unknown = 0,
	EM_Select = 1,
	EM_NewGeom = 2,
	EM_NewObject = 3
} EditMode;

// Selection modes
typedef enum {
	SM_Unknown = 0,
	SM_Move = 1,
	SM_Scale = 2,
	SM_Rotate = 3,
	SM_Skew = 4
} SelMode;

// Actions
typedef enum {
	AT_Unknown = 0,
	AT_New = 1,
	AT_Load = 2,
	AT_Save = 3
} ActionType;

// Edit options buttons
typedef enum {
	EO_Unknown = 0,
	EO_Grid = 1
} EditOptions;

// Creation and editing constraints for each platform type
struct SurfaceConstraints {

	// Surface name
	TCHAR name[100];

	// Minimum dimensions and expansion step size
	int stepX, stepY;

	// Maximum dimensions
	int maxX, maxY;

	// Default scale factor
	float scaleX, scaleY;

	// Allow rotation
	bool allowRotate;

	// Allow scale
	bool allowScale;

	// Allow skew
	bool allowSkew;

	// Allow the surface type to be changed to a different type
	bool allowChangeFrom;

	// Allow the surface type of another geometry to be changed to this type
	bool allowChangeTo;
};

// Properties of each platform type
struct Surface {

	// The image to use as a tile
	ImageBrush tile;
};


// An individual platform or surface
struct Platform {

	// The geometry (shape) of the surface
	Geometry geom;

	// The geometry description of the surface
	// This is the stuff that's saved and encapsulates everything in Platform in numerical format
	GeometryDefinition def;
};

// Main application class
class MyProgram : public Simple2D
{
	// API entry points
	bool SetupResources();
	void DrawScene();

	// Window events
	bool OnMouseButton(UINT message, int x, int y, WPARAM flags);
	bool OnMouseMove(int x, int y, WPARAM flags);
	bool OnKeyDown(int key, int rc, bool prev);
	bool OnWindowsMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

	// Shared code base
	SharedTools sharedTools;

	// Platform type definitions
	Surface surfaces[SurfaceTypes];

	// Platform type editing constraints
	SurfaceConstraints constraints[SurfaceTypes];

	// The sprite to use for the player
	Image player;

	// The background and 'mediumground' images
	Image background;
	Image mediumground;

	// All the landscape objects (platforms and walls)
	deque<Platform> worldObjects;

	// The player's starting position in the level (top-left co-ordinate of sprite)
	float playerStartX, playerStartY;

	// The backgrounds to use
	WCHAR backgroundFilename[1000];
	WCHAR mediumgroundFilename[1000];

	// The width and height of the player sprite
	int playerW, playerH;

	// How far the window is scrolled from the world origin
	int scrollX, scrollY;

	// The currently selected geometry
	Platform *selectedGeom;
	deque<Platform>::iterator selectedGeomIt;

	// Helper function to select/de-select geometry
	void SelectGeometry(deque<Platform>::iterator selectedGeomIt);

	// Set if the player is currently selected
	bool selectedPlayer;

	// Toolbars
	HWND hwndMainRebar;

	HWND hwndModeToolbar;
	HWND hwndEditOptions;
	HWND hwndActionsToolbar;
	HWND hwndEditMode;
	HWND hwndSelectGeom;

	// Properties windows
	HWND hwndGeomProperties;

	HWND hwndMovingCheckbox;
	HWND hwndFuncX, hwndFuncY;
	HWND hwndIntX, hwndIntY;
	HWND hwndAmpX, hwndAmpY;
	HWND hwndBaseX, hwndBaseY;
	HWND hwndCropLX, hwndCropLY;
	HWND hwndCropUX, hwndCropUY;
	HWND hwndCycleX, hwndCycleY;

	// Current editor mode
	EditMode editMode;

	// Current selection mode
	SelMode selMode;

	// Mouse position at start of drag operation
	int dragStartX, dragStartY;

	// Mouse position in previous frame of drag operation
	int dragPrevX, dragPrevY;

	// Currently panning with RMB
	bool panning;

	// X and Y grid square size
	int gridSizeX, gridSizeY;

	// Snap to grid enabled
	bool useGrid;

	// Calculate snap-to-grid co-ordinates
	D2D1_POINT_2L snapToGrid(int x, int y);

	// Edge distance of window client area at which to auto-scroll
	int edgeScrollW, edgeScrollH;

	// Amount to auto-scroll at window edge
	int edgeScrollX, edgeScrollY;

	// Geometry type to create next
	SurfaceType createGeomType;

	// Bounding box of geometry being created when creating rectangular geometry
	D2D1_RECT_L createBox;

	// Platform geometry currently being created
	Platform createPlatform;

	// Name of file being edited
	WCHAR editFilename[1000];

	// Load/save level
	void LoadDialog();
	void SaveDialog();
	void Load(std::string filename);
	void Save(std::string filename);

	// File changed since last save flag
	bool fileChanged;

	// Show filename/change status in window title
	void UpdateWindowTitle();

	// Windows helper functions
	WindowsHelper windows;

public:
	MyProgram();
};

#endif