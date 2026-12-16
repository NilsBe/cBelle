// cBelle: a second DLL for dll_use.c: it wants the same place as dll_test.dll (0x10000000), so Windows moves one of
// them: their base relocations must be right. With resources (an icon as number 7, a manifest of its own, as number 2
// in a DLL): the headers have 0x400 bytes then, the code lies further in the file
#pragma dll
#pragma resource icon 7 "resource_test.ico"
#pragma resource manifest "resource_test.manifest"

int base = 1000;
char *word = "moved";

#pragma export
int __stdcall plus_base(int x) {
    return base + x;
}

#pragma export
char *__stdcall other_word() {
    return word;
}
