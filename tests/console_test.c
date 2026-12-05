// cBelle: the console functions of lib\console.c. check.cmd: cbelle console_test.c -I lib, run with the argument
// "one two"; the output is compared with console_test.out.
#include "console.c"

char text[8];

int main() {
    println("console");
    print_int(console_version());
    put_char(' ');
    print_int(-2147483647 - 1);
    put_char(' ');
    print_int(0);
    put_char(' ');
    print_byte(0xA5);
    println("");
    text[0] = 2;
    text[1] = 0x12;
    text[2] = 0x34;
    text[3] = 0xC0;
    text[4] = 0xA8;
    text[5] = 0xFF;
    print_mac(text);
    put_char(' ');
    print_ip(text + 2);
    println("");
    // strings one behind the other are one string, as in C (a long text over lines)
    println("one "
            "string "   // a comment between them
            "of three");
    print("args: ");
    println(args());
    print_int(file_write("console_test.tmp", "hello file", 10));
    put_char(' ');
    print_int(file_size("console_test.tmp"));
    put_char(' ');
    print_int(file_read("console_test.tmp", text, 6, 4));
    text[4] = 0;
    put_char(' ');
    println(text);
    print_int(file_size("no such file"));
    put_char(' ');
    print_int(flash_read(0, text, 4));
    put_char(' ');
    print_int(millis() != 0);
    println("");
    exit(3);
    return 0;
}
