// <windows.h> of cBelle: a part of the one of Windows for programs with windows (all four Windows targets: x86, x64,
// ARM, ARM64). The ANSI functions (the A at their end) of user32.dll, gdi32.dll and kernel32.dll, the types, the
// structures and the constants a window program needs; a program with WinMain and without main gets the main the C
// library has (cbelle). A header of cBelle is read once.
//
// On windows-x64 and windows-arm64 Windows lays out a handle, a pointer, WPARAM and LPARAM in 8 bytes: such a field
// is __ptr64 here (cbelle writes it with its high half 0; on 32 bits __ptr64 changes nothing). Handles are pointers
// (void *), as in C; WPARAM, LPARAM and LRESULT have 32 bits in cbelle (the program lies below 2 GB).
//
// Constants are enum constants (a #define for each would slow down the translation of every name): the values of
// Windows. Missing here: the W functions (wchar_t), the common controls. The resources of the program come from
// #pragma resource icon "app.ico" and #pragma resource manifest (cbelle); FindResourceA ... reads them.

#define NULL 0
#define WINAPI __stdcall
#define CALLBACK __stdcall
#define APIENTRY __stdcall
#define TEXT(s) s

typedef void *HANDLE;
typedef HANDLE HWND, HINSTANCE, HMODULE, HICON, HCURSOR, HBRUSH, HMENU, HDC, HGDIOBJ, HPEN, HFONT, HBITMAP, HRGN;
typedef HANDLE HGLOBAL, HLOCAL, HRSRC;
typedef unsigned UINT, DWORD, ULONG, WPARAM, UINT_PTR, ULONG_PTR, DWORD_PTR, SIZE_T, COLORREF;
typedef int BOOL, INT, LONG, LPARAM, LRESULT, LONG_PTR, INT_PTR, HRESULT;
typedef unsigned short WORD, ATOM;
typedef unsigned char BYTE;
typedef char CHAR, *LPSTR, *PSTR;
typedef const char *LPCSTR, *PCSTR;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef DWORD *LPDWORD;
typedef BOOL *LPBOOL;
typedef LONG *LPLONG;

typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef void (CALLBACK *TIMERPROC)(HWND, UINT, UINT_PTR, DWORD);

typedef struct tagPOINT {
    LONG x, y;
} POINT, *LPPOINT;

typedef struct tagSIZE {
    LONG cx, cy;
} SIZE;

typedef struct tagRECT {
    LONG left, top, right, bottom;
} RECT, *LPRECT;

typedef struct tagWNDCLASSA {
    UINT style;
    WNDPROC __ptr64 lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE __ptr64 hInstance;
    HICON __ptr64 hIcon;
    HCURSOR __ptr64 hCursor;
    HBRUSH __ptr64 hbrBackground;
    LPCSTR __ptr64 lpszMenuName;
    LPCSTR __ptr64 lpszClassName;
} WNDCLASSA;

typedef struct tagWNDCLASSEXA {
    UINT cbSize;
    UINT style;
    WNDPROC __ptr64 lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE __ptr64 hInstance;
    HICON __ptr64 hIcon;
    HCURSOR __ptr64 hCursor;
    HBRUSH __ptr64 hbrBackground;
    LPCSTR __ptr64 lpszMenuName;
    LPCSTR __ptr64 lpszClassName;
    HICON __ptr64 hIconSm;
} WNDCLASSEXA;

typedef struct tagMSG {
    HWND __ptr64 hwnd;
    UINT message;
    WPARAM __ptr64 wParam;
    LPARAM __ptr64 lParam;
    DWORD time;
    POINT pt;
} MSG, *LPMSG;

typedef struct tagPAINTSTRUCT {
    HDC __ptr64 hdc;
    BOOL fErase;
    RECT rcPaint;
    BOOL fRestore;
    BOOL fIncUpdate;
    BYTE rgbReserved[32];
} PAINTSTRUCT, *LPPAINTSTRUCT;

typedef struct tagCREATESTRUCTA {
    LPVOID __ptr64 lpCreateParams;
    HINSTANCE __ptr64 hInstance;
    HMENU __ptr64 hMenu;
    HWND __ptr64 hwndParent;
    int cy, cx, y, x;
    LONG style;
    LPCSTR __ptr64 lpszName;
    LPCSTR __ptr64 lpszClass;
    DWORD dwExStyle;
} CREATESTRUCTA;

