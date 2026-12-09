void f() {
end:
    ;
}

int main() {
    goto end;
    return 0;
}
// expect: (7): end: goto to a label the function has not
