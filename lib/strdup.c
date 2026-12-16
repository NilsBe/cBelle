// strdup and strndup of <string.h> (lib/include/string.h) in cBelle: a copy of a text in memory of malloc, so only
// where the target has malloc (the PC and WebAssembly). The names of the parameters begin with sg_, as in string.c.

// a copy of sg_s with its 0 in new memory (free gives it back): NULL if there is none
char *strdup(const char *sg_s) {
    int sg_n = strlen(sg_s);
    char *sg_d = (char *)malloc(sg_n + 1);
    if (sg_d != 0) memcpy(sg_d, sg_s, sg_n + 1);
    return sg_d;
}

// a copy of at most sg_n bytes of sg_s and a 0 behind them in new memory: NULL if there is none
char *strndup(const char *sg_s, int sg_n) {
    int sg_len = 0;
    while (sg_len < sg_n && sg_s[sg_len] != 0) sg_len++;
    char *sg_d = (char *)malloc(sg_len + 1);
    if (sg_d != 0) {
        memcpy(sg_d, sg_s, sg_len);
        sg_d[sg_len] = 0;
    }
    return sg_d;
}