typedef struct tagMINMAXINFO {
    POINT ptReserved, ptMaxSize, ptMaxPosition, ptMinTrackSize, ptMaxTrackSize;
} MINMAXINFO;

enum { FALSE = 0, TRUE = 1 };

// messages
enum {
    WM_NULL = 0x0000, WM_CREATE = 0x0001, WM_DESTROY = 0x0002, WM_MOVE = 0x0003, WM_SIZE = 0x0005,
    WM_ACTIVATE = 0x0006, WM_SETFOCUS = 0x0007, WM_KILLFOCUS = 0x0008, WM_ENABLE = 0x000A, WM_SETTEXT = 0x000C,
    WM_GETTEXT = 0x000D, WM_GETTEXTLENGTH = 0x000E, WM_PAINT = 0x000F, WM_CLOSE = 0x0010, WM_QUIT = 0x0012,
    WM_ERASEBKGND = 0x0014, WM_SHOWWINDOW = 0x0018, WM_SETCURSOR = 0x0020, WM_GETMINMAXINFO = 0x0024,
    WM_SETFONT = 0x0030, WM_GETFONT = 0x0031, WM_NOTIFY = 0x004E, WM_KEYDOWN = 0x0100, WM_KEYUP = 0x0101,
    WM_CHAR = 0x0102, WM_SYSKEYDOWN = 0x0104, WM_SYSKEYUP = 0x0105, WM_INITDIALOG = 0x0110, WM_COMMAND = 0x0111,
    WM_SYSCOMMAND = 0x0112, WM_TIMER = 0x0113, WM_HSCROLL = 0x0114, WM_VSCROLL = 0x0115,
    WM_CTLCOLOREDIT = 0x0133, WM_CTLCOLORSTATIC = 0x0138, WM_MOUSEMOVE = 0x0200, WM_LBUTTONDOWN = 0x0201,
    WM_LBUTTONUP = 0x0202, WM_LBUTTONDBLCLK = 0x0203, WM_RBUTTONDOWN = 0x0204, WM_RBUTTONUP = 0x0205,
    WM_MBUTTONDOWN = 0x0207, WM_MBUTTONUP = 0x0208, WM_MOUSEWHEEL = 0x020A, WM_USER = 0x0400, WM_APP = 0x8000
};

// window styles
enum {
    WS_OVERLAPPED = 0x00000000, WS_TABSTOP = 0x00010000, WS_MAXIMIZEBOX = 0x00010000, WS_GROUP = 0x00020000,
    WS_MINIMIZEBOX = 0x00020000, WS_THICKFRAME = 0x00040000, WS_SYSMENU = 0x00080000, WS_HSCROLL = 0x00100000,
    WS_VSCROLL = 0x00200000, WS_DLGFRAME = 0x00400000, WS_BORDER = 0x00800000, WS_CAPTION = 0x00C00000,
    WS_OVERLAPPEDWINDOW = 0x00CF0000, WS_MAXIMIZE = 0x01000000, WS_CLIPCHILDREN = 0x02000000,
    WS_CLIPSIBLINGS = 0x04000000, WS_DISABLED = 0x08000000, WS_VISIBLE = 0x10000000, WS_MINIMIZE = 0x20000000,
    WS_CHILD = 0x40000000, WS_POPUP = 0x80000000,
    WS_EX_TOPMOST = 0x00000008, WS_EX_TOOLWINDOW = 0x00000080, WS_EX_CLIENTEDGE = 0x00000200,
    CS_VREDRAW = 0x0001, CS_HREDRAW = 0x0002, CS_DBLCLKS = 0x0008, CS_OWNDC = 0x0020
};

