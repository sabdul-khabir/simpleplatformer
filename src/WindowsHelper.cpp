// Win32 helper functions
// Written by Katy Coe
// (c) Katy Coe 2013
// No unauthorized copying or re-distribution
// www.djkaty.com

#include "WindowsHelper.h"

// Enable visual styles
#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

WindowsHelper::WindowsHelper()
{
	// Initialize common controls DLL
	INITCOMMONCONTROLSEX InitCtrlEx;

	InitCtrlEx.dwSize = sizeof(INITCOMMONCONTROLSEX);
	InitCtrlEx.dwICC = ICC_COOL_CLASSES | ICC_BAR_CLASSES;
	InitCommonControlsEx(&InitCtrlEx);
}

// Make an empty rebar control
HWND WindowsHelper::CreateRebarControl(HWND parent)
{
	HWND hwnd = CreateWindowEx(0, REBARCLASSNAME, NULL,
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CCS_NODIVIDER | RBS_VARHEIGHT,
		0, 0, 0, 0, parent, NULL, HINST_THISCOMPONENT, NULL);

	if (!hwnd) throw;

	REBARINFO rbi;
	rbi.cbSize = sizeof(rbi);
	rbi.fMask = 0;
	rbi.himl = nullptr;

	SendMessage(hwnd, RB_SETBARINFO, 0L, (LPARAM)&rbi);

	return hwnd;
}

void WindowsHelper::AddRebarBand(HWND rebar, HWND child, int width, int height)
{
	REBARBANDINFO rbBand;
	memset(&rbBand, 0, sizeof(REBARBANDINFO));
	rbBand.cbSize = REBARBANDINFOA_V6_SIZE;
	rbBand.fMask = RBBIM_STYLE | RBBIM_CHILD | RBBIM_CHILDSIZE | RBBIM_HEADERSIZE | RBBIM_SIZE;
	rbBand.fStyle = RBBS_NOVERT | RBBS_VARIABLEHEIGHT | RBBS_HIDETITLE | RBBS_CHILDEDGE | RBBS_NOGRIPPER;

	DWORD dwBtnSize = SendMessage(child, TB_GETBUTTONSIZE, 0, 0);

	if (width == -1)  width  = LOWORD(dwBtnSize);
	if (height == -1) height = HIWORD(dwBtnSize);

	rbBand.hwndChild = child;
	rbBand.cxMinChild = width;
	rbBand.cx = width;
	rbBand.cyMinChild = height;
	rbBand.cyChild = height;
	rbBand.cyMaxChild = height;
	rbBand.cyIntegral = 0;
	rbBand.cxHeader = 0;

	SendMessage(rebar, RB_INSERTBAND, (WPARAM)-1, (LPARAM)&rbBand);
}

HWND WindowsHelper::CreateToolbar(HWND parent, unsigned int nButtons, int *buttonIds, int extraStyles, int selectedOption, int stringResource, int imageResource, int iw, int ih)
{
	HIMAGELIST himl;

	HWND toolbar = CreateWindowEx(WS_EX_TOPMOST, TOOLBARCLASSNAME, NULL,
		WS_CHILD | (imageResource? TBSTYLE_LIST : TBSTYLE_FLAT) | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | CCS_NODIVIDER | CCS_NORESIZE | WS_VISIBLE,
		0, 0, 0, 0, parent, nullptr, HINST_THISCOMPONENT, nullptr);

	if (!toolbar) throw;

	if (imageResource)
	{
		himl = ImageList_Create(iw, ih, ILC_COLOR24, nButtons, 0);
		HBITMAP bitmap = LoadBitmap(HINST_THISCOMPONENT, MAKEINTRESOURCE(imageResource));
		ImageList_Add(himl, bitmap, nullptr);

		SendMessage(toolbar, TB_SETIMAGELIST, (WPARAM)0, (LPARAM)himl);
	}
	else
		SendMessage(toolbar, TB_SETIMAGELIST, (WPARAM)0, (LPARAM)0);

	int iNew = SendMessage(toolbar, TB_ADDSTRING, (WPARAM)HINST_THISCOMPONENT, (LPARAM)stringResource);

	TBBUTTON *tbrButtons;
	tbrButtons = new TBBUTTON[nButtons];

	for (unsigned int i = 0; i < nButtons; i++)
	{
		tbrButtons[i].iBitmap = (imageResource? i : I_IMAGENONE);
		tbrButtons[i].idCommand = buttonIds[i];
		tbrButtons[i].fsState = TBSTATE_ENABLED;
		tbrButtons[i].fsStyle = BTNS_AUTOSIZE | extraStyles;
		tbrButtons[i].dwData = 0L;
		tbrButtons[i].bReserved[0] = tbrButtons[i].bReserved[1] = 0;
		tbrButtons[i].iString = iNew + i;
	}

	SendMessage(toolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), (LPARAM)0);
	SendMessage(toolbar, TB_ADDBUTTONS, (WPARAM)nButtons, (LPARAM)tbrButtons);

	if (imageResource)
		SendMessage(toolbar, TB_SETEXTENDEDSTYLE, (WPARAM)0, (LPARAM)TBSTYLE_EX_MIXEDBUTTONS);

	SendMessage(toolbar, TB_AUTOSIZE, 0, 0);

	delete [] tbrButtons;

	if (selectedOption != -1)
		SendMessage(toolbar, TB_SETSTATE, (WPARAM)selectedOption, TBSTATE_CHECKED | TBSTATE_ENABLED);

	return toolbar;
}

