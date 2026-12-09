// getchar, putchar and puts of <stdio.h> (lib/include/stdio.h) over the console of the target: get_char and
// put_char of console.c. The names of the parameters begin with sd_: in cBelle a local may not have the name of a
// global of the program that includes this file.

// the next byte of the input, -1 (EOF) at its end
int getchar() {
    return get_char();
}

// the byte sd_c to the output; sd_c
int putchar(int sd_c) {
    put_char(sd_c);
    return sd_c;
}

// the text sd_s and a line end; not negative
int puts(const char *sd_s) {
    println(sd_s);
    return 0;
}