// the styles of the controls: BUTTON, EDIT, STATIC, LISTBOX
enum {
    BS_PUSHBUTTON = 0x0000, BS_DEFPUSHBUTTON = 0x0001, BS_CHECKBOX = 0x0002, BS_AUTOCHECKBOX = 0x0003,
    BS_RADIOBUTTON = 0x0004, BS_AUTORADIOBUTTON = 0x0009, BS_GROUPBOX = 0x0007,
    ES_LEFT = 0x0000, ES_CENTER = 0x0001, ES_RIGHT = 0x0002, ES_MULTILINE = 0x0004, ES_PASSWORD = 0x0020,
    ES_AUTOVSCROLL = 0x0040, ES_AUTOHSCROLL = 0x0080, ES_READONLY = 0x0800, ES_NUMBER = 0x2000,
    SS_LEFT = 0x0000, SS_CENTER = 0x0001, SS_RIGHT = 0x0002, SS_SUNKEN = 0x1000,
    LBS_NOTIFY = 0x0001, LBS_SORT = 0x0002,
    BN_CLICKED = 0, EN_CHANGE = 0x0300, LBN_SELCHANGE = 1,
    BM_GETCHECK = 0x00F0, BM_SETCHECK = 0x00F1, BST_UNCHECKED = 0, BST_CHECKED = 1,
    EM_SETSEL = 0x00B1, EM_LIMITTEXT = 0x00C5, EM_REPLACESEL = 0x00C2,
    LB_ADDSTRING = 0x0180, LB_RESETCONTENT = 0x0184, LB_GETCURSEL = 0x0188, LB_GETTEXT = 0x0189,
    LB_GETCOUNT = 0x018B, LB_ERR = -1
};

// ShowWindow, MessageBox, menus, SetWindowPos, GetSystemMetrics, the system colors
enum {
    SW_HIDE = 0, SW_SHOWNORMAL = 1, SW_SHOWMINIMIZED = 2, SW_SHOWMAXIMIZED = 3, SW_SHOW = 5, SW_MINIMIZE = 6,
    SW_RESTORE = 9, SW_SHOWDEFAULT = 10,
    MB_OK = 0x00, MB_OKCANCEL = 0x01, MB_YESNOCANCEL = 0x03, MB_YESNO = 0x04, MB_ICONERROR = 0x10,
    MB_ICONQUESTION = 0x20, MB_ICONWARNING = 0x30, MB_ICONINFORMATION = 0x40,
    IDOK = 1, IDCANCEL = 2, IDYES = 6, IDNO = 7,
    MF_STRING = 0x0000, MF_UNCHECKED = 0x0000, MF_GRAYED = 0x0001,
    MF_CHECKED = 0x0008, MF_POPUP = 0x0010, MF_SEPARATOR = 0x0800,
    SWP_NOSIZE = 0x0001, SWP_NOMOVE = 0x0002, SWP_NOZORDER = 0x0004, SWP_SHOWWINDOW = 0x0040,
    SM_CXSCREEN = 0, SM_CYSCREEN = 1,
    COLOR_WINDOW = 5, COLOR_WINDOWTEXT = 8, COLOR_BTNFACE = 15,
    GWL_STYLE = -16, GWL_EXSTYLE = -20, GWL_USERDATA = -21, GWLP_WNDPROC = -4, GWLP_USERDATA = -21,
    CW_USEDEFAULT = -2147483647 - 1,
    PM_NOREMOVE = 0, PM_REMOVE = 1,
    VK_BACK = 0x08, VK_TAB = 0x09, VK_RETURN = 0x0D, VK_SHIFT = 0x10, VK_CONTROL = 0x11, VK_ESCAPE = 0x1B,
    VK_SPACE = 0x20, VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27, VK_DOWN = 0x28, VK_DELETE = 0x2E,
    VK_F1 = 0x70,
    MK_LBUTTON = 0x0001, MK_RBUTTON = 0x0002, MK_SHIFT = 0x0004, MK_CONTROL = 0x0008, MK_MBUTTON = 0x0010
};

