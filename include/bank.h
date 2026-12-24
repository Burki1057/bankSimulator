/**
 * @file bank.h
 * @brief Shared types and constants of the banking simulator.
 *
 * Money is stored as integer kurus (1 TRY = 100 kurus).
 * Requirement IDs (FR, GR, FS) refer to the project specification.
 */
#ifndef BANK_H
#define BANK_H

#include <stdbool.h>
#include <stddef.h>

/* Account numbers (GR-01). Print with "%05d" to keep leading zeros. */
#define ACCOUNT_ID_MIN 1
#define ACCOUNT_ID_MAX 99999
#define MAX_ACCOUNTS   ACCOUNT_ID_MAX

/* Owner names: the limit counts UTF-8 characters, not bytes (GR-01).
   The buffer holds 4 bytes per character plus the terminator. */
#define OWNER_MAX_CHARS 20
#define OWNER_SIZE      (OWNER_MAX_CHARS * 4 + 1)

typedef long Kurus;

/* Balance range (GR-03) */
#define BALANCE_MIN 0L
#define BALANCE_MAX 9999999L         /* 99,999.99 TL */

/* Standard session limits, inclusive, fees excluded (GR-04) */
#define WITHDRAWAL_LIMIT 50000L      /*    500.00 TL */
#define TRANSFER_LIMIT   100000L     /*  1,000.00 TL */
#define PAYBILL_LIMIT    200000L     /*  2,000.00 TL per company */

/* Fee per accepted monetary command (GR-05) */
#define FEE_SP 5L                    /* 0.05 TL */
#define FEE_NP 10L                   /* 0.10 TL */

typedef enum { PLAN_SP, PLAN_NP } Plan;

/* ACCOUNT_NONE is 0, so an empty slot is never treated as active.
   Deleted accounts stay in memory so that their numbers are not reused
   in the same session (FR-07). They are not saved. */
typedef enum {
    ACCOUNT_NONE,
    ACCOUNT_ACTIVE,
    ACCOUNT_DISABLED,
    ACCOUNT_DELETED
} AccountStatus;

/* COMPANY_NONE is 0, so an empty record has no company. */
typedef enum {
    COMPANY_NONE,
    COMPANY_EC,
    COMPANY_CQ,
    COMPANY_FI,
    COMPANY_COUNT
} Company;

/* Commands recorded in transactions.csv */
typedef enum {
    CMD_WITHDRAWAL,
    CMD_TRANSFER,
    CMD_PAYBILL,
    CMD_DEPOSIT,
    CMD_CREATE,
    CMD_DELETE,
    CMD_DISABLE,
    CMD_CHANGEPLAN
} CommandType;

typedef enum { ROLE_NONE, ROLE_STANDARD, ROLE_ADMIN } Role;

typedef struct {
    int id;
    char owner[OWNER_SIZE];
    AccountStatus status;
    Kurus balance;
    Plan plan;
    long transaction_count;
    bool created_this_session;  /* unusable until the next session (FR-06) */
} Account;

/* One accepted change (FS-03) */
typedef struct {
    CommandType command;
    int account_id;             /* initiating account; new account for create */
    int target_id;              /* transfer only, otherwise 0 */
    char owner[OWNER_SIZE];     /* create only, otherwise "" */
    Kurus amount;               /* unused for delete, disable, changeplan */
    Company company;            /* paybill only, otherwise COMPANY_NONE */
} Transaction;

/* Login state and limit counters (GR-04) */
typedef struct {
    Role role;
    char owner[OWNER_SIZE];
    Kurus withdrawn;
    Kurus transferred;
    Kurus paid[COMPANY_COUNT];  /* indexed by Company; index 0 unused */
} Session;

/*
 * All data of one run. It is large: declare it static or allocate it on
 * the heap, and initialise it to zero before use.
 *
 * accounts[0 .. account_count-1] are in no particular order. Append new
 * accounts at the end. Number searches must include deleted accounts.
 */
typedef struct {
    Account accounts[MAX_ACCOUNTS];
    size_t account_count;       /* includes deleted accounts */
    Transaction *history;
    size_t history_count;
    size_t history_capacity;
} Bank;

/* The functions below are implemented in storage.c. */

/**
 * Appends a copy of the transaction to the history.
 * Call it before changing any account, so that a failure leaves all
 * data untouched (GR-06).
 *
 * @return false if memory cannot be allocated; the history is unchanged.
 */
bool history_add(Bank *bank, const Transaction *transaction);

/**
 * Frees the history and resets its pointer and counters.
 * Safe to call more than once.
 */
void bank_free(Bank *bank);

#endif /* BANK_H */
