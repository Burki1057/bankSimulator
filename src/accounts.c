#include <stdio.h>
#include <string.h>
#include "accounts.h"
#include "validate.h"

const Account *account_find_const(const Bank *bank, int id) {
    if (bank == NULL) return NULL;
    for (size_t i = 0; i < bank->account_count; i++)
        if (bank->accounts[i].id == id)
            return &bank->accounts[i];
    return NULL;
}

Account *account_find(Bank *bank, int id) {
    return (Account *)account_find_const(bank, id);
}

bool account_is_usable(const Account *account) {
    return account != NULL && account->status == ACCOUNT_ACTIVE
           && !account->created_this_session;
}

static AccountResult check_request(const Bank *bank, const Session *session,
                                   int id, const char *owner) {
    if (bank == NULL || session == NULL || owner == NULL) return ACC_ERR_NULL;
    if (session->role != ROLE_ADMIN) return ACC_ERR_UNAUTHORIZED;
    if (id < ACCOUNT_ID_MIN || id > ACCOUNT_ID_MAX) return ACC_ERR_INVALID_ID;
    if (!valid_owner(owner)) return ACC_ERR_INVALID_OWNER;
    return ACC_OK;
}

static AccountResult check_target(Bank *bank, const Session *session,
                                  int id, const char *owner, Account **out) {
    AccountResult r = check_request(bank, session, id, owner);
    if (r != ACC_OK) return r;
    Account *a = account_find(bank, id);
    if (a == NULL) return ACC_ERR_NOT_FOUND;
    if (a->status == ACCOUNT_DELETED) return ACC_ERR_ALREADY_DELETED;
    if (strcmp(a->owner, owner) != 0) return ACC_ERR_OWNER_MISMATCH;
    if (a->created_this_session) return ACC_ERR_CREATED_THIS_SESSION;
    *out = a;
    return ACC_OK;
}

static bool record(Bank *bank, CommandType command, int id,
                   const char *owner, Kurus amount) {
    Transaction t = {0};
    t.command = command;
    t.account_id = id;
    t.amount = amount;
    snprintf(t.owner, sizeof t.owner, "%s", owner);
    return history_add(bank, &t);
}

AccountResult account_create(Bank *bank, const Session *session,
                             int id, const char *owner, Kurus initial_balance) {
    AccountResult r = check_request(bank, session, id, owner);
    if (r != ACC_OK) return r;
    if (initial_balance < BALANCE_MIN || initial_balance > BALANCE_MAX)
        return ACC_ERR_INVALID_BALANCE;
    if (account_find(bank, id) != NULL) return ACC_ERR_DUPLICATE_ID;
    if (bank->account_count >= MAX_ACCOUNTS) return ACC_ERR_BANK_FULL;
    if (!record(bank, CMD_CREATE, id, owner, initial_balance))
        return ACC_ERR_HISTORY;

    Account *a = &bank->accounts[bank->account_count++];
    memset(a, 0, sizeof *a);
    a->id = id;
    snprintf(a->owner, sizeof a->owner, "%s", owner);
    a->status = ACCOUNT_ACTIVE;
    a->balance = initial_balance;
    a->plan = PLAN_SP;
    a->transaction_count = 1;
    a->created_this_session = true;
    return ACC_OK;
}

AccountResult account_delete(Bank *bank, const Session *session,
                             int id, const char *owner) {
    Account *a = NULL;
    AccountResult r = check_target(bank, session, id, owner, &a);
    if (r != ACC_OK) return r;
    if (!record(bank, CMD_DELETE, id, "", 0)) return ACC_ERR_HISTORY;
    a->status = ACCOUNT_DELETED;
    a->transaction_count++;
    return ACC_OK;
}

AccountResult account_disable(Bank *bank, const Session *session,
                              int id, const char *owner) {
    Account *a = NULL;
    AccountResult r = check_target(bank, session, id, owner, &a);
    if (r != ACC_OK) return r;
    if (a->status != ACCOUNT_ACTIVE) return ACC_ERR_NOT_ACTIVE;
    if (!record(bank, CMD_DISABLE, id, "", 0)) return ACC_ERR_HISTORY;
    a->status = ACCOUNT_DISABLED;
    a->transaction_count++;
    return ACC_OK;
}

AccountResult account_changeplan(Bank *bank, const Session *session,
                                 int id, const char *owner) {
    Account *a = NULL;
    AccountResult r = check_target(bank, session, id, owner, &a);
    if (r != ACC_OK) return r;
    if (a->status != ACCOUNT_ACTIVE) return ACC_ERR_NOT_ACTIVE;
    if (a->plan == PLAN_NP) return ACC_ERR_ALREADY_NP;
    if (!record(bank, CMD_CHANGEPLAN, id, "", 0)) return ACC_ERR_HISTORY;
    a->plan = PLAN_NP;
    a->transaction_count++;
    return ACC_OK;
}