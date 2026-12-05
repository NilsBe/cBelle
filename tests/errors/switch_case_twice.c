int main() {
    int x = 1;
    switch (x) {
    case 1:
        x = 2;
        break;
    case 2 - 1:
        x = 3;
    }
    return x;
}
// expect: (7): case 1 is there twice
