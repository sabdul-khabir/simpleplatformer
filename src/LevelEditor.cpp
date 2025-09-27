// Simple 2D platform game level editor
// Written by Katy Coe
// (c) Katy Coe 2013
// No unauthorized copying or re-distribution.
// www.djkaty.com

#include "LevelEditor.h"
#include "resource.h"

using namespace S2D;

// Initialize
MyProgram::MyProgram()
{
	// Initialize shared resources
	sharedTools = SharedTools(this);

	// Load graphics
	surfaces[Normal].tile       = MakeBrush(MakeImage(L"tile.png"), Custom, D2D1_EXTEND_MODE_WRAP);
	surfaces[Frictionless].tile = MakeBrush(MakeImage(L"ice-tile.png"), Custom, D2D1_EXTEND_MODE_WRAP);
	surfaces[Sticky].tile       = MakeBrush(MakeImage(L"glue-tile.png"), Custom, D2D1_EXTEND_MODE_WRAP);
	surfaces[Ladder].tile		= MakeBrush(MakeImage(L"ladder.png"), Custom, D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_WRAP);
	surfaces[JumpThrough].tile	= MakeBrush(MakeImage(L"thru-tile.png"), Custom, D2D1_EXTEND_MODE_WRAP);

	player = MakeImage(L"stickman.png");

	// Set default background filenames
	wcscpy_s(backgroundFilename, L"bg.png");
	wcscpy_s(mediumgroundFilename, L"mg.png");

	background = MakeImage(backgroundFilename);
	mediumground = MakeImage(mediumgroundFilename);

	// Set editing constraints
	for (int i = 0; i < SurfaceTypes; i++)
	{
		constraints[i].allowRotate = true;
		constraints[i].allowScale = true;
		constraints[i].allowSkew = true;
		constraints[i].maxX = 100000;
		constraints[i].maxY = 80;
		constraints[i].stepX = 80;
		constraints[i].stepY = 80;
		constraints[i].scaleX = 0.25f;
		constraints[i].scaleY = 0.25f;
		constraints[i].allowChangeFrom = constraints[i].allowChangeTo = true;
	}

	// Set surface names
	wcscpy_s(constraints[Normal].name, L"Normal");
	wcscpy_s(constraints[Frictionless].name, L"Frictionless");
	wcscpy_s(constraints[Sticky].name, L"Sticky");
	wcscpy_s(constraints[Ladder].name, L"Ladder");
	wcscpy_s(constraints[JumpThrough].name, L"Pass-through");

	// Set special constraints
	constraints[Ladder].allowRotate = false;
	constraints[Ladder].allowScale = false;
	constraints[Ladder].allowSkew = false;
	constraints[Ladder].maxX = 20;
	constraints[Ladder].maxY = 100000;
	constraints[Ladder].stepX = 20;
	constraints[Ladder].stepY = 20;
	constraints[Ladder].scaleX = 1.f;
	constraints[Ladder].scaleY = 1.f;
	constraints[Ladder].allowChangeFrom = constraints[Ladder].allowChangeTo = false;

	// Set default player position and width/height
	playerStartX = 0;
	playerStartY = 0;

	playerW = 20;
	playerH = 40;

	// No selected items
	selectedPlayer = false;
	selectedGeom = nullptr;
	worldObjects.clear();
	SelectGeometry(worldObjects.end());

	// Start at world origin
	scrollX = 0;
	scrollY = 0;

	// Start modes
	editMode = EM_NewGeom;
	selMode = SM_Move;

	// No drag in progress
	dragStartX = dragStartY = dragPrevX = dragPrevY = -1;

	// No pan in progress
	panning = false;

	// Grid size
	gridSizeX = 20;
	gridSizeY = 20;
	useGrid = false;

	// Auto-scroll settings
	edgeScrollW = 20;
	edgeScrollH = 15;
	edgeScrollX = 20;
	edgeScrollY = 20;

	// Create normal geometry next
	createGeomType = Normal;

	// Not currently creating geometry
	createBox.left = -1;

	// Not editing any particular file
	wcscpy_s(editFilename, L"untitled.splevel");

	// File not changed yet
	fileChanged = false;
}

