#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <stdbool.h>
#include "bank.h"

typedef enum {
    ACC_OK = 0,
    ACC_ERR_NULL,
    ACC_ERR_UNAUTHORIZED,
    ACC_ERR_INVALID_ID,
    ACC_ERR_INVALID_OWNER,
    ACC_ERR_INVALID_BALANCE,
    ACC_ERR_NOT_FOUND,
    ACC_ERR_DUPLICATE_ID,
    ACC_ERR_OWNER_MISMATCH,
    ACC_ERR_ALREADY_DELETED,
    ACC_ERR_NOT_ACTIVE,
    ACC_ERR_CREATED_THIS_SESSION,
    ACC_ERR_ALREADY_NP,
    ACC_ERR_BANK_FULL,
    ACC_ERR_HISTORY
} AccountResult;


Account *account_find(Bank *bank, int id);
const Account *account_find_const(const Bank *bank, int id);

bool account_is_usable(const Account *account);

//FR-06
AccountResult account_create(Bank *bank, const Session *session,
                             int id, const char *owner, Kurus initial_balance);
//FR-07            
AccountResult account_delete(Bank *bank, const Session *session,
                             int id, const char *owner);
//FR-08
AccountResult account_disable(Bank *bank, const Session *session,
                              int id, const char *owner);
//FR-09
AccountResult account_changeplan(Bank *bank, const Session *session,
                                 int id, const char *owner);
#endif