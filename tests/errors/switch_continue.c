int main() {
    int x = 1;
    switch (x) {
    case 1:
        continue;
    }
    return x;
}
// expect: (5): continue outside a loop