// Create level editing interface for Windows
bool MyProgram::SetupResources()
{
	// Create empty rebar control
	hwndMainRebar = windows.CreateRebarControl(GetWindow());

	// Create actions toolbar
	int actionButtonIds[] = { AT_New, AT_Load, AT_Save };
	hwndActionsToolbar = windows.CreateToolbar(hwndMainRebar, 3, actionButtonIds, 0, -1, IDS_ActionsToolbar, IDB_ActionsToolbar, 24, 24);
	
	// Add toolbar band
	windows.AddRebarBand(hwndMainRebar, hwndActionsToolbar, 96);

	// Create mode toolbar
	int modeButtonIds[] = { EM_NewGeom, EM_NewObject, EM_Select };
	hwndModeToolbar = windows.CreateToolbar(hwndMainRebar, 3, modeButtonIds, BTNS_CHECKGROUP, EM_NewGeom, IDS_ModeToolbar, IDB_ModeToolbar, 24, 24);
	
	// Add toolbar band
	windows.AddRebarBand(hwndMainRebar, hwndModeToolbar, 96);

	// Create edit options toolbar
	int editOptionsButtonIds[] = { EO_Grid };
	hwndEditOptions = windows.CreateToolbar(hwndMainRebar, 1, editOptionsButtonIds, BTNS_CHECK, -1, IDS_EditOptionsToolbar, IDB_EditOptions, 24, 24);

	// Add toolbar band
	windows.AddRebarBand(hwndMainRebar, hwndEditOptions);

	// Create edit mode toolbar
	int editModeButtonIds[] = { SM_Move, SM_Scale, SM_Rotate, SM_Skew };
	hwndEditMode = windows.CreateToolbar(hwndMainRebar, 4, editModeButtonIds, BTNS_CHECKGROUP, SM_Move, IDS_EditModeToolbar, IDB_EditMode, 24, 24);

	// Add toolbar band
	windows.AddRebarBand(hwndMainRebar, hwndEditMode, 130);

	// Create geometry selection drop-down box
	DWORD dwBtnSize = SendMessage(hwndModeToolbar, TB_GETBUTTONSIZE, 0, 0);
	int height = HIWORD(dwBtnSize);

	TCHAR *GeomTypes[SurfaceTypes];
	for (int i = 0; i < SurfaceTypes; i++)
	{
		GeomTypes[i] = new TCHAR[20];
		wcscpy_s(GeomTypes[i], 20, constraints[i].name);
	}

	hwndSelectGeom = windows.CreateDropdownList(hwndMainRebar, SurfaceTypes, GeomTypes, 0);

	windows.AddRebarBand(hwndMainRebar, hwndSelectGeom, 150, 24);

	for (int i = 0; i < SurfaceTypes; i++)
		delete [] GeomTypes[i];

	// Display rebar
	ShowWindow(hwndMainRebar, SW_SHOWNORMAL);

	// Create geometry properties sub-window
	windows.CreateWindowClass(L"SimplePlatformerProperties", CS_NOCLOSE);

	hwndGeomProperties = CreateWindowEx(0, L"SimplePlatformerProperties", TEXT(""),
		WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
		ResolutionX - 140, 0, 140, ResolutionY, GetWindow(), nullptr, HINST_THISCOMPONENT, this);

	hwndMovingCheckbox = windows.CreateCheckBox(hwndGeomProperties, L"Enable movement", 5, 50, 130, 20);

	int mW = 60, mL = 5, mR = 75, mTop = 80;

	windows.CreateLabel(hwndGeomProperties, mL, mTop, mW, 20, L"Left/right");
	windows.CreateLabel(hwndGeomProperties, mR, mTop, mW, 20, L"Up/down");

	TCHAR *animfuncnames[] = { L"Linear", L"Cosine", L"Sine" };

	hwndFuncX = windows.CreateDropdownList(hwndGeomProperties, 3, animfuncnames, 0, mL, mTop + 20, mW, 24);
	hwndFuncY = windows.CreateDropdownList(hwndGeomProperties, 3, animfuncnames, 0, mR, mTop + 20, mW, 24);

	windows.CreateLabel(hwndGeomProperties, mL, mTop + 50, mW * 2, 20, L"Animation time (ms)");

	hwndIntX = windows.CreateTextBox(hwndGeomProperties, mL, mTop + 70, mW, 20);
	hwndIntY = windows.CreateTextBox(hwndGeomProperties, mR, mTop + 70, mW, 20);

	windows.CreateLabel(hwndGeomProperties, mL, mTop + 100, mW * 2, 20, L"Movement (pixels)");

	hwndAmpX = windows.CreateTextBox(hwndGeomProperties, mL, mTop + 120, mW, 20);
	hwndAmpY = windows.CreateTextBox(hwndGeomProperties, mR, mTop + 120, mW, 20);

	windows.CreateLabel(hwndGeomProperties, mL, mTop + 150, mW * 2, 20, L"Origin offset");

	hwndBaseX = windows.CreateTextBox(hwndGeomProperties, mL, mTop + 170, mW, 20);
	hwndBaseY = windows.CreateTextBox(hwndGeomProperties, mR, mTop + 170, mW, 20);

	windows.CreateLabel(hwndGeomProperties, mL, mTop + 200, mW * 2, 20, L"Cropping factors");

	hwndCropLX = windows.CreateTextBox(hwndGeomProperties, mL, mTop + 220, mW, 20);
	hwndCropLY = windows.CreateTextBox(hwndGeomProperties, mR, mTop + 220, mW, 20);
	hwndCropUX = windows.CreateTextBox(hwndGeomProperties, mL, mTop + 245, mW, 20);
	hwndCropUY = windows.CreateTextBox(hwndGeomProperties, mR, mTop + 245, mW, 20);

	windows.CreateLabel(hwndGeomProperties, mL, mTop + 275, mW * 2, 20, L"Animation loop type");

	TCHAR *animcyclenames[] = { L"Repeat", L"Reverse" };

	hwndCycleX = windows.CreateDropdownList(hwndGeomProperties, 2, animcyclenames, 0, mL, mTop + 295, mW, 24);
	hwndCycleY = windows.CreateDropdownList(hwndGeomProperties, 2, animcyclenames, 0, mR, mTop + 295, mW, 24);

	return true;
}

