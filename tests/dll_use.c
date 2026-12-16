// cBelle: a program that calls dll_test.dll and dll_other.dll (#pragma import, stdcall). check.cmd compares its output
// with dll_use.out.
struct point {
    int x, y;
};

#pragma import msvcrt.dll cdecl
int printf(const char *format, ...);

#pragma import dll_test.dll
int add(int a, int b);
unsigned halve(unsigned u);
char *hello();
char *day(int i);
int length2(struct point *p);
int upper(char *s, char *out);
int next_number();
int call_count();

#pragma import dll_other.dll
int plus_base(int x);
char *other_word();

#pragma import kernel32.dll
unsigned GetModuleHandleA(char *name);
unsigned FindResourceA(unsigned module, unsigned name, unsigned type);
unsigned SizeofResource(unsigned module, unsigned resource);

char buffer[32];

int main() {
    struct point p;
    p.x = 3;
    p.y = 4;
    printf("add(2, 3) = %d\n", add(2, 3));
    printf("halve(0xF0000000) = %u\n", halve(0xF0000000));
    printf("%s, %s %s %s\n", hello(), day(0), day(2), day(5));
    printf("length2(3, 4) = %d\n", length2(&p));
    printf("upper: %d %s\n", upper("cBelle dll", buffer), buffer);
    printf("next_number: %d\n", next_number());
    printf("next_number: %d\n", next_number());
    printf("calls: %d\n", call_count());
    printf("plus_base(5) = %d, %s\n", plus_base(5), other_word());
    // the resources of dll_other.dll: the group of icons 7 (2 images), the manifest 2 (that of a DLL)
    unsigned other = GetModuleHandleA("dll_other.dll");
    printf("resources: icon 7 %u, manifest 2 %d\n", SizeofResource(other, FindResourceA(other, 7, 14)),
           SizeofResource(other, FindResourceA(other, 2, 24)) > 100);
    return 7;
}
