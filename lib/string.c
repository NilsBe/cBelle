// The functions of <string.h> (lib/include/string.h) in cBelle. cBelle has no void *: the mem functions take and give
// char *. A length is an int (C has size_t), so it compares with an int without a warning. The names of the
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
char *memcpy(char *sg_d, const char *sg_s, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++)
        sg_d[sg_i] = sg_s[sg_i];
    return sg_d;
}

// the same, also where they overlap; sg_d
char *memmove(char *sg_d, const char *sg_s, int sg_n) {
    if (sg_d < sg_s) {
        for (int sg_i = 0; sg_i < sg_n; sg_i++)
            sg_d[sg_i] = sg_s[sg_i];
    } else {
        for (int sg_i = sg_n - 1; sg_i >= 0; sg_i--)
            sg_d[sg_i] = sg_s[sg_i];
    }
    return sg_d;
}

// sg_n bytes at sg_d become sg_c; sg_d
char *memset(char *sg_d, int sg_c, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++)
        sg_d[sg_i] = sg_c;
    return sg_d;
}

// strcmp for sg_n bytes, over a 0 too
int memcmp(const char *sg_a, const char *sg_b, int sg_n) {
    for (int sg_i = 0; sg_i < sg_n; sg_i++) {
        if (sg_a[sg_i] != sg_b[sg_i])
            return sg_a[sg_i] - sg_b[sg_i];
    }
    return 0;
}

// the first byte sg_c in the sg_n bytes at sg_s, 0 if none
char *memchr(const char *sg_s, int sg_c, int sg_n) {
    sg_c = sg_c & 255;
    for (int sg_i = 0; sg_i < sg_n; sg_i++) {
        if (sg_s[sg_i] == sg_c)
            return (char *)(sg_s + sg_i);
    }
    return 0;
}
