#pragma target wasm32-wasi
// a function of WASI (an import) takes no double: wasm passes it as an f64, cbelle has its bits
double scale(double x);
int main() {
    double d = scale(2.0);
    return 0;
}
// expect: (5): float, double: not for an import of WebAssembly
