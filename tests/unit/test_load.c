#include <stdio.h>
#include <string.h>

#include "storage.h"

#define TMP "test_tmp.csv"
#define HEADER "account_id,owner,status,balance,plan,transaction_count\n"

static Bank bank;
static int failures = 0;

static void check(const char *id, int condition)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", id);
    failures += !condition;
}

static StorageStatus load(const char *content, size_t *line)
{
    FILE *file = fopen(TMP, "wb");

    if (file != NULL) {
        fputs(content, file);
        fclose(file);
    }
    memset(&bank, 0, sizeof bank);
    return storage_load_accounts(&bank, TMP, line);
}

static void reject(const char *id, const char *content, size_t bad_line)
{
    size_t line = 0;
    StorageStatus status = load(content, &line);

    check(id, status == STORAGE_FORMAT_ERROR && line == bad_line
              && bank.account_count == 0);
}

int main(void)
{
    size_t line = 0;
    char content[600];
    char big[301];

    check("TC-L01", load(HEADER "00001,Ahmet,A,1500.00,SP,0\n"
                         "00003,Ayse,D,50.00,NP,2\n", &line) == STORAGE_OK
          && bank.account_count == 2 && bank.accounts[0].id == 1
          && strcmp(bank.accounts[0].owner, "Ahmet") == 0
          && bank.accounts[0].balance == 150000
          && bank.accounts[1].status == ACCOUNT_DISABLED
          && bank.accounts[1].plan == PLAN_NP
          && bank.accounts[1].transaction_count == 2);
    check("TC-L02", load(HEADER, &line) == STORAGE_OK
          && bank.account_count == 0);
    check("TC-L03", load("\xEF\xBB\xBF"
          "account_id,owner,status,balance,plan,transaction_count\r\n"
          "99999,Ali Can,A,99999.99,SP,0", &line) == STORAGE_OK
          && bank.accounts[0].balance == BALANCE_MAX);

    remove(TMP);
    check("TC-L04", storage_load_accounts(&bank, TMP, &line)
          == STORAGE_OPEN_ERROR && line == 0);

    reject("TC-L05", "", 1);
    reject("TC-L06", "id,owner\n", 1);
    reject("TC-L07", HEADER "00001,Ahmet,A,1.00,SP\n", 2);
    reject("TC-L08", HEADER "00001,Ahmet,A,1.00,SP,0,x\n", 2);
    reject("TC-L09", HEADER "00000,Ahmet,A,1.00,SP,0\n", 2);
    reject("TC-L10", HEADER "00001,   ,A,1.00,SP,0\n", 2);
    reject("TC-L11", HEADER "00001,Ahmet,X,1.00,SP,0\n", 2);
    reject("TC-L12", HEADER "00001,Ahmet,A,1.5,SP,0\n", 2);
    reject("TC-L13", HEADER "00001,Ahmet,A,100000.00,SP,0\n", 2);
    reject("TC-L14", HEADER "00001,Ahmet,A,42949683.00,SP,0\n", 2);
    reject("TC-L15", HEADER "00001,Ahmet,A,1.00,XP,0\n", 2);
    reject("TC-L16", HEADER "00001,Ahmet,A,1.00,SP,-1\n", 2);
    reject("TC-L17", HEADER "00001,Ahmet,A,1.00,SP,99999999999999999999\n", 2);
    reject("TC-L18", HEADER "00001,Ahmet,A,1.00,SP,0\n"
                     "00001,Ayse,A,1.00,SP,0\n", 3);
    reject("TC-L19", HEADER "00001,Ahmet,A,1.00,SP,0\n\n", 3);

    memset(big, 'A', 300);
    big[300] = '\0';
    snprintf(content, sizeof content, HEADER "00001,%s,A,1.00,SP,0\n", big);
    reject("TC-L20", content, 2);

    memset(big, 0x80, 81);
    big[0] = 'A';
    big[81] = '\0';
    snprintf(content, sizeof content, HEADER "00001,%s,A,1.00,SP,0\n", big);
    reject("TC-L21", content, 2);

    check("TC-L22", load(HEADER "00001,Ahmet,A,1.00,SP,0\n", &line) == STORAGE_OK
          && storage_load_accounts(&bank, TMP, &line) == STORAGE_OK
          && bank.account_count == 1);

        reject("TC-L23", HEADER "00001,Ahmet,A,1500,SP,0\n", 2);
    reject("TC-L24", HEADER "00001,Ahmet,A,1.x0,SP,0\n", 2);
    reject("TC-L25", HEADER "00001,Ahmet,A,1.000,SP,0\n", 2);
    reject("TC-L26", HEADER "00001,Ahmet,A,1.00,SP,5x\n", 2);

    {
        static const char data[] = HEADER "00001,Ah\0met,A,1.00,SP,0\n";
        FILE *file = fopen(TMP, "wb");

        if (file != NULL) {
            fwrite(data, 1, sizeof data - 1, file);
            fclose(file);
        }
        memset(&bank, 0, sizeof bank);
        check("TC-L27", storage_load_accounts(&bank, TMP, &line)
              == STORAGE_FORMAT_ERROR && line == 2);
    }

    check("TC-L28", load("wrong\n", &line) == STORAGE_FORMAT_ERROR
          && storage_load_accounts(&bank, TMP, NULL) == STORAGE_FORMAT_ERROR);
          
    {
        static const char data[] = HEADER "00001,Ahmet,A,1.00,SP,0\0junk\n";
        FILE *file = fopen(TMP, "wb");

        if (file != NULL) {
            fwrite(data, 1, sizeof data - 1, file);
            fclose(file);
        }
        memset(&bank, 0, sizeof bank);
        check("TC-L29", storage_load_accounts(&bank, TMP, &line)
              == STORAGE_FORMAT_ERROR && line == 2);
    }

    line = 99;
    check("TC-L30", load(HEADER, &line) == STORAGE_OK && line == 0);

    remove(TMP);
    printf("Failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}