// Process mouse clicks
bool MyProgram::OnMouseButton(UINT message, int x, int y, WPARAM flags)
{
	// Start any left-button drag regardless of edit mode
	if (message == WM_LBUTTONDOWN || message == WM_MBUTTONDOWN)
	{
		if (dragStartX == -1)
		{
			dragStartX = x;
			dragStartY = y;
		}

		dragPrevX = x;
		dragPrevY = y;

		// Chaneg mouse co-ordinates to current world co-ordinates
		x -= scrollX;
		y -= scrollY;
	}

	// Stop dragging regardless of edit mode
	if (message == WM_LBUTTONUP || message == WM_MBUTTONUP)
	{
		dragStartX = dragStartY = dragPrevX = dragPrevY = -1;

		// File changed
		fileChanged = true;

		if (editMode == EM_Select)
		{
			// Snap geometry to grid if needed at end of transform operation
			if (selectedGeom)
			{
				D2D1_RECT_F b = selectedGeom->geom.GetBounds();
				D2D1_POINT_2L g = snapToGrid(static_cast<int>(b.left), static_cast<int>(b.top));

				selectedGeom->def.topLeftX += g.x - static_cast<int>(b.left);
				selectedGeom->def.topLeftY += g.y - static_cast<int>(b.top);

				selectedGeom->geom = sharedTools.CreateGeometry(selectedGeom->def);
			}

			return true;
		}
	}

	// Select geometry or game object at mouse cursor
	if (message == WM_LBUTTONDOWN && editMode == EM_Select)
	{
		// Don't undo selection if we are still in the bounding box of the selected object
		if (selectedGeom)
		{
			D2D1_RECT_F b = selectedGeom->geom.GetBounds();
			if (b.left <= x && b.right >= x && b.top <= y && b.bottom >= y)
				return true;
		}

		// No selection
		selectedPlayer = false;
		SelectGeometry(worldObjects.end());

		// See if we have selected the player
		if (x >= playerStartX && x < playerStartX + playerW && y >= playerStartY && y < playerStartY + playerH)
		{
			selectedPlayer = true;

			// Change edit mode to move
			selMode = SM_Move;
			windows.SetToolbarItem(hwndEditMode, selMode);

			return true;
		}

		// See if we have selected geometry
		SelectGeometry(worldObjects.end());

		for (auto it = worldObjects.begin(); it != worldObjects.end(); it++)
		{
			D2D1_RECT_F rect = (*it).geom.GetBounds();

			if (rect.left <= x && rect.right >= x && rect.top <= y && rect.bottom >= y)
			{
				if ((*it).geom.ContainsPoint(x, y))
				{
					SelectGeometry(it);
				}
			}
		}

		// Set surface type in toolbar to same as surface type of selected object
		if (selectedGeom)
		{
			createGeomType = (*selectedGeomIt).def.surface;
			windows.SetDropdownItem(hwndSelectGeom, createGeomType);
		}

		return true;
	}

	// Start creating rectangular geometry
	if (message == WM_LBUTTONDOWN && editMode == EM_NewGeom)
	{
		// Create initial bounding box using mouse cursor as top-left point
		D2D1_POINT_2L g = snapToGrid(x, y);
		createBox.left = g.x;
		createBox.top = g.y;
		createBox.right = g.x + constraints[createGeomType].stepX;
		createBox.bottom = g.y + constraints[createGeomType].stepY;

		// Create default platform definition
		GeometryDefinition &cp = createPlatform.def;
		memset(&cp, 0, sizeof(GeometryDefinition));

		cp.surface = createGeomType;
		cp.topLeftX = g.x;
		cp.topLeftY = g.y;
		cp.width = createBox.right - createBox.left;
		cp.height = createBox.bottom - createBox.top;
		cp.moveCropUpperX = cp.moveCropUpperY = 1.0f;
		cp.moveCycleTypeX = cp.moveCycleTypeY = Animation::Repeat;
		cp.moveIntervalX = cp.moveIntervalY = 1000;
		cp.moveFuncX = cp.moveFuncY = MT_Linear;
		cp.rotPoint = cp.skewPoint = cp.scalePoint = PointTopLeft;
		cp.scalePoint = PointTopLeft;
		cp.scaleX = constraints[createGeomType].scaleX;
		cp.scaleY = constraints[createGeomType].scaleY;
		cp.shape = GT_Rectangle;

		createPlatform.geom = sharedTools.CreateGeometry(createPlatform.def);

		return true;
	}

	// Stop creating geometry
	if (message == WM_LBUTTONUP && editMode == EM_NewGeom && createBox.left != -1)
	{
		// Add new geometry to game world
		worldObjects.push_back(createPlatform);

		// Not currently creating geometry
		createBox.left = -1;

		// File has been changed
		fileChanged = true;

		// Make selection
		SelectGeometry(worldObjects.end() - 1);

		return true;
	}

	// Start panning the game world
	if (message == WM_RBUTTONDOWN)
	{
		dragPrevX = x;
		dragPrevY = y;

		panning = true;

		return true;
	}

	// Stop panning the game world
	if (message == WM_RBUTTONUP)
	{
		dragStartX = dragStartY = dragPrevX = dragPrevY = -1;

		D2D1_POINT_2L p = snapToGrid(scrollX, scrollY);
		scrollX = p.x;
		scrollY = p.y;

		panning = false;

		return true;
	}

	return false;
}

