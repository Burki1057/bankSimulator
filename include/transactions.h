#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "bank.h"

/*
 * Para islemleri donus kodlari.
 * Her hata ayri kod dondurur; main.c kullaniciya buna gore mesaj basar
 * (Output Coverage ve GR-06 hata onceligi icin net ayrim saglar).
 */
typedef enum {
    TACTIONS_OK = 0,                 /* Islem basarili: bakiye, sayac ve gecmis guncellendi (FS-02, FS-03) */
    TACTIONS_ERR_NOT_LOGGED_IN,      /* FR-01: Oturum acik degil (ROLE_NONE) veya NULL bank/session */
    TACTIONS_ERR_INVALID_AMOUNT,     /* GR-02: Tutar <= 0 kurus */
    TACTIONS_ERR_INVALID_COMPANY,    /* FR-04: Gecersiz fatura sirketi (EC, CQ, FI disinda) */
    TACTIONS_ERR_SAME_ACCOUNT,       /* FR-03: Transferde kaynak ve hedef hesap ayni */
    TACTIONS_ERR_ACCOUNT_NOT_FOUND,  /* GR-03 / FR-07: Kaynak/islem hesabi yok, NONE veya DELETED */
    TACTIONS_ERR_TARGET_NOT_FOUND,   /* FR-03: Transfer hedef hesabi yok, NONE veya DELETED */
    TACTIONS_ERR_NEW_ACCOUNT_LOCKED, /* FR-06: Ayni oturumda yeni acilan hesap isleme kapali */
    TACTIONS_ERR_ACCOUNT_DISABLED,   /* GR-03: Pasif (ACCOUNT_DISABLED) hesap isleme kapali */
    TACTIONS_ERR_OWNER_MISMATCH,     /* FR-01: Standart oturumda sahip farkli veya Admin ownerInput hatali */
    TACTIONS_ERR_SESSION_LIMIT,      /* GR-04: Standart oturum limiti (500 / 1000 / 2000 TL) asildi */
    TACTIONS_ERR_INSUFFICIENT_FUNDS, /* GR-03 + GR-05: Islem + ucret sonrasi bakiye < 0 */
    TACTIONS_ERR_BALANCE_OVERFLOW,   /* GR-03 + GR-05: Islem sonrasi bakiye > 99,999.99 TL */
    TACTIONS_ERR_HISTORY_ALLOC,      /* FS-03 / GR-06: history_add bellek ayirma hatasi (veri degismez) */
    TACTIONS_ERR_ROLE_NOT_FOUND      /* FR-01: Tanimsiz oturum rolu */
} TransactionStatus;

/* Plana gore islem ucretini dondurur: PLAN_SP -> 5 kr, PLAN_NP -> 10 kr (GR-05). */
Kurus tactions_calculateFee(Plan plan);

/* FR-02: Para cekme. Standart limit 500.00 TL (GR-04), ucret SP/NP (GR-05), bakiye >= 0 (GR-03). */
TransactionStatus tactions_withdrawal(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus);

/* FR-05: Para yatirma. Oturum limiti yok; aninda bakiyeye yansir, [0, 99999.99 TL] siniri ve ucret uygulanir. */
TransactionStatus tactions_deposit(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus);

/* FR-04: Fatura odeme (EC/CQ/FI). Sirket basi 2000.00 TL standart limit (GR-04) ve ucret uygulanir. */
TransactionStatus tactions_payBill(Bank *bank, Session *session, const char *ownerInput, const int accountID, Company company, Kurus amountKurus);

/* FR-03: Havale. Kaynakta 1000.00 TL limit ve ucret; hedefte tavan kontrolu, iki hesap sayaci +1 (FS-02). */
TransactionStatus tactions_transfer(Bank *bank, Session *session, const char *ownerInput, const int sourceID, const int targetID, Kurus amountKurus);

#endif
