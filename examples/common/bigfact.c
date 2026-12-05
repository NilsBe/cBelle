// 100! exactly: 158 digits, far more than an int holds. The number is an array of "digits" in base 10000 (four
// decimal digits each, the lowest first), multiplied by 2, 3 .. 100 the way one multiplies on paper, with a carry.
// The digits are printed 50 to a line.
// expect-output: 100! =
// expect-output: 93326215443944152681699238856266700490715968264381
// expect-output: 62146859296389521759999322991560894146397615651828
// expect-output: 62536979208272237582511852109168640000000000000000
// expect-output: 00000000
// expect-output: 158 digits, their sum 648
#include "console.c"

enum { BASE = 10000, ROOM = 50 };

int big[50];        // the number, four digits in each element, the lowest first
int used = 1;       // the elements in use

void multiply(int k) {
    int carry = 0;
    for (int i = 0; i < used; i++) {
        int v = big[i] * k + carry;
        big[i] = v % BASE;
        carry = v / BASE;
    }
    while (carry > 0) {
        big[used] = carry % BASE;
        carry = carry / BASE;
        used++;
    }
}

int digits = 0, digit_sum = 0;

// the four digits of v, the leading zeros only when pad is set
void print_group(int v, int pad) {
    int div = 1000;
    while (div > 0) {
        int d = v / div % 10;
        if (pad != 0 || d != 0 || div == 1) {
            put_char('0' + d);
            digits++;
            digit_sum += d;
            pad = 1;
            if (digits % 50 == 0)
                println("");
        }
        div = div / 10;
    }
}

int main() {
    big[0] = 1;
    for (int k = 2; k <= 100; k++)
        multiply(k);
    println("100! =");
    print_group(big[used - 1], 0);
    for (int i = used - 2; i >= 0; i--)
        print_group(big[i], 1);
    if (digits % 50 != 0)
        println("");
    print_int(digits);
    print(" digits, their sum ");
    print_int(digit_sum);
    println("");
    return 0;
}
