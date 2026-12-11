// cBelle: a second DLL for dll_use.c: it wants the same place as dll_test.dll (0x10000000), so Windows moves one of
// them: their base relocations must be right
#pragma dll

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
