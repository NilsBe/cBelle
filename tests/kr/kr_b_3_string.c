// K&R B3: the functions of <string.h>: search (strchr, strrchr, strspn, strcspn, strpbrk, strstr), strtok, mem*
#include <stdio.h>
#include <string.h>

int main() {
    char s[] = "the quick brown fox jumps over the lazy dog";
    char buf[64], line[64];
    char *p, *tok;
    int n;

    printf("strchr q: %s\n", strchr(s, 'q'));
    printf("strrchr t: %s\n", strrchr(s, 't'));
    printf("strchr nul: %d\n", strchr(s, '\0') == s + strlen(s));
    printf("strspn: %d %d\n", (int) strspn(s, "the "), (int) strspn("123abc", "0123456789"));
    printf("strcspn: %d %d\n", (int) strcspn(s, "xyz"), (int) strcspn("abc", "q"));
    p = strpbrk(s, "aeiou");
    printf("strpbrk vowel at %d: %s\n", (int) (p - s), p);
    printf("strpbrk none: %d\n", strpbrk("xyz", "abc") == NULL);
    printf("strstr: %s\n", strstr(s, "fox"));
    printf("strstr second the: %s\n", strstr(s + 1, "the"));
    printf("strstr empty: %d, missing: %d\n", strstr(s, "") == s, strstr(s, "cat") == NULL);

    /* strtok splits a copy into tokens, with changing separators */
    strcpy(line, "  alpha, beta;;gamma ,delta  ");
    n = 0;
    for (tok = strtok(line, " ,;"); tok != NULL; tok = strtok(NULL, " ,;"))
        printf("token %d: [%s]\n", ++n, tok);
    strcpy(line, "key=value=more");
    tok = strtok(line, "=");
    printf("first [%s] rest [%s]\n", tok, strtok(NULL, ""));

    /* memcpy, memmove with overlapping areas, memcmp, memchr, memset */
    strcpy(buf, "0123456789");
    memmove(buf + 2, buf, 5);
    printf("memmove right: %s\n", buf);
    strcpy(buf, "0123456789");
    memmove(buf, buf + 3, 7);
    printf("memmove left: %s\n", buf);
    memcpy(buf, "ABCDEF", 3);
    printf("memcpy: %s\n", buf);
    memset(buf + 3, '*', 4);
    printf("memset: %s\n", buf);
    printf("memcmp: %d %d %d\n", memcmp("abc", "abd", 2) == 0, memcmp("abc", "abd", 3) < 0, memcmp("b", "a", 1) > 0);
    p = (char *) memchr(s, 'z', sizeof s);
    printf("memchr: %s\n", p);
    printf("memchr none: %d\n", memchr(s, 'Q', sizeof s) == NULL);
    printf("strerror non-empty: %d\n", strlen(strerror(0)) > 0);
    return 0;
}
