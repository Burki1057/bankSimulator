#include <stdio.h>
#include <string.h>

#include "storage.h"

static Bank bank;          
static int failures = 0;

#define CHECK(id, condition)                                  \
    do {                                                      \
        if (condition) {                                      \
            printf("PASS %s\n", id);                          \
        } else {                                              \
            printf("FAIL %s (line %d)\n", id, __LINE__);      \
            failures++;                                       \
        }                                                     \
    } while (0)

int main(void)
{
    Transaction t;
    int i;
    int all_added = 1;
    int in_order = 1;

    memset(&t, 0, sizeof t);
    t.command = CMD_DEPOSIT;
    t.account_id = 1;
    t.amount = 100;

    CHECK("TC-S01", history_add(&bank, &t) && bank.history_count == 1
                    && bank.history[0].account_id == 1
                    && bank.history[0].amount == 100);

    for (i = 2; i <= 40; i++) {
        t.account_id = i;
        if (!history_add(&bank, &t)) {
            all_added = 0;
        }
    }
    for (i = 0; i < (int)bank.history_count; i++) {
        if (bank.history[i].account_id != i + 1) {
            in_order = 0;
        }
    }
    CHECK("TC-S02", all_added && in_order && bank.history_count == 40
                    && bank.history_capacity == 64);

    bank_free(&bank);
    CHECK("TC-S03", bank.history == NULL && bank.history_count == 0
                    && bank.history_capacity == 0);

    bank_free(&bank);
    CHECK("TC-S04", bank.history == NULL && bank.history_count == 0);

    printf("Failures: %d\n", failures);
    bank_free(&bank);
    return failures == 0 ? 0 : 1;
}