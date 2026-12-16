// The functions of <string.h> (lib/include/string.h) in cBelle. A length is an int (C has size_t), so it compares with an int without a warning. The names of the
// parameters and locals begin with sg_: in cBelle a local may not have the name of a global of the program that
// includes this file.

// the bytes of sg_s up to its 0
int strlen(const char *sg_s) {
    int sg_n = 0;
    while (sg_s[sg_n] != 0)
        sg_n++;
    return sg_n;
}

// sg_s with its 0 to sg_d; sg_d
char *strcpy(char *sg_d, const char *sg_s) {
    int sg_i = 0;
    while (sg_s[sg_i] != 0) {
        sg_d[sg_i] = sg_s[sg_i];
        sg_i++;
    }
    sg_d[sg_i] = 0;
    return sg_d;
}

// sg_n bytes to sg_d: those of sg_s up to its 0, zeros after it (no 0 at the end if sg_s is as long); sg_d
char *strncpy(char *sg_d, const char *sg_s, int sg_n) {
    int sg_i = 0;
    while (sg_i < sg_n && sg_s[sg_i] != 0) {
        sg_d[sg_i] = sg_s[sg_i];
        sg_i++;
    }
    while (sg_i < sg_n) {
        sg_d[sg_i] = 0;
        sg_i++;
    }
    return sg_d;
}

// sg_s behind the text of sg_d; sg_d
char *strcat(char *sg_d, const char *sg_s) {
    strcpy(sg_d + strlen(sg_d), sg_s);
    return sg_d;
}

// at most sg_n bytes of sg_s and a 0 behind the text of sg_d; sg_d
char *strncat(char *sg_d, const char *sg_s, int sg_n) {
    char *sg_e = sg_d + strlen(sg_d);
    int sg_i = 0;
    while (sg_i < sg_n && sg_s[sg_i] != 0) {
        sg_e[sg_i] = sg_s[sg_i];
        sg_i++;
    }
    sg_e[sg_i] = 0;
    return sg_d;
}

// below 0, 0 or above 0: sg_a comes before sg_b, they are the same, or after it (by the bytes, 0 to 255)
int strcmp(const char *sg_a, const char *sg_b) {
    int sg_i = 0;
    while (sg_a[sg_i] != 0 && sg_a[sg_i] == sg_b[sg_i])
        sg_i++;
    return sg_a[sg_i] - sg_b[sg_i];
}

// the same for at most sg_n bytes
int strncmp(const char *sg_a, const char *sg_b, int sg_n) {
    int sg_i = 0;
    if (sg_n <= 0)
        return 0;
    while (sg_i < sg_n - 1 && sg_a[sg_i] != 0 && sg_a[sg_i] == sg_b[sg_i])
        sg_i++;
    return sg_a[sg_i] - sg_b[sg_i];
}

// the first byte sg_c in sg_s (also its 0), 0 if none
char *strchr(const char *sg_s, int sg_c) {
    sg_c = sg_c & 255;
    while (1) {
        if (*sg_s == sg_c)
            return (char *)sg_s;
        if (*sg_s == 0)
            return 0;
        sg_s++;
    }
    return 0;
}

// the last byte sg_c in sg_s (also its 0), 0 if none
char *strrchr(const char *sg_s, int sg_c) {
    char *sg_last = 0;
    sg_c = sg_c & 255;
    while (1) {
        if (*sg_s == sg_c)
            sg_last = (char *)sg_s;
        if (*sg_s == 0)
            return sg_last;
        sg_s++;
    }
    return 0;
}

// the first place of the text sg_t in sg_s, 0 if it is not there (sg_s itself for an empty sg_t)
char *strstr(const char *sg_s, const char *sg_t) {
    int sg_n = strlen(sg_t);
    while (1) {
        if (strncmp(sg_s, sg_t, sg_n) == 0)
            return (char *)sg_s;
        if (*sg_s == 0)
            return 0;
        sg_s++;
    }
    return 0;
}

// sg_n bytes of sg_s to sg_d (they may not overlap); sg_d
void *memcpy(void *sg_d, const void *sg_s, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++)
        ((char *)sg_d)[sg_i] = ((const char *)sg_s)[sg_i];
    return sg_d;
}

// the same, also where they overlap; sg_d
void *memmove(void *sg_d, const void *sg_s, int sg_n) {
    if ((char *)sg_d < (const char *)sg_s) {
        for (int sg_i = 0; sg_i < sg_n; sg_i++)
            ((char *)sg_d)[sg_i] = ((const char *)sg_s)[sg_i];
    } else {
        for (int sg_i = sg_n - 1; sg_i >= 0; sg_i--)
            ((char *)sg_d)[sg_i] = ((const char *)sg_s)[sg_i];
    }
    return sg_d;
}

// sg_n bytes at sg_d become sg_c; sg_d
void *memset(void *sg_d, int sg_c, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++)
        ((char *)sg_d)[sg_i] = sg_c;
    return sg_d;
}