// Mouse movement/drag
bool MyProgram::OnMouseMove(int x, int y, WPARAM flags)
{
	int dX, dY, tdX, tdY;

	// Auto-scroll when dragging at window edges
	if (dragStartX != -1)
	{
		if (x >= ResolutionX - edgeScrollW) scrollX -= edgeScrollX;
		if (x < edgeScrollW) scrollX += edgeScrollX;
		if (y >= ResolutionY - edgeScrollH) scrollY -= edgeScrollY;
		if (y < edgeScrollH + 23 /* toolbar height */) scrollY += edgeScrollY;
	}

	// Calculate movement delta from previous frame
	if (dragPrevX != -1)
	{
		dX = x - dragPrevX;
		dY = y - dragPrevY;
		tdX = x - dragStartX;
		tdY = y - dragStartY;
	}

	bool processed = false;

	// Move the player
	if ((((flags & MK_LBUTTON) && selMode == SM_Move) || (flags & MK_MBUTTON))
		&& editMode == EM_Select && selectedPlayer && dragPrevX != -1)
	{
		D2D1_POINT_2L g = snapToGrid(x - playerW/2, y - playerH/2);

		playerStartX = static_cast<float>(g.x) - scrollX;
		playerStartY = static_cast<float>(g.y) - scrollY;

		processed = true;
	}

	// Move a piece of geometry
	if ((((flags & MK_LBUTTON) && selMode == SM_Move) || (flags & MK_MBUTTON))
		&& editMode == EM_Select && selectedGeom && dragPrevX != -1)
	{
		D2D1_POINT_2L undo = snapToGrid(dragStartX - dragPrevX, dragStartY - dragPrevY);
		D2D1_POINT_2L update = snapToGrid(tdX, tdY);

		// First frame of movement may require snapping the bounds as well
		D2D1_RECT_F b = selectedGeom->geom.GetBounds();
		D2D1_POINT_2L snapBounds = snapToGrid(static_cast<int>(b.left), static_cast<int>(b.top));

		// Update object definition
		selectedGeom->def.topLeftX += -static_cast<int>(b.left) + snapBounds.x + undo.x + update.x;
		selectedGeom->def.topLeftY += -static_cast<int>(b.top) + snapBounds.y + undo.y + update.y;

		// Re-generate geometry
		selectedGeom->geom = sharedTools.CreateGeometry(selectedGeom->def);

		processed = true;
	}

	// Scale a piece of geometry
	if ((flags & MK_LBUTTON) && editMode == EM_Select && selMode == SM_Scale && selectedGeom && dragPrevX != -1)
	{
		if (constraints[selectedGeom->def.surface].allowScale)
		{
			float sfX = (dX < 0? 0.97f : 1.03f);
			float sfY = (dY < 0? 0.97f : 1.03f);

			if (!dX) { dX = 1; sfX = 1.f; }
			if (!dY) { dY = 1; sfY = 1.f; }

			dX /= abs(dX);
			dY /= abs(dY);

			selectedGeom->def.scaleX *= abs(dX) * sfX;
			selectedGeom->def.scaleY *= abs(dY) * sfY;

			selectedGeom->geom = sharedTools.CreateGeometry(selectedGeom->def);

			processed = true;
		}
	}

	// Rotate a piece of geometry
	if ((flags & MK_LBUTTON) && editMode == EM_Select && selMode == SM_Rotate && selectedGeom && dragPrevX != -1)
	{
		if (constraints[selectedGeom->def.surface].allowRotate)
		{
			selectedGeom->def.rotAngle += dY;

			selectedGeom->geom = sharedTools.CreateGeometry(selectedGeom->def);

			processed = true;
		}
	}

	// Skew a piece of geometry
	if ((flags & MK_LBUTTON) && editMode == EM_Select && selMode == SM_Skew && selectedGeom && dragPrevX != -1)
	{
		if (constraints[selectedGeom->def.surface].allowSkew)
		{
			selectedGeom->def.skewAngleX -= dX;
			selectedGeom->def.skewAngleY += dY;

			selectedGeom->geom = sharedTools.CreateGeometry(selectedGeom->def);
		}

		processed = true;
	}

	// Continue drag operation to create rectangular geometry
	if ((flags & MK_LBUTTON) && editMode == EM_NewGeom && createBox.left != -1)
	{
		D2D1_POINT_2L g = snapToGrid(x - scrollX, y - scrollY);

		// Update width and height
		if (g.x > createBox.left)
			createBox.right = static_cast<LONG>((g.x - createBox.left) / constraints[createGeomType].scaleX) + createBox.left;

		if (g.y > createBox.top)
			createBox.bottom = static_cast<LONG>((g.y - createBox.top) / constraints[createGeomType].scaleY) + createBox.top;

		// Clamp width and height to minimum and maximum dimensions
		createBox.right = min(max(createBox.right - createBox.left, constraints[createGeomType].stepX), constraints[createGeomType].maxX) + createBox.left;
		createBox.bottom = min(max(createBox.bottom - createBox.top, constraints[createGeomType].stepY), constraints[createGeomType].maxY) + createBox.top;

		// Round width and height to minimum step increment
		createBox.right -= (createBox.right - createBox.left) % constraints[createGeomType].stepX;
		createBox.bottom -= (createBox.bottom - createBox.top) % constraints[createGeomType].stepY;

		// Update geometry definition
		createPlatform.def.width = createBox.right - createBox.left;
		createPlatform.def.height = createBox.bottom - createBox.top;
		createPlatform.geom = sharedTools.CreateGeometry(createPlatform.def);

		processed = true;
	}

	// Pan around game world if dragging with RMB
	if ((flags & MK_RBUTTON) && panning)
	{
		scrollX += dX * 2;
		scrollY += dY * 2;

		processed = true;
	}

	// Remember current mouse co-ordinates for next frame
	if (dragPrevX != -1)
	{
		dragPrevX = x;
		dragPrevY = y;
	}

	return processed;
}

