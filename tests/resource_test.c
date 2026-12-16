// Resources (#pragma resource): an icon file with two images (16x16 red, 32x32 blue, each with a white edge) and the
// manifest of cbelle. The program finds them itself (LoadIconA, FindResourceA) and as the Explorer does, from its
// file (ExtractIconExA); the icon drawn at both sizes shows the right image; the manifest brings the controls of
// today (comctl32.dll version 6 from WinSxS instead of the one in System32). Output resource_test.out, the same on
// every Windows target.
#pragma resource icon "resource_test.ico"
#pragma resource manifest
#include <windows.h>
#include <stdio.h>
#include <string.h>

#pragma import shell32.dll
UINT WINAPI ExtractIconExA(LPCSTR file, int index, HICON *large, HICON *small, UINT count);

// the icon drawn at size n into a picture: the color at its middle and at its edge
COLORREF middle = 0, edge = 0;

// color c is near r, g, b (Windows may round a little when it draws an icon)
int near(COLORREF c, int r, int g, int b) {
    int d[3];
    d[0] = GetRValue(c) - r;
    d[1] = GetGValue(c) - g;
    d[2] = GetBValue(c) - b;
    for (int i = 0; i < 3; i++) {
        if (d[i] < -8 || d[i] > 8) return 0;
    }
    return 1;
}

void draw(HICON icon, int n) {
    HDC screen = GetDC(NULL);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 64, 64);
    HGDIOBJ old = SelectObject(dc, bitmap);
    DrawIconEx(dc, 0, 0, icon, n, n, 0, NULL, DI_NORMAL);
    middle = GetPixel(dc, n / 2, n / 2);
    edge = GetPixel(dc, 0, n / 2);
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(NULL, screen);
}

int main() {
    HMODULE me = GetModuleHandleA(NULL);
    HICON icon = LoadIconA(me, MAKEINTRESOURCE(1));
    printf("icon %d\n", icon != NULL);
    draw(icon, 32);
    printf("32 blue %d white edge %d\n", near(middle, 0, 0, 255), near(edge, 255, 255, 255));
    // LoadIconA takes the image of the size of a big icon (32); the small one by its size
    HICON small = (HICON)LoadImageA(me, MAKEINTRESOURCE(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    draw(small, 16);
    printf("16 red %d white edge %d\n", near(middle, 255, 0, 0), near(edge, 255, 255, 255));
    DestroyIcon(small);

    HRSRC group = FindResourceA(me, MAKEINTRESOURCE(1), RT_GROUP_ICON);
    printf("group %d\n", (int)SizeofResource(me, group));
    HRSRC image = FindResourceA(me, MAKEINTRESOURCE(2), RT_ICON);
    printf("image 2 %d\n", (int)SizeofResource(me, image));

    HRSRC manifest = FindResourceA(me, MAKEINTRESOURCE(1), RT_MANIFEST);
    int size = (int)SizeofResource(me, manifest);
    char *text = (char *)LockResource(LoadResource(me, manifest));
    printf("manifest %d xml %d\n", size > 300, strncmp(text, "<?xml", 5) == 0);

    char name[1024];
    HMODULE comctl = LoadLibraryA("comctl32.dll");
    GetModuleFileNameA(comctl, name, 1024);
    for (int i = 0; name[i] != 0; i++) {
        if (name[i] >= 'A' && name[i] <= 'Z') name[i] += 32;
    }
    printf("comctl32 6 %d\n", strstr(name, "winsxs") != NULL);

    GetModuleFileNameA(NULL, name, 1024);
    HICON large = NULL;
    printf("icons in the file %d\n", (int)ExtractIconExA(name, -1, NULL, NULL, 0));
    printf("extracted %d\n", (int)ExtractIconExA(name, 0, &large, NULL, 1));
    draw(large, 32);
    printf("extracted blue %d\n", near(middle, 0, 0, 255));
    DestroyIcon(large);
    return 0;
}
