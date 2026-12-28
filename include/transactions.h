#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "bank.h"

typedef enum {
    TACTIONS_OK = 0,
    TACTIONS_ERR_NOT_LOGGED_IN,
    TACTIONS_ERR_INVALID_AMOUNT,
    TACTIONS_ERR_INVALID_COMPANY,
    TACTIONS_ERR_SAME_ACCOUNT,
    TACTIONS_ERR_ACCOUNT_NOT_FOUND,
    TACTIONS_ERR_TARGET_NOT_FOUND,
    TACTIONS_ERR_NEW_ACCOUNT_LOCKED,
    TACTIONS_ERR_ACCOUNT_DISABLED,
    TACTIONS_ERR_OWNER_MISMATCH,
    TACTIONS_ERR_SESSION_LIMIT,
    TACTIONS_ERR_INSUFFICIENT_FUNDS,
    TACTIONS_ERR_BALANCE_OVERFLOW,
    TACTIONS_ERR_HISTORY_ALLOC,
    TACTIONS_ERR_ROLE_NOT_FOUND
} TransactionStatus;

Kurus tactions_calculateFee(Plan plan);

TransactionStatus tactions_withdrawal(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus);

TransactionStatus tactions_deposit(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus);

TransactionStatus tactions_payBill(Bank *bank, Session *session, const char *ownerInput, const int accountID, Company company, Kurus amountKurus);

TransactionStatus tactions_transfer(Bank *bank, Session *session, const char *ownerInput, const int sourceID, const int targetID, Kurus amountKurus);

#endif