HWND WindowsHelper::CreateDropdownList(HWND parent, unsigned int nItems, TCHAR **items, int defaultSelection, int x, int y, int w, int h)
{
	HWND hwnd = CreateWindowEx(0, WC_COMBOBOX, TEXT(""),
		CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
		x, y, w, h, parent, NULL, HINST_THISCOMPONENT, NULL);

	SetFontFromTheme(hwnd);

	TCHAR A[20];
	unsigned int k = 0;

	memset(&A, 0, sizeof(A));
	for (k = 0; k < nItems; k++)
	{
		wcscpy_s(A, sizeof(A)/sizeof(TCHAR), (TCHAR *)items[k]);
		SendMessage(hwnd,(UINT) CB_ADDSTRING, (WPARAM)0, (LPARAM)A);
	}

	SetDropdownItem(hwnd, defaultSelection);

	return hwnd;
}

HWND WindowsHelper::CreateCheckBox(HWND parent, LPCTSTR caption, int x, int y, int w, int h)
{
	HWND hwnd = CreateWindowEx(0, L"BUTTON", caption,
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
		x, y, w, h, parent, (HMENU) 1, HINST_THISCOMPONENT, nullptr);
	
	SetFontFromTheme(hwnd);

	return hwnd;
}

HWND WindowsHelper::CreateTextBox(HWND parent, int x, int y, int w, int h)
{
	HWND hwnd = CreateWindowEx(0, L"EDIT", NULL,
		WS_TABSTOP | WS_CHILD | WS_VISIBLE | ES_LEFT | WS_BORDER,
		x, y, w, h, parent, (HMENU) 1, HINST_THISCOMPONENT, nullptr);

	SetFontFromTheme(hwnd);

	return hwnd;
}

HWND WindowsHelper::CreateLabel(HWND parent, int x, int y, int w, int h, LPCTSTR text)
{
	HWND hwnd = CreateWindowEx(0, L"STATIC", NULL,
		WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP,
		x, y, w, h, parent, nullptr, HINST_THISCOMPONENT, nullptr);

	SetFontFromTheme(hwnd);
	SetWindowText(hwnd, text);

	return hwnd;
}

std::string WindowsHelper::GetBoxText(HWND hwnd)
{
	TCHAR text[1000];
	GetWindowText(hwnd, text, 1000);

	char *wn = new char[(wcslen(text)+1) * 2];
	size_t converted = 0;
	wcstombs_s(&converted, wn, (wcslen(text)+1) * 2, text, _TRUNCATE);

	std::string result(wn);
	delete [] wn;

	return result;
}

void WindowsHelper::SetBoxText(HWND hwnd, std::string text)
{
	TCHAR *s = new TCHAR[text.length() + 1];
	size_t chars;
	mbstowcs_s(&chars, s, text.length() + 1, text.c_str(), _TRUNCATE);

	SetWindowText(hwnd, s);

	delete [] s;
}

int WindowsHelper::GetDropdownItem(HWND hwnd)
{
	return SendMessage(hwnd, CB_GETCURSEL, 0, 0);
}

void WindowsHelper::SetDropdownItem(HWND hwnd, int selection)
{
	SendMessage(hwnd, CB_SETCURSEL, (WPARAM)selection, (LPARAM)0);
}

void WindowsHelper::SetToolbarItem(HWND hwnd, int selection, bool selected)
{
	SendMessage(hwnd, TB_CHECKBUTTON, (WPARAM)selection, (LPARAM)(selected? 1:0));

	/* or */
	/*TBBUTTONINFO bi = { sizeof(TBBUTTONINFO) };
	bi.dwMask = TBIF_STATE;
	bi.fsState = (useGrid? TBSTATE_CHECKED : 0) | TBSTATE_ENABLED;
	SendMessage(hwndEditOptions, TB_SETBUTTONINFO, (WPARAM)EO_Grid, (LPARAM)&bi);*/
}

bool WindowsHelper::IsToolbarItemChecked(HWND hwnd, int item)
{
	return (SendMessage(hwnd, (UINT) TB_ISBUTTONCHECKED, (WPARAM)item, (LPARAM)0) != 0);
}