// drawing: DrawText, the background mode, stock objects, pens
enum {
    DT_LEFT = 0x0000, DT_CENTER = 0x0001, DT_RIGHT = 0x0002, DT_VCENTER = 0x0004, DT_BOTTOM = 0x0008,
    DT_SINGLELINE = 0x0020,
    TRANSPARENT = 1, OPAQUE = 2,
    WHITE_BRUSH = 0, LTGRAY_BRUSH = 1, GRAY_BRUSH = 2, BLACK_BRUSH = 4, NULL_BRUSH = 5, WHITE_PEN = 6,
    BLACK_PEN = 7, NULL_PEN = 8, DEFAULT_GUI_FONT = 17,
    PS_SOLID = 0, PS_DASH = 1, PS_DOT = 2,
    DI_NORMAL = 3, SRCCOPY = 0x00CC0020,
    IMAGE_BITMAP = 0, IMAGE_ICON = 1, IMAGE_CURSOR = 2, LR_DEFAULTCOLOR = 0, LR_LOADFROMFILE = 0x0010,
    LR_DEFAULTSIZE = 0x0040, LR_SHARED = 0x8000
};

// memory: VirtualAlloc, VirtualProtect, VirtualFree
enum {
    MEM_COMMIT = 0x1000, MEM_RESERVE = 0x2000, MEM_DECOMMIT = 0x4000, MEM_RELEASE = 0x8000,
    PAGE_NOACCESS = 0x01, PAGE_READONLY = 0x02, PAGE_READWRITE = 0x04, PAGE_EXECUTE = 0x10,
    PAGE_EXECUTE_READ = 0x20, PAGE_EXECUTE_READWRITE = 0x40
};

// the cursors and icons of Windows (LoadCursorA(NULL, IDC_ARROW)): numbers as names
#define MAKEINTRESOURCEA(i) ((LPSTR)(i))
#define MAKEINTRESOURCE(i) ((LPSTR)(i))
#define IDC_ARROW MAKEINTRESOURCE(32512)
#define IDC_IBEAM MAKEINTRESOURCE(32513)
#define IDC_WAIT MAKEINTRESOURCE(32514)
#define IDC_CROSS MAKEINTRESOURCE(32515)
#define IDC_HAND MAKEINTRESOURCE(32649)
#define IDI_APPLICATION MAKEINTRESOURCE(32512)
#define IDI_INFORMATION MAKEINTRESOURCE(32516)
// the types of the resources (FindResourceA)
#define RT_ICON MAKEINTRESOURCE(3)
#define RT_GROUP_ICON MAKEINTRESOURCE(14)
#define RT_VERSION MAKEINTRESOURCE(16)
#define RT_MANIFEST MAKEINTRESOURCE(24)

#define LOWORD(l) ((int)((unsigned)(l) & 0xFFFF))
#define HIWORD(l) ((int)(((unsigned)(l) >> 16) & 0xFFFF))
#define MAKELONG(a, b) ((LONG)(((unsigned)(a) & 0xFFFF) | (((unsigned)(b) & 0xFFFF) << 16)))
#define MAKEWPARAM(a, b) ((WPARAM)MAKELONG(a, b))
#define MAKELPARAM(a, b) ((LPARAM)MAKELONG(a, b))
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#define RGB(r, g, b) ((COLORREF)(((unsigned)(r) & 255) | (((unsigned)(g) & 255) << 8) | (((unsigned)(b) & 255) << 16)))
#define GetRValue(c) ((int)((c) & 255))
#define GetGValue(c) ((int)(((c) >> 8) & 255))
#define GetBValue(c) ((int)(((c) >> 16) & 255))

#pragma import user32.dll
ATOM WINAPI RegisterClassA(const WNDCLASSA *wc);
ATOM WINAPI RegisterClassExA(const WNDCLASSEXA *wc);
HWND WINAPI CreateWindowExA(DWORD ex_style, LPCSTR class_name, LPCSTR title, DWORD style, int x, int y, int width,
                            int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param);
