#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "accounts.h"
#include "money.h"
#include "session.h"
#include "storage.h"
#include "transactions.h"
#include "validate.h"

#define ACCOUNTS_FILE "data/accounts.csv"
#define TRANSACTIONS_FILE "transactions.csv"
#define LINE_LEN 256

static Bank bank;

static bool ask(const char *prompt, char *buf)
{
    if (prompt)
        puts(prompt);

    if (!fgets(buf, LINE_LEN, stdin))
        return false;

    buf[strcspn(buf, "\r\n")] = '\0';
    return true;
}

static bool has_active_account(const Bank *b, const char *owner)
{
    for (size_t i = 0; i < b->account_count; i++) {
        if (b->accounts[i].status == ACCOUNT_ACTIVE &&
            strcmp(b->accounts[i].owner, owner) == 0) {
            return true;
        }
    }
    return false;
}

static bool do_login(Session *session)
{
    char type[LINE_LEN];
    char name[LINE_LEN] = "";
    Role role = ROLE_NONE;

    if (session->role != ROLE_NONE) {
        puts("Already logged in");
        return true;
    }

    if (!ask("Session type (admin/standard):", type))
        return false;

    if (strcmp(type, "admin") == 0) {
        role = ROLE_ADMIN;
    }
    else if (strcmp(type, "standard") == 0) {
        role = ROLE_STANDARD;

        if (!ask("Name:", name))
            return false;
    }
    else {
        puts("Invalid session type");
        return true;
    }

    bank_free(&bank);

    if (storage_load_accounts(&bank, ACCOUNTS_FILE, NULL)
        != STORAGE_OK) {
        puts("Cannot load accounts file");
        return false;
    }

    if (!session_login(session, role, name)) {
        puts("Login rejected");
        return true;
    }

    if (role == ROLE_STANDARD && !has_active_account(&bank, name)) {
        session_logout(session);
        puts("Login rejected");
        return true;
    }

    puts("Login successful");
    return true;
}

static bool do_logout(Session *session)
{
    if (session->role == ROLE_NONE) {
        puts("Not logged in");
        return true;
    }

    if (storage_save_session(&bank, ACCOUNTS_FILE,
                             TRANSACTIONS_FILE) != STORAGE_OK) {
        puts("Save failed");
        return true;
    }

    session_logout(session);
    puts("Logged out");
    return false;
}

static bool do_command(Session *session, const char *cmd)
{
    char name[LINE_LEN] = "";
    char number[LINE_LEN];
    char targetNumber[LINE_LEN];
    char money[LINE_LEN];
    char companyText[LINE_LEN];

    long amount = 0;
    int id;
    int targetID = 0;
    Company company = COMPANY_NONE;

    bool withdrawal = strcmp(cmd, "withdrawal") == 0;
    bool deposit = strcmp(cmd, "deposit") == 0;
    bool transfer = strcmp(cmd, "transfer") == 0;
    bool paybill = strcmp(cmd, "paybill") == 0;
    bool create = strcmp(cmd, "create") == 0;

    bool moneyOperation =
        withdrawal || deposit || transfer || paybill;


    if (session->role == ROLE_NONE) {
        puts("Not logged in");
        return true;
    }

    if (!moneyOperation && !session_is_admin(session)) {
        puts("Not authorized");
        return true;
    }

    if (session_is_admin(session)) {
        if (!ask("Name:", name))
            return false;
    }

    if (!ask("Account number:", number))
        return false;

    if (!valid_account_id(number)) {
        puts("Invalid account number");
        return true;
    }

    id = atoi(number);

    if (transfer) {
        if (!ask("Target account number:", targetNumber))
            return false;

        if (!valid_account_id(targetNumber)) {
            puts("Invalid target account number");
            return true;
        }

        targetID = atoi(targetNumber);
    }

    if (paybill) {
        if (!ask("Company (EC/CQ/FI):", companyText))
            return false;

        if (!valid_company(companyText)) {
            puts("Invalid company");
            return true;
        }

        if (strcmp(companyText, "EC") == 0)
            company = COMPANY_EC;
        else if (strcmp(companyText, "CQ") == 0)
            company = COMPANY_CQ;
        else
            company = COMPANY_FI;
    }

    if (moneyOperation || create) {
        const char *prompt = create
            ? "Initial balance:"
            : "Amount:";

        if (!ask(prompt, money))
            return false;

        if (!parse_amount(money, &amount)) {
            puts("Invalid amount");
            return true;
        }
    }

    bool ok = false;

    if (withdrawal) {
        ok = tactions_withdrawal(
            &bank, session, name, id, amount
        ) == TACTIONS_OK;
    }
    else if (deposit) {
        ok = tactions_deposit(
            &bank, session, name, id, amount
        ) == TACTIONS_OK;
    }
    else if (transfer) {
        ok = tactions_transfer(
            &bank, session, name, id, targetID, amount
        ) == TACTIONS_OK;
    }
    else if (paybill) {
        ok = tactions_payBill(
            &bank, session, name, id, company, amount
        ) == TACTIONS_OK;
    }
    else if (create) {
        ok = account_create(
            &bank, session, id, name, amount
        ) == ACC_OK;
    }
    else if (strcmp(cmd, "delete") == 0) {
        ok = account_delete(
            &bank, session, id, name
        ) == ACC_OK;
    }
    else if (strcmp(cmd, "disable") == 0) {
        ok = account_disable(
            &bank, session, id, name
        ) == ACC_OK;
    }
    else if (strcmp(cmd, "changeplan") == 0) {
        ok = account_changeplan(
            &bank, session, id, name
        ) == ACC_OK;
    }

    puts(ok ? "Transaction successful"
            : "Transaction rejected");

    return true;
}

int main(void)
{
    static const char *commands[] = {
        "withdrawal",
        "deposit",
        "transfer",
        "paybill",
        "create",
        "delete",
        "disable",
        "changeplan"
    };

    Session session = {0};
    char cmd[LINE_LEN];
    bool more = true;

    puts("Bank Simulator");
    puts("Commands: login, logout, withdrawal, deposit,");
    puts("transfer, paybill, create, delete, disable, changeplan");

    while (more && ask(NULL, cmd)) {
        bool known = false;

        for (size_t i = 0;
             i < sizeof commands / sizeof commands[0];
             i++) {
            if (strcmp(cmd, commands[i]) == 0) {
                known = true;
                break;
            }
        }

        if (strcmp(cmd, "login") == 0) {
            more = do_login(&session);
        }
        else if (strcmp(cmd, "logout") == 0) {
            more = do_logout(&session);
        }
        else if (known) {
            more = do_command(&session, cmd);
        }
        else {
            puts("Unknown command");
        }
    }

    if (session_logout(&session))
        puts("Session cancelled");

    bank_free(&bank);

    return 0;
}