// Key presses
bool MyProgram::OnKeyDown(int key, int rc, bool prev)
{
	// Delete selected geometry
	if (key == VK_DELETE && selectedGeom)
	{
		worldObjects.erase(selectedGeomIt);
		SelectGeometry(worldObjects.end());
		return true;
	}

	// Bring selected geometry to front of render queue
	if (key == 'F' && selectedGeom)
	{
		Platform p = *selectedGeom;
		worldObjects.erase(selectedGeomIt);
		worldObjects.push_back(p);
		SelectGeometry(worldObjects.end() - 1);
		return true;
	}

	// Push selected geometry to back of render queue
	if (key == 'B' && selectedGeom)
	{
		Platform p = *selectedGeom;
		worldObjects.erase(selectedGeomIt);
		worldObjects.push_front(p);
		SelectGeometry(worldObjects.begin());
		return true;
	}

	// Snap geometry to nearest 90 degree angle of rotation, or rotate 90 degrees more
	if (key == 'S' && selectedGeom)
	{
		if (static_cast<int>(selectedGeom->def.rotAngle) % 90)
			selectedGeom->def.rotAngle -= static_cast<int>(selectedGeom->def.rotAngle) % 90;
		else
			selectedGeom->def.rotAngle += 90;

		selectedGeom->geom = sharedTools.CreateGeometry(selectedGeom->def);
	}

	// Toggle grid on/off
	if (key == 'G')
	{
		useGrid = !useGrid;
		windows.SetToolbarItem(hwndEditOptions, EO_Grid, useGrid);
		return true;
	}

	// Center game world view on player
	if (key == 'P')
	{
		scrollX = static_cast<int>(-playerStartX) + ResolutionX/2;
		scrollY = static_cast<int>(-playerStartY) + ResolutionY/2;
	}

	return false;
}

// Extensions to Windows message pump
bool MyProgram::OnWindowsMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	bool processed = false;

	switch (message) {
	case WM_COMMAND:

		// Click in actions toolbar
		if ((HWND)lParam == hwndActionsToolbar)
		{
			processed = true;

			switch ((ActionType)wParam) {

				// New level
			case AT_New:
				if (MessageBox(NULL,
					L"Creating a new level will discard any unsaved changes to the existing level. Continue?",
					L"Confirm Create New Level",
					MB_ICONEXCLAMATION | MB_YESNO) == IDYES)
				{
					worldObjects.clear();
					fileChanged = false;
					wcscpy_s(editFilename, L"untitled.splevel");
					scrollX = scrollY = 0;
					playerStartX = playerStartY = 0;
				}
				break;

				// Load level
			case AT_Load:
				LoadDialog();
				break;

				// Save level
			case AT_Save:
				SaveDialog();
				break;
			}
		}

		// Click in mode toolbar
		if ((HWND)lParam == hwndModeToolbar && HIWORD(wParam) == BN_CLICKED)
		{
			processed = true;
			editMode = (EditMode) LOWORD(wParam);
		}

		// Click in edit/selection mode toolbar
		if ((HWND)lParam == hwndEditMode && HIWORD(wParam) == BN_CLICKED)
		{
			processed = true;
			selMode = (SelMode) LOWORD(wParam);
		}

		// Surface type drop-down changed
		if ((HWND)lParam == hwndSelectGeom && HIWORD(wParam) == CBN_SELCHANGE)
		{
			processed = true;
			SurfaceType cGT = (SurfaceType) windows.GetDropdownItem((HWND)lParam);

			// If there is selected geometry, update its surface type if allowed
			if (selectedGeom)
				if (constraints[(*selectedGeomIt).def.surface].allowChangeFrom
					&& constraints[cGT].allowChangeTo)
					(*selectedGeomIt).def.surface = cGT;
				else
					cGT = createGeomType;

			createGeomType = cGT;
			windows.SetDropdownItem((HWND)lParam, createGeomType);
		}

		// Click in edit options toolbar
		if ((HWND)lParam == hwndEditOptions)
		{
			processed = true;

			useGrid = windows.IsToolbarItemChecked((HWND)lParam, EO_Grid);

			if (useGrid)
			{
				D2D1_POINT_2L p = snapToGrid(scrollX, scrollY);
				scrollX = p.x;
				scrollY = p.y;
			}
		}

		// Give focus back to the parent window or we don't get WM_KEYDOWN events
		if (processed)
			SetFocus(GetWindow());

		break;
	}

	return processed;
}

