// K&R 8.2: copy the input to the output with the system calls read and write
#include <unistd.h>

#define BUFSIZE 16   /* small, so that the copy takes several turns */

int main() {
    char buf[BUFSIZE];
    int n, turns = 0;

    while ((n = read(0, buf, BUFSIZE)) > 0) {
        write(1, buf, n);
        turns++;
    }
    write(1, "--\n", 3);
    return 0;
}
