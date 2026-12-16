// K&R 4.2: atof returns a double, with sign, fraction and exponent; a function declared before its use
#include <stdio.h>
#include <ctype.h>

double atof(char s[]) {
    double val, power;
    int i, sign, esign, exp;
    for (i = 0; isspace(s[i]); i++)
        ;
    sign = (s[i] == '-') ? -1 : 1;
    if (s[i] == '+' || s[i] == '-')
        i++;
    for (val = 0.0; isdigit(s[i]); i++)
        val = 10.0 * val + (s[i] - '0');
    if (s[i] == '.')
        i++;
    for (power = 1.0; isdigit(s[i]); i++) {
        val = 10.0 * val + (s[i] - '0');
        power *= 10.0;
    }
    val = sign * val / power;
    if (s[i] == 'e' || s[i] == 'E') {
        i++;
        esign = (s[i] == '-') ? -1 : 1;
        if (s[i] == '+' || s[i] == '-')
            i++;
        for (exp = 0; isdigit(s[i]); i++)
            exp = 10 * exp + (s[i] - '0');
        while (exp-- > 0)
            val = esign > 0 ? val * 10.0 : val / 10.0;
    }
    return val;
}

int atoi2(char s[]) {
    double atof(char s[]);
    return (int) atof(s);
}

int main() {
    char *t[] = { "3.25", "  -12.5", "+0.125", "1e3", "2.5E-2", "123.456e+2", "7", ".5" };
    int i;
    for (i = 0; i < 8; i++)
        printf("%-12s %12.6f %d\n", t[i], atof(t[i]), atoi2(t[i]));
    return 0;
}