// Snap supplied mouse or world co-ordinates to grid if active
D2D1_POINT_2L MyProgram::snapToGrid(int x, int y)
{
	D2D1_POINT_2L p = D2D1::Point2L(x, y);

	if (useGrid)
	{
		p.x = (x / gridSizeX) * gridSizeX;
		p.y = (y / gridSizeY) * gridSizeY;
	}

	return p;
}

// Load the game world
void MyProgram::LoadDialog()
{
	PWSTR file;

	COMDLG_FILTERSPEC ft[] = {
		{ L"SimplePlatformer Levels", L"*.splevel" }
	};

	file = windows.LoadDialog(FOS_STRICTFILETYPES | FOS_DONTADDTORECENT, ft, 1, 0, L"splevel");

	if (file)
	{
		// De-select any selection
		SelectGeometry(worldObjects.end());

		// Load the level
		Load(StringFactory(file));

		// Save the filename of the level
		wcscpy_s(editFilename, file);

		// No changes made yet
		fileChanged = false;

		// Update filename in window title
		UpdateWindowTitle();

		// Set world scroll to centre on player
		scrollX = static_cast<int>(-playerStartX) + ResolutionX/2;
		scrollY = static_cast<int>(-playerStartY) + ResolutionY/2;

		// Set mode to selection tool
		editMode = EM_Select;
		windows.SetToolbarItem(hwndModeToolbar, editMode);
	
		CoTaskMemFree(file);
	}
}

void MyProgram::Load(std::string filename)
{
	std::ifstream LevelFile(filename);
	boost::archive::text_iarchive ia(LevelFile);

	// Player start position in level
	ia >> playerStartX;
	ia >> playerStartY;

	int numObjects;
	ia >> numObjects;

	// Geometry definitions for each platform
	worldObjects.clear();
	for (int i = 0; i < numObjects; i++)
	{
		Platform p;
		ia >> p.def;
		p.geom = sharedTools.CreateGeometry(p.def);
		worldObjects.push_back(p);
	}

	// Name of background and mediumground
	ia >> backgroundFilename;
	ia >> mediumgroundFilename;

	LevelFile.close();
}

// Save the game world
void MyProgram::SaveDialog()
{
	PWSTR file;

	COMDLG_FILTERSPEC ft[] = {
		{ L"SimplePlatformer Levels", L"*.splevel" }
	};

	file = windows.SaveDialog(FOS_STRICTFILETYPES | FOS_DONTADDTORECENT, ft, 1, 0, L"splevel");

	if (file)
	{
		// Persist any changes to currently selected geometry properties
		SelectGeometry(worldObjects.end());

		// Save the level
		Save(StringFactory(file));

		// Store the filename of the level being edited
		wcscpy_s(editFilename, file);

		// No changes made since save
		fileChanged = false;

		// Update filename in window title
		UpdateWindowTitle();
	
		CoTaskMemFree(file);
	}
}

void MyProgram::Save(std::string filename)
{
	std::ofstream LevelFile(filename, std::ios::out);
	boost::archive::text_oarchive oa(LevelFile);

	// Player start position in level
	oa << playerStartX;
	oa << playerStartY;

	// Number of geometry items
	int s = worldObjects.size();
	oa << s;

	// Geometry definitions for each platform
	for (auto it = worldObjects.begin(); it != worldObjects.end(); it++)
		oa << (*it).def;

	// Name of background and mediumground
	oa << backgroundFilename;
	oa << mediumgroundFilename;

	LevelFile.close();
}

