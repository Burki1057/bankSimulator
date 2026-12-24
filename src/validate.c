#include <string.h>
#include "validate.h"

int valid_account_id(const char *s) {
    if (!s) return 0;
    if (strlen(s) != 5)return 0;
    for (int i = 0; i < 5; i++)
        if (s[i] < '0' || s[i] > '9') return 0;
    return strcmp(s, "00000") != 0;
}

int valid_owner(const char *s) {
    if (!s) return 0;
    int len = 0, nonspace = 0;
    for (int i = 0; s[i] != '\0'; i++) {
        if (s[i] == ',' || s[i] == '"' || s[i] == '\n' || s[i] == '\r')
            return 0;
        
        if (((unsigned char)s[i] & 0xC0) != 0x80) len++;
        if (s[i] != ' ' && s[i] != '\t') nonspace = 1;
    }
    return nonspace && len <= 20;
}

int valid_company(const char *s) {
    if (!s) return 0;
    return strcmp(s, "EC") == 0 || strcmp(s, "CQ") == 0 || strcmp(s, "FI") == 0;
}