// cBelle: <windows.h> (plan_windows.md, WIN-GUI) on Windows x86 and x64 (ARM and ARM64 translate it): a program in
// the usual style of C with WinMain instead of main, LRESULT CALLBACK WndProc, WNDCLASSEXA and a local WNDCLASSA
// with = {0} on a stack full of rubbish (the fields of __ptr64 have 8 bytes on x64, their high half has to be 0), a
// global WNDCLASSA with values, CREATESTRUCTA in WM_CREATE, SendMessageA, a timer, GetClientRect and the message loop
// up to WM_QUIT. The window stays invisible. check.cmd compares the output with windows_test.out.
#include <windows.h>
#include "console.c"

int created = 0, custom = 0, ticks = 0, second_created = 0;

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTA *cs = (CREATESTRUCTA *)lParam;
        if (lstrcmpA(cs->lpszName, "cBelle test") == 0 && cs->cx == 300 && cs->cy == 200)
            created = 1;
        return 0;
    }
    case WM_USER + 1:
        custom = (int)wParam + (int)lParam;
        return 77;
    case WM_TIMER:
        ticks++;
        if (ticks == 3)
        {
            KillTimer(hwnd, 1);
            DestroyWindow(hwnd);
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(3);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK SecondProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) second_created = 1;
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// rubbish on the stack where the next function has its locals
int rubbish() {
    unsigned junk[64];
    for (int i = 0; i < 64; i++) junk[i] = 0xDEADBEEF;
    return (int)junk[5];
}

// a class from a local WNDCLASSA = {0}: each field 0, also the high halves of the fields of __ptr64
int local_class(HINSTANCE inst) {
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = SecondProc;
    wc.hInstance = inst;
    wc.lpszClassName = "cBelleLocal";
    return RegisterClassA(&wc) != 0;
}

WNDCLASSA global_class = {0, SecondProc, 0, 0, NULL, NULL, NULL, NULL, NULL, "cBelleGlobal"};

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show_how) {
    show("winmain", inst == GetModuleHandleA(NULL) && prev == NULL && cmd != NULL && show_how == SW_SHOWDEFAULT);
    WNDCLASSEXA wc;
    MSG msg;
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = inst;
    wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "cBelleTest";
    wc.hIconSm = NULL;
    show("register", RegisterClassExA(&wc) != 0);
    show("rubbish", rubbish() != 0);
    show("local class", local_class(inst));
    global_class.hInstance = inst;
    show("global class", RegisterClassA(&global_class) != 0);
    HWND second = CreateWindowExA(0, "cBelleLocal", "local", WS_OVERLAPPED, 0, 0, 50, 50, NULL, NULL, inst, NULL);
    show("local window", second != NULL && second_created);
    DestroyWindow(second);
    second_created = 0;
    second = CreateWindowExA(0, "cBelleGlobal", "global", WS_OVERLAPPED, 0, 0, 50, 50, NULL, NULL, inst, NULL);
    show("global window", second != NULL && second_created);
    DestroyWindow(second);
    HWND h = CreateWindowExA(0, "cBelleTest", "cBelle test", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 300,
                             200, NULL, NULL, inst, NULL);
    show("window", h != NULL);
    show("created", created);
    RECT r;
    GetClientRect(h, &r);
    show("client", r.left == 0 && r.top == 0 && r.right > 0 && r.right < 300 && r.bottom > 0 && r.bottom < 200);
    show("send", (int)SendMessageA(h, WM_USER + 1, 40, 2));
    show("custom", custom);
    show("lowords", LOWORD(0x12345678) + HIWORD(0x12345678) + GET_X_LPARAM(0xFFFF));
    show("rgb", RGB(1, 2, 3) == 0x030201);
    SetTimer(h, 1, 10, NULL);
    while (GetMessageA(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    show("ticks", ticks);
    show("quit", (int)msg.wParam);
    show("message", (int)msg.message);
    show("alive", IsWindow(h));
    return 0;
}
