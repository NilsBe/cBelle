typedef struct n N;
int main() {
    return sizeof(N);
}
// expect: (3): struct n has no fields here yet (declared ahead: a pointer to it until its fields come)
