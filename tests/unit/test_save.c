#include <stdio.h>
#include <string.h>

#include "storage.h"

#define ACC "test_acc.csv"
#define TRX "test_trx.csv"
#define BAD "no_such_dir/file.csv"
#define ACC_HEADER "account_id,owner,status,balance,plan,transaction_count\n"
#define TRX_HEADER "command,account_id,target_id,owner,amount,company\n"

static Bank bank;
static Transaction rows[8];
static int failures = 0;

static void check(const char *id, int condition)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", id);
    failures += !condition;
}

static int file_is(const char *path, const char *expected)
{
    char actual[1024];
    size_t length;
    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        return 0;
    }
    length = fread(actual, 1, sizeof actual - 1, file);
    fclose(file);
    actual[length] = '\0';
    return strcmp(actual, expected) == 0;
}

static void add_account(int id, const char *owner, AccountStatus status,
                        Kurus balance, Plan plan, long count)
{
    Account *a = &bank.accounts[bank.account_count++];

    a->id = id;
    strcpy(a->owner, owner);
    a->status = status;
    a->balance = balance;
    a->plan = plan;
    a->transaction_count = count;
}

static void add_row(CommandType command, int id, int target,
                    const char *owner, Kurus amount, Company company)
{
    Transaction *t = &rows[bank.history_count++];

    t->command = command;
    t->account_id = id;
    t->target_id = target;
    strcpy(t->owner, owner);
    t->amount = amount;
    t->company = company;
}

int main(void)
{
    const char *accounts = ACC_HEADER
        "00001,Ahmet,A,1149.85,SP,3\n"
        "00002,Mehmet,A,400.00,NP,1\n"
        "00003,Ayse,D,50.00,SP,0\n";
    const char *history = TRX_HEADER
        "withdrawal,00001,,,200.00,\n"
        "transfer,00001,00002,,100.00,\n"
        "paybill,00001,,,50.00,EC\n";

    bank.history = rows;

    add_account(3, "Ayse", ACCOUNT_DISABLED, 5000, PLAN_SP, 0);
    add_account(1, "Ahmet", ACCOUNT_ACTIVE, 114985, PLAN_SP, 3);
    add_account(4, "Silinen", ACCOUNT_DELETED, 100, PLAN_NP, 1);
    add_account(2, "Mehmet", ACCOUNT_ACTIVE, 40000, PLAN_NP, 1);

    check("TC-W01", storage_save_accounts(&bank, ACC) == STORAGE_OK
          && file_is(ACC, accounts));
    check("TC-W02", bank.accounts[0].id == 3 && bank.accounts[1].id == 1);

    add_row(CMD_WITHDRAWAL, 1, 0, "", 20000, COMPANY_NONE);
    add_row(CMD_TRANSFER, 1, 2, "", 10000, COMPANY_NONE);
    add_row(CMD_PAYBILL, 1, 0, "", 5000, COMPANY_EC);
    check("TC-W03", storage_save_transactions(&bank, TRX) == STORAGE_OK
          && file_is(TRX, history));

    bank.history_count = 0;
    add_row(CMD_DEPOSIT, 2, 0, "", 5, COMPANY_NONE);
    add_row(CMD_CREATE, 7, 0, "Ali Can", 0, COMPANY_NONE);
    add_row(CMD_DELETE, 4, 0, "", 0, COMPANY_NONE);
    add_row(CMD_DISABLE, 3, 0, "", 0, COMPANY_NONE);
    add_row(CMD_CHANGEPLAN, 1, 0, "", 0, COMPANY_NONE);
    check("TC-W04", storage_save_transactions(&bank, TRX) == STORAGE_OK
          && file_is(TRX, TRX_HEADER
                     "deposit,00002,,,0.05,\n"
                     "create,00007,,Ali Can,0.00,\n"
                     "delete,00004,,,,\n"
                     "disable,00003,,,,\n"
                     "changeplan,00001,,,,\n"));

    bank.history_count = 0;
    check("TC-W05", storage_save_transactions(&bank, TRX) == STORAGE_OK
          && file_is(TRX, TRX_HEADER));

    check("TC-W06", storage_save_accounts(&bank, BAD) == STORAGE_OPEN_ERROR);

    remove(ACC);
    remove(TRX);
    check("TC-W07", storage_save_session(&bank, ACC, TRX) == STORAGE_OK
          && file_is(ACC, accounts) && file_is(TRX, TRX_HEADER));

    bank.accounts[1].balance = 1;
    check("TC-W08", storage_save_session(&bank, ACC, BAD) == STORAGE_OPEN_ERROR
          && file_is(ACC, accounts) && fopen(ACC ".tmp", "rb") == NULL);

    bank.accounts[1].balance = 114985;
    add_account(5, "Bos", ACCOUNT_NONE, 0, PLAN_SP, 0);
    check("TC-W09", storage_save_accounts(&bank, ACC) == STORAGE_OK
          && file_is(ACC, accounts));

#ifdef _WIN32
    {
        FILE *lock = fopen(ACC, "rb");

        bank.accounts[1].balance = 1;
        check("TC-W10", lock != NULL
              && storage_save_accounts(&bank, ACC) == STORAGE_WRITE_ERROR);
        if (lock != NULL) {
            fclose(lock);
        }
        check("TC-W11", file_is(ACC, accounts));
    }
#endif

    bank.account_count = 0;
    check("TC-W12", storage_save_accounts(&bank, ACC) == STORAGE_OK
          && file_is(ACC, ACC_HEADER));

    add_account(99999, "Ali Can", ACCOUNT_ACTIVE, BALANCE_MAX, PLAN_NP, 0);
    add_account(1, "Veli", ACCOUNT_ACTIVE, BALANCE_MIN, PLAN_SP, 0);
    check("TC-W13", storage_save_accounts(&bank, ACC) == STORAGE_OK
          && file_is(ACC, ACC_HEADER
                     "00001,Veli,A,0.00,SP,0\n"
                     "99999,Ali Can,A,99999.99,NP,0\n"));

    bank.history_count = 0;
    add_row(CMD_PAYBILL, 1, 0, "", 1, COMPANY_CQ);
    add_row(CMD_PAYBILL, 1, 0, "", PAYBILL_LIMIT, COMPANY_FI);
    check("TC-W14", storage_save_transactions(&bank, TRX) == STORAGE_OK
          && file_is(TRX, TRX_HEADER
                     "paybill,00001,,,0.01,CQ\n"
                     "paybill,00001,,,2000.00,FI\n"));

    {
        char long_path[600];

        memset(long_path, 'a', sizeof long_path - 1);
        long_path[sizeof long_path - 1] = '\0';
        check("TC-W15", storage_save_accounts(&bank, long_path)
              == STORAGE_OPEN_ERROR);
    }

    check("TC-W16", storage_save_session(&bank, BAD, TRX)
          == STORAGE_OPEN_ERROR);

    remove(ACC);
    remove(TRX);
    printf("Failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}