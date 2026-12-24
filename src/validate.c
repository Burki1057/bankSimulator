#include <string.h>
#include "validate.h"

// Hesap no: tam 5 rakam, 00000 olamaz
int valid_account_id(const char *s) {
    if (strlen(s) != 5) return 0;
    for (int i = 0; i < 5; i++)
        if (s[i] < '0' || s[i] > '9') return 0;
    return strcmp(s, "00000") != 0;
}

// Isim: 1-20 karakter, en az biri bosluk degil, virgul ve tirnak yok
int valid_owner(const char *s) {
    int len = 0, nonspace = 0;
    for (int i = 0; s[i] != '\0'; i++) {
        if (s[i] == ',' || s[i] == '"' || s[i] == '\n' || s[i] == '\r')
            return 0;
        // Turkce harfler 2 byte yer kaplar ama 1 karakter sayilir
        if (((unsigned char)s[i] & 0xC0) != 0x80) len++;
        if (s[i] != ' ') nonspace = 1;
    }
    return nonspace && len <= 20;
}

// Sirket kodu: EC, CQ veya FI
int valid_company(const char *s) {
    return strcmp(s, "EC") == 0 || strcmp(s, "CQ") == 0 || strcmp(s, "FI") == 0;
}