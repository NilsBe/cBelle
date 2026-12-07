enum { A = 2 };
int main() {
    int x = 1;
    switch (x) {
    case 2:
        break;
    case A:
        break;
    }
    return 0;
}
// expect: (7): case 2 is there twice
