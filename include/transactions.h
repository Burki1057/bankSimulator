#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "bank.h"
/* Her hata ayrı kod döndürür -> main.c mesaj basar (Output Coverage için net) */
typedef enum {
    TACTIONS_OK = 0,
    TACTIONS_ERR_NOT_LOGGED_IN,
    TACTIONS_ERR_INVALID_AMOUNT,
    TACTIONS_ERR_INVALID_COMPANY,
    TACTIONS_ERR_SAME_ACCOUNT,
    TACTIONS_ERR_ACCOUNT_NOT_FOUND,
    TACTIONS_ERR_TARGET_NOT_FOUND,
    TACTIONS_ERR_NEW_ACCOUNT_LOCKED,   /* FR-06: aynı oturumda açılan hesap */
    TACTIONS_ERR_ACCOUNT_DISABLED,     /* GR-03: pasif hesap */
    TACTIONS_ERR_OWNER_MISMATCH,       /* FR-01: yetki / isim uyuşmazlığı */
    TACTIONS_ERR_SESSION_LIMIT,        /* GR-04: oturum limiti aşımı */
    TACTIONS_ERR_INSUFFICIENT_FUNDS,   /* GR-03 + GR-05: ücret sonrası bakiye < 0 */
    TACTIONS_ERR_BALANCE_OVERFLOW,     /* GR-03 + GR-05: ücret sonrası bakiye > 99,999.99 TL */
    TACTIONS_ERR_HISTORY_ALLOC,
    TACTIONS_ERR_ROLE_NOT_FOUND
} TransactionStatus;

Kurus tactions_calculateFee(Plan plan);
TransactionStatus tactions_withdrawal(Bank *bank,Session *session,  const char *ownerInput, const int accountID, Kurus amountKurus);
TransactionStatus tactions_deposit(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus);
TransactionStatus tactions_payBill(Bank *bank, Session *session, const char *ownerInput, const int accountID, Company company, Kurus amountKurus);
TransactionStatus tactions_transfer(Bank *bank,Session *session,  const char *ownerInput, const int sourceID, const int targetID, Kurus amountKurus);

#endif