#pragma target linux-x64
int main() {
    int x = 1;
    int *p = &x;
    return p[0];
}
// expect: (4): x: & of a local is not there yet on this target (its stack lies above 4 GB): a global or malloc
