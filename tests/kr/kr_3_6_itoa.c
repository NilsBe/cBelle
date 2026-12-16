// K&R 3.6: itoa with a do-while loop, so that 0 gives one digit; then the number in another base
#include <stdio.h>
#include <string.h>

void reverse(char s[]) {
    int c, i, j;
    for (i = 0, j = strlen(s) - 1; i < j; i++, j--) {
        c = s[i], s[i] = s[j], s[j] = c;
    }
}

void itoa(int n, char s[]) {
    int i, sign;
    if ((sign = n) < 0)
        n = -n;
    i = 0;
    do {
        s[i++] = n % 10 + '0';
    } while ((n /= 10) > 0);
    if (sign < 0)
        s[i++] = '-';
    s[i] = '\0';
    reverse(s);
}

void itob(unsigned n, char s[], int b) {
    int i = 0, d;
    do {
        d = n % b;
        s[i++] = d < 10 ? d + '0' : d - 10 + 'a';
    } while ((n /= b) != 0);
    s[i] = '\0';
    reverse(s);
}

int main() {
    int nums[] = { 0, 7, -7, 12345, -98760, 2147483647 };
    char buf[40];
    int i;
    for (i = 0; i < 6; i++) {
        itoa(nums[i], buf);
        printf("%s", buf);
        itob(nums[i], buf, 16);
        printf(" hex %s", buf);
        itob(nums[i], buf, 2);
        printf(" bin %s\n", buf);
    }
    return 0;
}
