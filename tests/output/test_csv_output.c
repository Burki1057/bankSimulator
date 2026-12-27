#include <stdio.h>
#include <string.h>

#include "accounts.h"
#include "storage.h"

#define DATA "../../tests/output/"

static Bank bank;
static int failures;

static void check(const char *id, int passed)
{
    printf("%s %s\n", passed ? "PASS" : "FAIL", id);
    if (!passed) {
        failures++;
    }
}

static int same_file(const char *actual_path, const char *expected_path)
{
    FILE *actual = fopen(actual_path, "r");
    FILE *expected = fopen(expected_path, "r");
    int same = actual != NULL && expected != NULL;
    int line = 1;

    while (same) {
        int a = fgetc(actual);
        int e = fgetc(expected);

        if (a != e) {
            printf("  %s differs at line %d\n", actual_path, line);
            same = 0;
        } else if (a == EOF) {
            break;
        } else if (a == '\n') {
            line++;
        }
    }
    if (actual != NULL) {
        fclose(actual);
    }
    if (expected != NULL) {
        fclose(expected);
    }
    return same;
}

int main(void)
{
    Session admin = {0};

    admin.role = ROLE_ADMIN;

    check("TC-CSV01 load input",
          storage_load_accounts(&bank, DATA "input_accounts.csv", NULL)
              == STORAGE_OK);
    check("TC-CSV02 admin commands",
          account_changeplan(&bank, &admin, 1, "Ahmet") == ACC_OK
          && account_disable(&bank, &admin, 2, "Ayse") == ACC_OK
          && account_create(&bank, &admin, 3, "Can", 10000L) == ACC_OK);
    check("TC-CSV03 repeated changeplan rejected",
          account_changeplan(&bank, &admin, 1, "Ahmet")
              == ACC_ERR_ALREADY_NP);
    check("TC-CSV04 save session",
          storage_save_session(&bank, "actual_accounts.csv",
                               "actual_transactions.csv") == STORAGE_OK);
    check("TC-CSV05 accounts.csv content",
          same_file("actual_accounts.csv", DATA "expected_accounts.csv"));
    check("TC-CSV06 transactions.csv content",
          same_file("actual_transactions.csv",
                    DATA "expected_transactions.csv"));

    bank_free(&bank);
    printf("Failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
