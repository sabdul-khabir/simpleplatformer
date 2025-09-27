#ifndef __WINDOWS_HELPER_INCLUDED_
#define __WINDOWS_HELPER_INCLUDED_

#include "windows.h"
#include <ShlObj.h>
#include <CommCtrl.h>
#include <tchar.h>
#include <sstream>

#ifndef HINST_THISCOMPONENT
EXTERN_C IMAGE_DOS_HEADER __ImageBase;
#define HINST_THISCOMPONENT ((HINSTANCE)&__ImageBase)
#endif

class WindowsHelper
{
public:
	// Initialize
	WindowsHelper();

	// Common controls
	HWND CreateRebarControl(HWND parent);
	void AddRebarBand(HWND rebar, HWND child, int width = -1, int height = -1);

	HWND CreateToolbar(HWND parent, unsigned int nButtons, int *buttonIds, int extraStyles, int selectedOption, int stringResource, int imageResource = 0, int iw = 0, int ih = 0);
	HWND CreateDropdownList(HWND parent, unsigned int nItems, TCHAR **items, int defaultSelection = 0, int x = 0, int y = 0, int w = 0, int h = 0);
	HWND CreateCheckBox(HWND parent, LPCTSTR caption, int x, int y, int w, int h);
	HWND CreateTextBox(HWND parent, int x, int y, int w, int h);
	HWND CreateLabel(HWND parent, int x, int y, int w, int h, LPCTSTR text);

	// Getter/setter functions
	std::string GetBoxText(HWND hwnd);
	void SetBoxText(HWND hwnd, std::string text);
	bool IsChecked(HWND hwnd);
	void SetChecked(HWND hwnd, bool checked);
	int GetDropdownItem(HWND hwnd);
	void SetDropdownItem(HWND hwnd, int selection);
	void SetToolbarItem(HWND hwnd, int selection, bool selected = true);
	bool IsToolbarItemChecked(HWND hwnd, int item);

	// Set window font from theme
	void SetFontFromTheme(HWND);

	// Dialog boxes
	PWSTR LoadDialog(FILEOPENDIALOGOPTIONS fos, COMDLG_FILTERSPEC *ft, unsigned int nTypes, unsigned int defaultTypeIndex, LPCTSTR defaultExtension);
	PWSTR SaveDialog(FILEOPENDIALOGOPTIONS fos, COMDLG_FILTERSPEC *ft, unsigned int nTypes, unsigned int defaultTypeIndex, LPCTSTR defaultExtension);

	// Window classes
	void CreateWindowClass(LPCWSTR className, UINT style = 0, WNDPROC wndProc = nullptr);
};

#endif