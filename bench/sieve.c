// bytes in memory: the primes below 4 million (the sieve of Eratosthenes), 5 times
int printf(char *format, ...);

enum { LIMIT = 4000000 };

char composite[4000000];

int sieve() {
    for (int i = 0; i < LIMIT; i++)
        composite[i] = 0;
    int count = 0;
    for (int i = 2; i < LIMIT; i++) {
        if (composite[i] == 0) {
            count++;
            for (int j = i + i; j < LIMIT; j += i)
                composite[j] = 1;
        }
    }
    return count;
}

int main() {
    int count = 0;
    for (int r = 0; r < 5; r++)
        count = sieve();
    printf("%d primes below 4000000\n", count);
    return 0;
}
