typedef int (__stdcall f)(int);
int main() {
    return 0;
}
// expect: (1): __stdcall in brackets stands in front of the *: LRESULT (__stdcall *f)(...)