// Select geometry and do properties window processing
void MyProgram::SelectGeometry(deque<Platform>::iterator selected)
{
	// Remember previously selected geometry
	Platform *previousGeom = selectedGeom;

	// Select new geometry
	selectedGeomIt = selected;

	if (selected != worldObjects.end())
		selectedGeom = &(*selected);
	else
		selectedGeom = nullptr;

	if (hwndGeomProperties)
	{
		// Hide the geometry properties window if there is no selection now
		if (!selectedGeom)
			ShowWindow(hwndGeomProperties, SW_HIDE);

		// If the selection has changed
		if (previousGeom != selectedGeom && previousGeom)
		{
			// Save any edits to the geometry properties of the previously selected geometry
			GeometryDefinition &d = previousGeom->def;

			d.moving = windows.IsChecked(hwndMovingCheckbox);

			d.moveFuncX = (MovementType) (windows.GetDropdownItem(hwndFuncX) + 1);
			d.moveFuncY = (MovementType) (windows.GetDropdownItem(hwndFuncY) + 1);

			d.moveIntervalX = atoi(windows.GetBoxText(hwndIntX).c_str());
			d.moveIntervalY = atoi(windows.GetBoxText(hwndIntY).c_str());

			d.moveAmplitudeX = atof(windows.GetBoxText(hwndAmpX).c_str());
			d.moveAmplitudeY = atof(windows.GetBoxText(hwndAmpY).c_str());

			d.moveBaseX = atof(windows.GetBoxText(hwndBaseX).c_str());
			d.moveBaseY = atof(windows.GetBoxText(hwndBaseY).c_str());

			d.moveCropLowerX = atof(windows.GetBoxText(hwndCropLX).c_str());
			d.moveCropLowerY = atof(windows.GetBoxText(hwndCropLY).c_str());

			d.moveCropUpperX = atof(windows.GetBoxText(hwndCropUX).c_str());
			d.moveCropUpperY = atof(windows.GetBoxText(hwndCropUY).c_str());

			d.moveCycleTypeX = (windows.GetDropdownItem(hwndCycleX) == 0? Animation::Repeat : Animation::Reverse);
			d.moveCycleTypeY = (windows.GetDropdownItem(hwndCycleY) == 0? Animation::Repeat : Animation::Reverse);
		}
		
		// If there is an active selection
		if (selectedGeom)
		{
			// Set the geometry properties window to show the properties of the selected geometry
			windows.SetChecked(hwndMovingCheckbox, selectedGeom->def.moving);

			windows.SetDropdownItem(hwndFuncX, selectedGeom->def.moveFuncX - 1);
			windows.SetDropdownItem(hwndFuncY, selectedGeom->def.moveFuncY - 1);

			windows.SetBoxText(hwndIntX, StringFactory(selectedGeom->def.moveIntervalX));
			windows.SetBoxText(hwndIntY, StringFactory(selectedGeom->def.moveIntervalY));

			windows.SetBoxText(hwndAmpX, StringFactory(selectedGeom->def.moveAmplitudeX));
			windows.SetBoxText(hwndAmpY, StringFactory(selectedGeom->def.moveAmplitudeY));

			windows.SetBoxText(hwndBaseX, StringFactory(selectedGeom->def.moveBaseX));
			windows.SetBoxText(hwndBaseY, StringFactory(selectedGeom->def.moveBaseY));

			windows.SetBoxText(hwndCropLX, StringFactory(selectedGeom->def.moveCropLowerX));
			windows.SetBoxText(hwndCropLY, StringFactory(selectedGeom->def.moveCropLowerY));

			windows.SetBoxText(hwndCropUX, StringFactory(selectedGeom->def.moveCropUpperX));
			windows.SetBoxText(hwndCropUY, StringFactory(selectedGeom->def.moveCropUpperY));

			windows.SetDropdownItem(hwndCycleX, (selectedGeom->def.moveCycleTypeX == Animation::Repeat? 0 : 1));
			windows.SetDropdownItem(hwndCycleY, (selectedGeom->def.moveCycleTypeY == Animation::Repeat? 0 : 1));

			// Display the geometry properties window
			ShowWindow(hwndGeomProperties, SW_NORMAL);
		}
	}
}

// Update the window title
void MyProgram::UpdateWindowTitle()
{
	std::string title = StringFactory(editFilename);
	title = title.substr(title.find_last_of("\\") + 1) + (fileChanged? "*":"") + " | " + StringFactory(WindowName);

	SetWindowTitle(title.c_str());
}

