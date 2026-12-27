#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "validate.h"
#include "money.h"

static void test_account_id(void) {
    assert(valid_account_id("00001") == 1);
    assert(valid_account_id("99999") == 1);

    assert(valid_account_id("") == 0);
    assert(valid_account_id("00000") == 0);
    assert(valid_account_id("1234") == 0);
    assert(valid_account_id("123456") == 0);
    assert(valid_account_id("12X45") == 0);
    assert(valid_account_id(NULL) == 0);
}

static void test_owner(void) {
    assert(valid_owner("A") == 1);
    assert(valid_owner("Ali Veli") == 1);
    assert(valid_owner("abcdefghijklmnopqrst") == 1);    // 20 karakter

    assert(valid_owner("") == 0);
    assert(valid_owner("   ") == 0);
    assert(valid_owner("\t") == 0);
    assert(valid_owner("\t  ") == 0);
    assert(valid_owner("abcdefghijklmnopqrstu") == 0);   // 21 karakter
    assert(valid_owner("Ali,Veli") == 0);
    assert(valid_owner("Ali\"Veli") == 0);
    assert(valid_owner("Ali\nVeli") == 0);
    assert(valid_owner("Ali\rVeli") == 0);
    assert(valid_owner(NULL) == 0);
}

static void test_company(void) {
    assert(valid_company("EC") == 1);
    assert(valid_company("CQ") == 1);
    assert(valid_company("FI") == 1);

    assert(valid_company("ec") == 0);
    assert(valid_company("XX") == 0);
    assert(valid_company("EC ") == 0);
    assert(valid_company("") == 0);
    assert(valid_company(NULL) == 0);
}
static void test_money(void) {
    long kurus;
    char buf[32];


    kurus = -1;
    assert(parse_amount("0", &kurus) == 1 && kurus == 0);
    kurus = -1;
    assert(parse_amount("0.00", &kurus) == 1 && kurus == 0);
    kurus = -1;
    assert(parse_amount("100", &kurus) == 1 && kurus == 10000);
    kurus = -1;
    assert(parse_amount("100.5", &kurus) == 1 && kurus == 10050);
    kurus = -1;
    assert(parse_amount("100.05", &kurus) == 1 && kurus == 10005);
    kurus = -1;
    assert(parse_amount("99999.99", &kurus) == 1 && kurus == 9999999L);

    
    const char *invalid[] = {"", "abc", "-5.00", "+5.00", ".50", "100.", "100.123", "42949683"};
    for (int i = 0; i < 8; i++) {
        kurus = -1;
        assert(parse_amount(invalid[i], &kurus) == 0);
        assert(kurus == -1);
    }

    assert(parse_amount(NULL, &kurus) == 0);
    assert(parse_amount("10", NULL) == 0);

   
    format_money(150005, buf);
    assert(strcmp(buf, "1500.05") == 0);
    format_money(0, buf);
    assert(strcmp(buf, "0.00") == 0);
}

 

int main(void) {
    test_account_id();
    test_owner();
    test_company();
    test_money();
  
    assert(valid_account_id("00002"));
    assert(valid_account_id("99998"));
    assert(valid_account_id("99999"));
    assert(!valid_account_id("100000"));

   
    assert(valid_owner("A"));
    assert(valid_owner("Al"));
    assert(valid_owner("abcdefghijklmnopqrs"));   // 19 karakter
    assert(!valid_owner("Ali\"Veli"));
    assert(!valid_owner("Ali\nVeli"));


    assert(!valid_company("XX"));
    assert(!valid_company(""));


    long kurus = -1;

    assert(parse_amount(NULL, &kurus) == 0);
    assert(parse_amount("10", NULL) == 0);
    assert(parse_amount("", &kurus) == 0);
    assert(parse_amount("-1", &kurus) == 0);
    assert(parse_amount("abc", &kurus) == 0);
    assert(parse_amount("12.", &kurus) == 0);
    assert(parse_amount("12.a", &kurus) == 0);
    assert(parse_amount("12.345", &kurus) == 0);
    assert(parse_amount("12.3x", &kurus) == 0);
    assert(parse_amount("12a", &kurus) == 0);

  
    assert(parse_amount("12", &kurus) == 1 && kurus == 1200L);
    assert(parse_amount("12.5", &kurus) == 1 && kurus == 1250L);
    assert(parse_amount("12.50", &kurus) == 1 && kurus == 1250L);
    assert(parse_amount("0.05", &kurus) == 1 && kurus == 5L);


    assert(parse_amount("0", &kurus) == 1 && kurus == 0L);
    assert(parse_amount("0.00", &kurus) == 1 && kurus == 0L);
    assert(parse_amount("0.01", &kurus) == 1 && kurus == 1L);
    assert(parse_amount("99999", &kurus) == 1 && kurus == 9999900L);
    assert(parse_amount("99999.99", &kurus) == 1 && kurus == 9999999L);
    assert(parse_amount("100000", &kurus) == 0);
  
    printf("Tum testler gecti\n");
    return 0;
}