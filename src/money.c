#include <stdio.h>
#include "money.h"

static int is_digit(char c) { return c >= '0' && c <= '9'; }

int parse_amount(const char *s, long *kurus) {
    long lira = 0, kr = 0;
    int i = 0;
    if (!s || !kurus) return 0;
    if (!is_digit(s[0])) return 0;
    while (is_digit(s[i])) {
        lira = lira * 10 + (s[i] - '0');
        if (lira > 99999L) return 0;
        i++;
    }
    if (s[i] == '.') {
        i++;
        if (!is_digit(s[i])) return 0;
        kr = (s[i++] - '0') * 10;
        if (is_digit(s[i])) kr += s[i++] - '0';
    }
    if (s[i] != '\0') return 0;
    *kurus = lira * 100 + kr;
    return 1;
}

void format_money(long kurus, char *buf) {
    sprintf(buf, "%ld.%02ld", kurus / 100, kurus % 100);
}