bool WindowsHelper::IsChecked(HWND hwnd)
{
	return (SendMessage(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

void WindowsHelper::SetChecked(HWND hwnd, bool checked)
{
	SendMessage(hwnd, BM_SETCHECK, (WPARAM)(checked? BST_CHECKED : BST_UNCHECKED), (LPARAM)0);
}

// Set a window to use the current theme font'
// From: http://stackoverflow.com/questions/3323541/how-can-i-make-the-win32-api-window-more-modern-looking
void WindowsHelper::SetFontFromTheme(HWND hwnd)
{
	NONCLIENTMETRICS ncm;
	ncm.cbSize = sizeof(NONCLIENTMETRICS);
	::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(NONCLIENTMETRICS), &ncm, 0);
	HFONT hFont = ::CreateFontIndirect(&ncm.lfMessageFont);
	::SendMessage(hwnd, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));
}

// Get filename from load dialog
// User application must call CoTaskMemFree(pszFilePath) when finished with filename
PWSTR WindowsHelper::LoadDialog(FILEOPENDIALOGOPTIONS fos, COMDLG_FILTERSPEC *ft, unsigned int nTypes, unsigned int defaultTypeIndex, LPCTSTR defaultExtension)
{
	IFileDialog *pfd = NULL;
	
	CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd));
	
	DWORD dwFlags;
	pfd->GetOptions(&dwFlags);

	pfd->SetOptions(dwFlags | FOS_FORCEFILESYSTEM | fos);

	pfd->SetFileTypes(nTypes, ft);

	pfd->SetFileTypeIndex(defaultTypeIndex);

	pfd->SetDefaultExtension(defaultExtension);

	pfd->Show(NULL);
	
	IShellItem *psiResult;
	
	HRESULT hr = pfd->GetResult(&psiResult);

	PWSTR pszFilePath = nullptr;

	if (SUCCEEDED(hr))
	{
		psiResult->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath);
		psiResult->Release();
	}
	pfd->Release();

	return pszFilePath;
}

// Get filename from save dialog
// User application must call CoTaskMemFree(pszFilePath) when finished with filename
PWSTR WindowsHelper::SaveDialog(FILEOPENDIALOGOPTIONS fos, COMDLG_FILTERSPEC *ft, unsigned int nTypes, unsigned int defaultTypeIndex, LPCTSTR defaultExtension)
{
	IFileDialog *pfd = NULL;
	
	CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd));
	
	DWORD dwFlags;
	pfd->GetOptions(&dwFlags);

	pfd->SetOptions(dwFlags | FOS_FORCEFILESYSTEM | fos);

	pfd->SetFileTypes(nTypes, ft);

	pfd->SetFileTypeIndex(defaultTypeIndex);

	pfd->SetDefaultExtension(defaultExtension);

	pfd->Show(NULL);
	
	IShellItem *psiResult;
	
	HRESULT hr = pfd->GetResult(&psiResult);

	PWSTR pszFilePath = NULL;

	if (SUCCEEDED(hr))
	{
		psiResult->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath);
		psiResult->Release();
	}
	pfd->Release();

	return pszFilePath;
}

// Make a window class
void WindowsHelper::CreateWindowClass(LPCWSTR className, UINT style, WNDPROC wndProc)
{
	WNDCLASSEX wc = { sizeof(WNDCLASSEX) };
	wc.style			= CS_HREDRAW | CS_VREDRAW | style;
	wc.lpfnWndProc	= (wndProc? wndProc : DefWindowProc);
	wc.cbClsExtra		= 0;
	wc.cbWndExtra		= sizeof(LONG_PTR);
	wc.hInstance		= HINST_THISCOMPONENT;
	wc.hIcon			= nullptr;
	wc.hbrBackground	= (HBRUSH)(COLOR_BTNFACE + 1);
	wc.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wc.lpszMenuName	= nullptr;
	wc.lpszClassName	= className;

	RegisterClassEx(&wc);
}


/*
// Standard window message handler
LRESULT CALLBACK MyProgram::StandardWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	bool wasHandled = false;

	if (message == WM_CREATE)
	{
		LPCREATESTRUCT pcs = (LPCREATESTRUCT)lParam;
		MyProgram *app = (MyProgram *)pcs->lpCreateParams;
		::SetWindowLongPtrW(hwnd, GWLP_USERDATA, PtrToUlong(app));
		return 1;
	}

	MyProgram *app = reinterpret_cast<MyProgram *>(static_cast<LONG_PTR>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA)));
	
	switch (message)
	{
	}
	
	if (wasHandled)
		return 0;

	return DefWindowProc(hwnd, message, wParam, lParam);
}
*/