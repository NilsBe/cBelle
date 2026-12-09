// The functions of <ctype.h> (lib/include/ctype.h) in cBelle, for the bytes of ASCII (0 to 127; the others, and EOF,
// are none of the classes). The names of the parameters begin with ct_: in cBelle a local may not have the name of a
// global of the program that includes this file.

int isdigit(int ct_c) {
    return ct_c >= '0' && ct_c <= '9';
}

int isupper(int ct_c) {
    return ct_c >= 'A' && ct_c <= 'Z';
}

int islower(int ct_c) {
    return ct_c >= 'a' && ct_c <= 'z';
}

int isalpha(int ct_c) {
    return isupper(ct_c) || islower(ct_c);
}

int isalnum(int ct_c) {
    return isalpha(ct_c) || isdigit(ct_c);
}

int isxdigit(int ct_c) {
    return isdigit(ct_c) || (ct_c >= 'a' && ct_c <= 'f') || (ct_c >= 'A' && ct_c <= 'F');
}

// space, tab, line end, carriage return, vertical tab, form feed
int isspace(int ct_c) {
    return ct_c == ' ' || (ct_c >= 9 && ct_c <= 13);
}

int iscntrl(int ct_c) {
    return (ct_c >= 0 && ct_c < 32) || ct_c == 127;
}

// a byte that shows: the space and what comes after it up to ~
int isprint(int ct_c) {
    return ct_c >= 32 && ct_c < 127;
}

// the same without the space
int isgraph(int ct_c) {
    return ct_c > 32 && ct_c < 127;
}

int ispunct(int ct_c) {
    return isgraph(ct_c) && !isalnum(ct_c);
}

int toupper(int ct_c) {
    if (islower(ct_c))
        return ct_c - 32;
    return ct_c;
}

int tolower(int ct_c) {
    if (isupper(ct_c))
        return ct_c + 32;
    return ct_c;
}
