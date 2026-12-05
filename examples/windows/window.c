// A window with cBelle, Windows (x86, x64, ARM, ARM64): the C version of window_i386.asm. A main window with a menu
// bar (File > Exit), an input line, a button "Show" and a label; pressing the button copies the text of the input line
// to the label. The menu entry Exit closes the window and ends the program.
//
// The program in outline:
//   main      registers the window class, builds the menu, creates the window and runs the message loop
//             (GetMessageA / TranslateMessage / DispatchMessageA)
//   WndProc   the window procedure: Windows calls it for every message of the window. __stdcall: on x86 Windows
//             pushes the four arguments from the last to the first and the procedure takes them off, on x64, ARM and
//             ARM64 they come in registers (cBelle does both). It handles
//               WM_CREATE   (1)      creates the three controls as child windows
//               WM_COMMAND  (0x111)  the low word of wParam is the ID of the menu entry or of the control
//               WM_DESTROY  (2)      ends the message loop
//             and gives everything else to DefWindowProcA.
//
// "#pragma subsystem windows" makes it a program with windows: Windows starts it without a console. The name of a
// __stdcall function is its address (wc.lpfnWndProc = (unsigned)WndProc; the cast makes it C++ too). A handle is an
// unsigned here, as an address is.
// For x64 and ARM64 (--target windows-x64 or windows-arm64, or Project > Target) the structures of Windows have
// fields of 8 bytes: there the high half of each one is a word of its own (0: the program lies below 2 GB).
//
// targets: windows-x86 windows-x64 windows-arm windows-arm64

#pragma subsystem windows

// (a C++ compiler takes the functions of the DLLs by their names of C)
#ifdef __cplusplus
extern "C" {
#endif
#pragma import user32.dll
unsigned RegisterClassA(unsigned *wndclass);
unsigned CreateWindowExA(unsigned ex_style, const char *class_name, const char *title, unsigned style, int x, int y,
                         int width, int height, unsigned parent, unsigned menu, unsigned instance, unsigned param);
int DefWindowProcA(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam);
int GetMessageA(unsigned *msg, unsigned hwnd, unsigned first, unsigned last);
int TranslateMessage(unsigned *msg);
int DispatchMessageA(unsigned *msg);
void PostQuitMessage(int code);
unsigned LoadCursorA(unsigned instance, unsigned name);
unsigned CreateMenu();
unsigned CreatePopupMenu();
int AppendMenuA(unsigned menu, unsigned flags, unsigned id, const char *text);
int GetWindowTextA(unsigned hwnd, char *buffer, int size);
int SetWindowTextA(unsigned hwnd, char *text);
int DestroyWindow(unsigned hwnd);
unsigned SetFocus(unsigned hwnd);

#pragma import kernel32.dll
unsigned GetModuleHandleA(char *name);
#ifdef __cplusplus
}
#endif

enum {
    WM_CREATE = 1, WM_DESTROY = 2, WM_COMMAND = 0x111,
    ID_EXIT = 1, ID_SHOW = 101, ID_EDIT = 102, ID_LABEL = 103,
    MF_STRING = 0, MF_POPUP = 16, IDC_ARROW = 32512, COLOR_WINDOW = 5
};

// the styles of the windows: the main window, a child window, with a border, a label with a sunken border
enum {
    WS_OVERLAPPEDWINDOW = 0x00CF0000, WS_VISIBLE = 0x10000000, WS_CHILD = 0x40000000, WS_BORDER = 0x00800000,
    SS_SUNKEN = 0x1000
};

#ifdef _WIN64
// WNDCLASS of Windows on x64: 72 bytes, the handles and addresses 8 bytes each
struct wndclass {
    unsigned style;
    unsigned style_pad;
    unsigned wndproc;           // the address of the window procedure
    unsigned wndproc_high;
    int class_extra;
    int window_extra;
    unsigned instance;
    unsigned instance_high;
    unsigned icon;
    unsigned icon_high;
    unsigned cursor;
    unsigned cursor_high;
    unsigned background;        // a brush, or a system color + 1
    unsigned background_high;
    char *menu_name;
    unsigned menu_name_high;
    const char *class_name;
    unsigned class_name_high;
};
#else
// WNDCLASS of Windows on x86: ten words
struct wndclass {
    unsigned style;
    unsigned wndproc;           // the address of the window procedure
    int class_extra;
    int window_extra;
    unsigned instance;
    unsigned icon;
    unsigned cursor;
    unsigned background;        // a brush, or a system color + 1
    char *menu_name;
    const char *class_name;
};
#endif

// MSG of Windows: the program only passes it on (28 bytes on x86, 48 on x64)
struct msg {
    unsigned words[12];
};

unsigned instance;
unsigned edit;                  // the input line
unsigned label;
char buffer[64];                // the text of the input line is copied here

// a child window (a control) of the window parent: an EDIT, a BUTTON or a STATIC with its ID
unsigned control(unsigned parent, const char *class_name, const char *text, unsigned style, int x, int y, int width,
                 unsigned id) {
    return CreateWindowExA(0, class_name, text, WS_CHILD | WS_VISIBLE | style, x, y, width, 24, parent, id,
                           instance, 0);
}

int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam) {
    if (message == WM_CREATE)
    {
        edit = control(hwnd, "EDIT", "", WS_BORDER, 10, 10, 240, ID_EDIT);
        control(hwnd, "BUTTON", "Show", 0, 260, 10, 90, ID_SHOW);
        label = control(hwnd, "STATIC", "Type a text and press Show", SS_SUNKEN, 10, 50, 370, ID_LABEL);
        SetFocus(edit);             // the cursor is in the input line
        return 0;
    }
    if (message == WM_COMMAND)
    {
        unsigned id = wparam & 0xFFFF;
        if (id == ID_EXIT)
        {
            DestroyWindow(hwnd);    // sends WM_DESTROY
            return 0;
        }
        if (id == ID_SHOW)
        {
            GetWindowTextA(edit, buffer, 64);
            SetWindowTextA(label, buffer);
            return 0;
        }
    }
    if (message == WM_DESTROY)
    {
        PostQuitMessage(0);         // WM_QUIT ends the message loop
        return 0;
    }
    return DefWindowProcA(hwnd, message, wparam, lparam);
}

struct wndclass wc;
struct msg m;

int main() {
    instance = GetModuleHandleA((char *)0);
    wc.wndproc = (unsigned)WndProc;
    wc.instance = instance;
    wc.cursor = LoadCursorA(0, IDC_ARROW);
    wc.background = COLOR_WINDOW + 1;
    wc.class_name = "AsmoniteWindow";
    RegisterClassA((unsigned *)&wc);

    // the menu: File > Exit
    unsigned bar = CreateMenu();
    unsigned file = CreatePopupMenu();
    AppendMenuA(file, MF_STRING, ID_EXIT, "E&xit");
    AppendMenuA(bar, MF_POPUP, file, "&File");     // for MF_POPUP the "ID" is the handle of the menu

    CreateWindowExA(0, "AsmoniteWindow", "cBelle window", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 400, 200, 0,
                    bar, instance, 0);

    while (GetMessageA((unsigned *)&m, 0, 0, 0) != 0)
    {
        TranslateMessage((unsigned *)&m);
        DispatchMessageA((unsigned *)&m);       // calls WndProc
    }
    return 0;
}