// Render the game world
void MyProgram::DrawScene()
{
	// Draw the background
	background->Draw(0, 0);

	// Set scroll amount
	D2D1_POINT_2L scroll = snapToGrid(scrollX, scrollY);
	Screen->SetTransform(D2D1::Matrix3x2F::Translation(static_cast<float>(scroll.x), static_cast<float>(scroll.y)));

	// Draw the landscape objects
	for (auto it = worldObjects.begin(); it != worldObjects.end(); it++)
	{
		D2D1_RECT_F bounds = it->geom.GetBounds(D2D1::Matrix3x2F::Translation(static_cast<float>(-scroll.x), static_cast<float>(-scroll.y)));

		if (bounds.left < -scroll.x + ResolutionX && bounds.right >= -scroll.x
			&& bounds.top < -scroll.y + ResolutionY && bounds.bottom >= -scroll.y)
		{
			SetBrush(surfaces[it->def.surface].tile);
			it->geom.Fill();

			// Show movement indicators if the geometry can move
			if (it->def.moving)
			{
				GeometryDefinition &d = it->def;

				SetBrush(Colour::LightBlue);
				FillRoundedRectangleWH(static_cast<int>(d.topLeftX + d.moveBaseX - 5), d.topLeftY - 5, 10, 10, 5, 5);
				FillRoundedRectangleWH(d.topLeftX - 5, static_cast<int>(d.topLeftY + d.moveBaseY - 5), 10, 10, 5, 5);

				if (d.moveFuncX == MT_Linear)
					LineWH(static_cast<int>(d.topLeftX + d.moveBaseX), d.topLeftY, static_cast<int>(d.moveAmplitudeX), 1, 3.f);

				else if (d.moveFuncX == MT_Cosine || d.moveFuncX == MT_Sine)
					LineWH(static_cast<int>(d.topLeftX + d.moveBaseX - d.moveAmplitudeX), d.topLeftY, static_cast<int>(d.moveAmplitudeX*2), 1, 3.f);

				if (d.moveFuncY == MT_Linear)
					LineWH(d.topLeftX, static_cast<int>(d.topLeftY + d.moveBaseY), 1, static_cast<int>(d.moveAmplitudeY), 3.f);

				else if (d.moveFuncY == MT_Cosine || d.moveFuncY == MT_Sine)
					LineWH(d.topLeftX, static_cast<int>(d.topLeftY + d.moveBaseY - d.moveAmplitudeY), 1, static_cast<int>(d.moveAmplitudeY*2), 3.f);
			}
		}
	}

	// Draw the player
	player->Draw(static_cast<int>(playerStartX), static_cast<int>(playerStartY));

	// Draw the grid if needed
	SetBrush(Colour::SlateGray);
	Screen->SetTransform(D2D1::Matrix3x2F::Identity());

	if (useGrid)
	{
		for (int x = 0; x < ResolutionX; x += gridSizeX)
			LineWH(x, 0, 0, ResolutionY, 0.3f);

		for (int y = 0; y < ResolutionY; y += gridSizeY)
			LineWH(0, y, ResolutionX, 0, 0.3f);
	}

	// Draw the currently created geometry if applicable
	if (createBox.left != -1)
	{
		Screen->SetTransform(D2D1::Matrix3x2F::Translation(static_cast<float>(scroll.x), static_cast<float>(scroll.y)));
		SetBrush(surfaces[createPlatform.def.surface].tile);
		createPlatform.geom.Fill();

		// Draw bounding box
		SetBrush(Colour::Yellow);
		DrawRectangleWH(createPlatform.def.topLeftX, createPlatform.def.topLeftY,
			static_cast<int>(createPlatform.def.width * createPlatform.def.scaleX),
			static_cast<int>(createPlatform.def.height * createPlatform.def.scaleY));
	}

	// Draw bounding box of currently selected item
	SetBrush(Colour::White);
	Screen->SetTransform(D2D1::Matrix3x2F::Translation(static_cast<float>(scroll.x), static_cast<float>(scroll.y)));

	// (geometry)
	if (selectedGeom)
	{
		D2D1_RECT_F b = selectedGeom->geom.GetBounds(D2D1::Matrix3x2F::Translation(static_cast<float>(-scroll.x), static_cast<float>(-scroll.y)));

		DrawRectangle(static_cast<int>(b.left), static_cast<int>(b.top), static_cast<int>(b.right), static_cast<int>(b.bottom));
		DrawRectangle(static_cast<int>(b.left)-1, static_cast<int>(b.top)-1, static_cast<int>(b.right)+1, static_cast<int>(b.bottom)+1);
	}

	// (player)
	if (selectedPlayer)
	{
		DrawRectangleWH(static_cast<int>(playerStartX), static_cast<int>(playerStartY), playerW, playerH);
		DrawRectangleWH(static_cast<int>(playerStartX - 1), static_cast<int>(playerStartY - 1), playerW + 2, playerH + 2);
	}

	// Instructions
	Screen->SetTransform(D2D1::Matrix3x2F::Identity());

	SetBrush(Colour::White);
	SetTextFormat(MakeTextFormat(L"Verdana", 14.0f));

	if (editMode == EM_Select)
	{
		Text(25, 40, "Press F to bring object to front");
		Text(25, 60, "Press B to push object to back");
		Text(25, 80, "Press DELETE to delete object");
		Text(25, 100, "Drag with left button to distort object");
		Text(25, 120, "Hold mouse wheel to move selected object");
		Text(25, 140, "Change surface type drop-down to re-surface object");
	}

	if (editMode == EM_NewGeom)
	{
		Text(25, 40, "Drag with left button to create geometry");
	}

	SetTextFormat(MakeTextFormat(L"Verdana", 14.0f, DWRITE_TEXT_ALIGNMENT_TRAILING));

	Text(0, 40, "RMB (hold) - pan view", Colour::White, nullptr, ResolutionX - 10, ResolutionY);
	Text(0, 60, "G - toggle grid", Colour::White, nullptr, ResolutionX - 10, ResolutionY);
	Text(0, 80, "S - snap sel. to nearest plane / rot 90", Colour::White, nullptr, ResolutionX - 10, ResolutionY);
	Text(0, 100, "P - centre on player", Colour::White, nullptr, ResolutionX - 10, ResolutionY);

	// Update window title
	UpdateWindowTitle();
}

// Application entry point
void Simple2DStart()
{
	MyProgram test;
	test.SetWindowName(L"SimplePlatformer Level Editor by Katy Coe");
	test.SetBackgroundColour(Colour::Black);
	test.SetResizableWindow(false);
	test.Run();
}