// strcmp for sg_n bytes, over a 0 too
int memcmp(const void *sg_a, const void *sg_b, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++) {
        if (((const char *)sg_a)[sg_i] != ((const char *)sg_b)[sg_i])
            return ((const char *)sg_a)[sg_i] - ((const char *)sg_b)[sg_i];
    }
    return 0;
}

// the first byte sg_c in the sg_n bytes at sg_s, 0 if none
void *memchr(const void *sg_s, int sg_c, int sg_n) {
    sg_c = sg_c & 255;
    for (int sg_i = 0; sg_i < sg_n; sg_i++) {
        if (((const char *)sg_s)[sg_i] == sg_c)
            return (char *)sg_s + sg_i;
    }
    return 0;
}

// ---------- the functions of POSIX and Windows for texts ----------

// the letters A to Z of sg_s as a to z, in place: sg_s (strlwr of Windows)
char *strlwr(char *sg_s) {
    for (char *sg_p = sg_s; *sg_p != 0; sg_p++) {
        if (*sg_p >= 'A' && *sg_p <= 'Z') *sg_p = *sg_p + 32;
    }
    return sg_s;
}

// the letters a to z of sg_s as A to Z, in place: sg_s (strupr of Windows)
char *strupr(char *sg_s) {
    for (char *sg_p = sg_s; *sg_p != 0; sg_p++) {
        if (*sg_p >= 'a' && *sg_p <= 'z') *sg_p = *sg_p - 32;
    }
    return sg_s;
}

// the byte sg_c as a small letter if it is a capital one (A to Z)
int sg_lower(int sg_c) {
    if (sg_c >= 'A' && sg_c <= 'Z') return sg_c + 32;
    return sg_c;
}

// strncmp without a difference between capital and small letters (A to Z), for at most sg_n bytes
int strncasecmp(const char *sg_a, const char *sg_b, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++) {
        int sg_x = sg_lower(sg_a[sg_i]), sg_y = sg_lower(sg_b[sg_i]);
        if (sg_x != sg_y) return sg_x - sg_y;
        if (sg_x == 0) return 0;
    }
    return 0;
}

// strcmp without a difference between capital and small letters (A to Z)
int strcasecmp(const char *sg_a, const char *sg_b) {
    return strncasecmp(sg_a, sg_b, 0x7FFFFFFF);
}

// the names of Windows for the two
int stricmp(const char *sg_a, const char *sg_b) {
    return strncasecmp(sg_a, sg_b, 0x7FFFFFFF);
}

int strnicmp(const char *sg_a, const char *sg_b, int sg_n) {
    return strncasecmp(sg_a, sg_b, sg_n);
}

// the text of the error number sg_e (errno), those of the C library of Linux
char *strerror(int sg_e) {
    switch (sg_e) {
    case 0: return "Success";
    case 1: return "Operation not permitted";
    case 2: return "No such file or directory";
    case 4: return "Interrupted system call";
    case 5: return "Input/output error";
    case 9: return "Bad file descriptor";
    case 11: return "Resource temporarily unavailable";
    case 12: return "Cannot allocate memory";
    case 13: return "Permission denied";
    case 17: return "File exists";
    case 20: return "Not a directory";
    case 21: return "Is a directory";
    case 22: return "Invalid argument";
    case 24: return "Too many open files";
    case 28: return "No space left on device";
    case 29: return "Illegal seek";
    case 33: return "Numerical argument out of domain";
    case 34: return "Numerical result out of range";
    }
    return "Unknown error";
}

// the length of the start of sg_s made only of bytes of sg_set
int strspn(const char *sg_s, const char *sg_set) {
    int sg_n = 0;
    while (sg_s[sg_n] != 0 && strchr(sg_set, sg_s[sg_n])) sg_n++;
    return sg_n;
}

// the length of the start of sg_s without a byte of sg_set
int strcspn(const char *sg_s, const char *sg_set) {
    int sg_n = 0;
    while (sg_s[sg_n] != 0 && !strchr(sg_set, sg_s[sg_n])) sg_n++;
    return sg_n;
}

// the first byte of sg_s that is in sg_set, NULL if there is none
char *strpbrk(const char *sg_s, const char *sg_set) {
    sg_s += strcspn(sg_s, sg_set);
    if (*sg_s == 0) return 0;
    return (char *)sg_s;
}

// The next word of sg_s (NULL: of the string of the call before) between bytes of sg_set: a 0 behind it in the string
// (the string is changed), NULL when there is none left
char *strtok(char *sg_s, const char *sg_set) {
    static char *sg_next = 0;
    if (sg_s == 0) sg_s = sg_next;
    if (sg_s == 0) return 0;
    sg_s += strspn(sg_s, sg_set);
    if (*sg_s == 0) {
        sg_next = 0;
        return 0;
    }
    char *sg_end = sg_s + strcspn(sg_s, sg_set);
    if (*sg_end != 0) {
        *sg_end = 0;
        sg_next = sg_end + 1;
    } else sg_next = 0;
    return sg_s;
}