LRESULT WINAPI DefWindowProcA(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT WINAPI CallWindowProcA(WNDPROC proc, HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
BOOL WINAPI GetMessageA(LPMSG msg, HWND hwnd, UINT first, UINT last);
BOOL WINAPI PeekMessageA(LPMSG msg, HWND hwnd, UINT first, UINT last, UINT remove);
BOOL WINAPI TranslateMessage(const MSG *msg);
LRESULT WINAPI DispatchMessageA(const MSG *msg);
void WINAPI PostQuitMessage(int code);
BOOL WINAPI PostMessageA(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT WINAPI SendMessageA(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
BOOL WINAPI ShowWindow(HWND hwnd, int show);
BOOL WINAPI UpdateWindow(HWND hwnd);
BOOL WINAPI DestroyWindow(HWND hwnd);
BOOL WINAPI IsWindow(HWND hwnd);
int WINAPI MessageBoxA(HWND hwnd, LPCSTR text, LPCSTR caption, UINT type);
HCURSOR WINAPI LoadCursorA(HINSTANCE instance, LPCSTR name);
HICON WINAPI LoadIconA(HINSTANCE instance, LPCSTR name);
HANDLE WINAPI LoadImageA(HINSTANCE instance, LPCSTR name, UINT type, int width, int height, UINT flags);
HCURSOR WINAPI SetCursor(HCURSOR cursor);
HDC WINAPI BeginPaint(HWND hwnd, LPPAINTSTRUCT ps);
BOOL WINAPI EndPaint(HWND hwnd, const PAINTSTRUCT *ps);
BOOL WINAPI InvalidateRect(HWND hwnd, const RECT *rect, BOOL erase);
BOOL WINAPI GetClientRect(HWND hwnd, LPRECT rect);
BOOL WINAPI GetWindowRect(HWND hwnd, LPRECT rect);
BOOL WINAPI MoveWindow(HWND hwnd, int x, int y, int width, int height, BOOL repaint);
BOOL WINAPI SetWindowPos(HWND hwnd, HWND after, int x, int y, int cx, int cy, UINT flags);
BOOL WINAPI SetWindowTextA(HWND hwnd, LPCSTR text);
int WINAPI GetWindowTextA(HWND hwnd, LPSTR text, int size);
int WINAPI GetWindowTextLengthA(HWND hwnd);
HWND WINAPI GetDlgItem(HWND dialog, int id);
HWND WINAPI GetParent(HWND hwnd);
HWND WINAPI SetFocus(HWND hwnd);
HWND WINAPI GetFocus(void);
BOOL WINAPI EnableWindow(HWND hwnd, BOOL enable);
BOOL WINAPI IsWindowVisible(HWND hwnd);
LONG WINAPI SetWindowLongA(HWND hwnd, int index, LONG value);
LONG WINAPI GetWindowLongA(HWND hwnd, int index);
HMENU WINAPI CreateMenu(void);
HMENU WINAPI CreatePopupMenu(void);
BOOL WINAPI AppendMenuA(HMENU menu, UINT flags, UINT_PTR id, LPCSTR text);
BOOL WINAPI SetMenu(HWND hwnd, HMENU menu);
BOOL WINAPI DrawMenuBar(HWND hwnd);
BOOL WINAPI CheckMenuItem(HMENU menu, UINT id, UINT check);
UINT_PTR WINAPI SetTimer(HWND hwnd, UINT_PTR id, UINT ms, TIMERPROC proc);
BOOL WINAPI KillTimer(HWND hwnd, UINT_PTR id);
HDC WINAPI GetDC(HWND hwnd);
int WINAPI ReleaseDC(HWND hwnd, HDC dc);
int WINAPI FillRect(HDC dc, const RECT *rect, HBRUSH brush);
int WINAPI DrawTextA(HDC dc, LPCSTR text, int length, LPRECT rect, UINT format);
HBRUSH WINAPI GetSysColorBrush(int index);
DWORD WINAPI GetSysColor(int index);
int WINAPI GetSystemMetrics(int index);
BOOL WINAPI ScreenToClient(HWND hwnd, LPPOINT point);
BOOL WINAPI ClientToScreen(HWND hwnd, LPPOINT point);
HWND WINAPI SetCapture(HWND hwnd);
BOOL WINAPI ReleaseCapture(void);
short WINAPI GetKeyState(int key);
BOOL WINAPI MessageBeep(UINT type);
BOOL WINAPI DrawIconEx(HDC dc, int x, int y, HICON icon, int width, int height, UINT step, HBRUSH brush, UINT flags);
BOOL WINAPI DestroyIcon(HICON icon);

#pragma import gdi32.dll
BOOL WINAPI TextOutA(HDC dc, int x, int y, LPCSTR text, int length);
COLORREF WINAPI SetTextColor(HDC dc, COLORREF color);
COLORREF WINAPI SetBkColor(HDC dc, COLORREF color);
int WINAPI SetBkMode(HDC dc, int mode);
HBRUSH WINAPI CreateSolidBrush(COLORREF color);
HPEN WINAPI CreatePen(int style, int width, COLORREF color);
HGDIOBJ WINAPI SelectObject(HDC dc, HGDIOBJ object);
BOOL WINAPI DeleteObject(HGDIOBJ object);
HGDIOBJ WINAPI GetStockObject(int index);
BOOL WINAPI Rectangle(HDC dc, int left, int top, int right, int bottom);
BOOL WINAPI Ellipse(HDC dc, int left, int top, int right, int bottom);
BOOL WINAPI MoveToEx(HDC dc, int x, int y, LPPOINT old);
BOOL WINAPI LineTo(HDC dc, int x, int y);
COLORREF WINAPI SetPixel(HDC dc, int x, int y, COLORREF color);
COLORREF WINAPI GetPixel(HDC dc, int x, int y);
HDC WINAPI CreateCompatibleDC(HDC dc);
HBITMAP WINAPI CreateCompatibleBitmap(HDC dc, int width, int height);
BOOL WINAPI DeleteDC(HDC dc);
BOOL WINAPI BitBlt(HDC dc, int x, int y, int width, int height, HDC from, int x1, int y1, DWORD rop);

#pragma import kernel32.dll
HMODULE WINAPI GetModuleHandleA(LPCSTR name);
LPSTR WINAPI GetCommandLineA(void);
void WINAPI ExitProcess(UINT code);
void WINAPI Sleep(DWORD ms);
DWORD WINAPI GetTickCount(void);
DWORD WINAPI GetLastError(void);
int WINAPI lstrlenA(LPCSTR s);
LPSTR WINAPI lstrcpyA(LPSTR to, LPCSTR from);
int WINAPI lstrcmpA(LPCSTR a, LPCSTR b);
void WINAPI OutputDebugStringA(LPCSTR text);
HMODULE WINAPI LoadLibraryA(LPCSTR name);
BOOL WINAPI FreeLibrary(HMODULE module);
DWORD WINAPI GetModuleFileNameA(HMODULE module, LPSTR name, DWORD size);
HRSRC WINAPI FindResourceA(HMODULE module, LPCSTR name, LPCSTR type);
HGLOBAL WINAPI LoadResource(HMODULE module, HRSRC resource);
LPVOID WINAPI LockResource(HGLOBAL data);
DWORD WINAPI SizeofResource(HMODULE module, HRSRC resource);
LPVOID WINAPI GetProcAddress(HMODULE module, LPCSTR name);
LPVOID WINAPI VirtualAlloc(LPVOID address, SIZE_T size, DWORD type, DWORD protect);
BOOL WINAPI VirtualProtect(LPVOID address, SIZE_T size, DWORD protect, LPDWORD old_protect);
BOOL WINAPI VirtualFree(LPVOID address, SIZE_T size, DWORD type);

// the names without the A, as the headers of Windows give them without UNICODE (cBelle has only the ANSI functions)
#define RegisterClass RegisterClassA
#define RegisterClassEx RegisterClassExA
#define CreateWindowEx CreateWindowExA
#define DefWindowProc DefWindowProcA
#define CallWindowProc CallWindowProcA
#define GetMessage GetMessageA
#define PeekMessage PeekMessageA
#define DispatchMessage DispatchMessageA
#define PostMessage PostMessageA
#define SendMessage SendMessageA
#define MessageBox MessageBoxA
#define LoadCursor LoadCursorA
#define LoadIcon LoadIconA
#define LoadImage LoadImageA
#define SetWindowText SetWindowTextA
#define GetWindowText GetWindowTextA
#define GetWindowTextLength GetWindowTextLengthA
#define SetWindowLong SetWindowLongA
#define GetWindowLong GetWindowLongA
#define AppendMenu AppendMenuA
#define DrawText DrawTextA
#define TextOut TextOutA
#define GetModuleHandle GetModuleHandleA
#define GetCommandLine GetCommandLineA
#define lstrlen lstrlenA
#define lstrcpy lstrcpyA
#define lstrcmp lstrcmpA
#define OutputDebugString OutputDebugStringA
#define LoadLibrary LoadLibraryA
#define GetModuleFileName GetModuleFileNameA
#define FindResource FindResourceA
