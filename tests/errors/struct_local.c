#pragma target macos-arm64
struct p {
    int x;
    struct p *next;
};
int main() {
    struct p v;
    return 0;
}
// expect: (7): v: a local array or struct is not there yet on this target (its stack lies above 4 GB): a global or malloc
