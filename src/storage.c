#include "storage.h"
#include "validate.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HISTORY_INITIAL_CAPACITY 16
#define LINE_SIZE      256   
#define ACCOUNT_FIELDS 6
#define ACCOUNTS_HEADER "account_id,owner,status,balance,plan,transaction_count"

bool history_add(Bank *bank, const Transaction *transaction)
{
    if (bank->history_count == bank->history_capacity) {
        size_t new_capacity = bank->history_capacity == 0
                                  ? HISTORY_INITIAL_CAPACITY
                                  : bank->history_capacity * 2;
        Transaction *grown = realloc(bank->history,
                                     new_capacity * sizeof *grown);

        if (grown == NULL) {
            return false; 
        }
        bank->history = grown;
        bank->history_capacity = new_capacity;
    }

    bank->history[bank->history_count] = *transaction;
    bank->history_count++;
    return true;
}

void bank_free(Bank *bank)
{
    free(bank->history);
    bank->history = NULL;
    bank->history_count = 0;
    bank->history_capacity = 0;
}

typedef enum { LINE_OK, LINE_END, LINE_BAD } LineResult;

static LineResult read_line(FILE *file, char *line)
{
    size_t length = 0;
    int c = fgetc(file);

    if (c == EOF) {
        return LINE_END;
    }
    while (c != EOF && c != '\n') {
        if (c == '\0' || length == LINE_SIZE - 1) {
            return LINE_BAD;
        }
        line[length++] = (char)c;
        c = fgetc(file);
    }
    if (length > 0 && line[length - 1] == '\r') {
        length--;
    }
    line[length] = '\0';
    return LINE_OK;
}

static bool split_fields(char *line, char *fields[ACCOUNT_FIELDS])
{
    int count = 1;
    char *p;

    fields[0] = line;
    for (p = line; *p != '\0'; p++) {
        if (*p == ',') {
            if (count == ACCOUNT_FIELDS) {
                return false;
            }
            *p = '\0';
            fields[count++] = p + 1;
        }
    }
    return count == ACCOUNT_FIELDS;
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static bool read_number(const char **text, long max, long *value)
{
    const char *p = *text;
    long result = 0;

    if (!is_digit(*p)) {
        return false;
    }
    while (is_digit(*p)) {
        int digit = *p - '0';

        if (result > (max - digit) / 10) {
            return false;
        }
        result = result * 10 + digit;
        p++;
    }
    *text = p;
    *value = result;
    return true;
}

static bool read_balance(const char *text, Kurus *balance)
{
    long lira;

    if (!read_number(&text, BALANCE_MAX / 100, &lira)) {
        return false;
    }
    if (text[0] != '.' || !is_digit(text[1]) || !is_digit(text[2])
            || text[3] != '\0') {
        return false;
    }
    *balance = lira * 100 + (text[1] - '0') * 10 + (text[2] - '0');
    return true;
}

static bool read_account(char *line, Account *account)
{
    char *fields[ACCOUNT_FIELDS];
    const char *count;

    if (!split_fields(line, fields)
            || !valid_account_id(fields[0])
            || strlen(fields[1]) >= OWNER_SIZE
            || !valid_owner(fields[1])) {
        return false;
    }
    account->id = (int)strtol(fields[0], NULL, 10);
    strcpy(account->owner, fields[1]);

    if (strcmp(fields[2], "A") == 0) {
        account->status = ACCOUNT_ACTIVE;
    } else if (strcmp(fields[2], "D") == 0) {
        account->status = ACCOUNT_DISABLED;
    } else {
        return false;
    }

    if (!read_balance(fields[3], &account->balance)) {
        return false;
    }

    if (strcmp(fields[4], "SP") == 0) {
        account->plan = PLAN_SP;
    } else if (strcmp(fields[4], "NP") == 0) {
        account->plan = PLAN_NP;
    } else {
        return false;
    }

    count = fields[5];
    return read_number(&count, LONG_MAX, &account->transaction_count)
           && *count == '\0';
}

StorageStatus storage_load_accounts(Bank *bank, const char *path,
                                    size_t *error_line)
{
    static bool used[ACCOUNT_ID_MAX + 1];
    char line[LINE_SIZE];
    const char *header = line;
    size_t line_number = 1;
    StorageStatus status = STORAGE_OK;
    LineResult result;
    FILE *file;

    if (error_line != NULL) {
        *error_line = 0;
    }

    bank->account_count = 0;
    file = fopen(path, "rb");
    if (file == NULL) {
        return STORAGE_OPEN_ERROR;
    }
    memset(used, 0, sizeof used);

    result = read_line(file, line);
    if (result == LINE_OK && strncmp(line, "\xEF\xBB\xBF", 3) == 0) {
        header += 3;            /* skip the UTF-8 BOM */
    }
    if (result != LINE_OK || strcmp(header, ACCOUNTS_HEADER) != 0) {
        status = STORAGE_FORMAT_ERROR;
    }

    while (status == STORAGE_OK
            && (result = read_line(file, line)) != LINE_END) {
        Account account = {0};

        line_number++;
        if (result == LINE_BAD || !read_account(line, &account)
                || used[account.id]) {
            status = STORAGE_FORMAT_ERROR;
        } else {
            used[account.id] = true;
            bank->accounts[bank->account_count++] = account;
        }
    }

    if (ferror(file)) {
        status = STORAGE_OPEN_ERROR;
    }
    fclose(file);

    if (status != STORAGE_OK) {
        memset(bank->accounts, 0,
               bank->account_count * sizeof bank->accounts[0]);
        bank->account_count = 0;
        if (status == STORAGE_FORMAT_ERROR && error_line != NULL) {
            *error_line = line_number;
        }
    }
    return status;
}