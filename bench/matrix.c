// multiplications: two 300 x 300 matrices of int multiplied
int printf(char *format, ...);

enum { N = 300 };

int ma[90000];
int mb[90000];
int mc[90000];

int main() {
    for (int i = 0; i < N * N; i++) {
        ma[i] = i % 7 - 3;
        mb[i] = i % 5 - 2;
    }
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            int s = 0;
            for (int k = 0; k < N; k++)
                s += ma[i * N + k] * mb[k * N + j];
            mc[i * N + j] = s;
        }
    }
    int sum = 0;
    for (int i = 0; i < N * N; i++)
        sum += mc[i];
    printf("sum %d, corner %d\n", sum, mc[N * N - 1]);
    return 0;
}
