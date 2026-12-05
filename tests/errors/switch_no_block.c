int main() {
    int x = 1;
    switch (x)
    case 1:
        x = 2;
    return x;
}
// expect: (4): "{" expected: switch (e) { case 1: ... }
