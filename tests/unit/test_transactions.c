/*
 * tests/unit/test_transactions.c
 * Uye 3 (Burak) - Para islemleri modulu (src/transactions.c) unit testleri.
 *
 * Bolum A (TC-T01..TC-T15b): Temel Black-Box, Sinir Degerleri (BVA) ve M3-D Mutasyon testleri.
 * Bolum B (TC-T16..TC-T20n): White-Box / gcov eksik dal kapatma ve GR-06 degismezlik testleri.
 */
#include <stdio.h>
#include <string.h>

#include "transactions.h"

static Bank bank;
static Session session;
static int failures = 0;

/* Her test durumunu PASS/FAIL TC-Txx formatinda basar; mutation.ps1 FAIL satirini yakalar. */
#define CHECK(id, condition)                                  \
    do {                                                      \
        if (condition) {                                      \
            printf("PASS %s\n", id);                          \
        } else {                                              \
            printf("FAIL %s (line %d)\n", id, __LINE__);      \
            failures++;                                       \
        }                                                     \
    } while (0)

/* Her testten once temiz 2 hesapli (Arsenal SP, Chelsea NP) banka ve Standart oturum kurar. */
static void setup_env(void)
{
    bank_free(&bank);
    memset(&bank, 0, sizeof(bank));
    memset(&session, 0, sizeof(session));

    bank.account_count = 2;

    bank.accounts[0].id = 1;
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    bank.accounts[0].balance = 150000L;
    bank.accounts[0].plan = PLAN_SP;
    bank.accounts[0].transaction_count = 0;
    bank.accounts[0].created_this_session = false;
    strcpy(bank.accounts[0].owner, "Arsenal");

    bank.accounts[1].id = 2;
    bank.accounts[1].status = ACCOUNT_ACTIVE;
    bank.accounts[1].balance = 50000L;
    bank.accounts[1].plan = PLAN_NP;
    bank.accounts[1].transaction_count = 0;
    bank.accounts[1].created_this_session = false;
    strcpy(bank.accounts[1].owner, "Chelsea");

    session.role = ROLE_STANDARD;
    strcpy(session.owner, "Arsenal");
}

/* GR-06 dogrulamasi: reddedilen islemden sonra bakiye, sayac, gecmis ve oturumun degismedigini kontrol eder. */
static int state_unchanged(Kurus bal0, long tx0, Kurus bal1, long tx1,
                           size_t hist_cnt, Kurus withdrawn, Kurus transferred,
                           Kurus paid_ec, Kurus paid_cq, Kurus paid_fi)
{
    return bank.accounts[0].balance == bal0 &&
           bank.accounts[0].transaction_count == tx0 &&
           bank.accounts[1].balance == bal1 &&
           bank.accounts[1].transaction_count == tx1 &&
           bank.history_count == hist_cnt &&
           session.withdrawn == withdrawn &&
           session.transferred == transferred &&
           session.paid[COMPANY_EC] == paid_ec &&
           session.paid[COMPANY_CQ] == paid_cq &&
           session.paid[COMPANY_FI] == paid_fi;
}

int main(void)
{
    TransactionStatus st;

    /* =====================================================================
     * BOLUM A (TC-T01..TC-T15b): Temel Black-Box, Sinir Degerleri (BVA) ve M3-D Mutasyon Testleri
     * ===================================================================== */

    /* --- WITHDRAWAL (FR-02) --- */
    /* TC-T01: SP (5 kr) ve NP (10 kr) ucret hesaplamasini dogrular (GR-05). */
    CHECK("TC-T01", tactions_calculateFee(PLAN_SP) == FEE_SP &&
                    tactions_calculateFee(PLAN_NP) == FEE_NP);

    /* TC-T02: Withdrawal happy path (SP fee 5L, history & session updated) */
    setup_env();
    st = tactions_withdrawal(&bank, &session, NULL, 1, 20000L);
    CHECK("TC-T02", st == TACTIONS_OK &&
                    bank.accounts[0].balance == 129995L &&
                    bank.accounts[0].transaction_count == 1 &&
                    session.withdrawn == 20000L &&
                    bank.history_count == 1 &&
                    bank.history[0].command == CMD_WITHDRAWAL &&
                    bank.history[0].account_id == 1 &&
                    bank.history[0].amount == 20000L &&
                    bank.history[0].target_id == 0 &&
                    bank.history[0].company == COMPANY_NONE);

    /* TC-T03: Withdrawal session limit BVA (50000L) & GR-06 invariance */
    setup_env();
    st = tactions_withdrawal(&bank, &session, NULL, 1, 20000L);
    CHECK("TC-T03a", st == TACTIONS_OK);
    st = tactions_withdrawal(&bank, &session, NULL, 1, 30001L);
    CHECK("TC-T03b", st == TACTIONS_ERR_SESSION_LIMIT &&
                     state_unchanged(129995L, 1, 50000L, 0, 1, 20000L, 0L, 0L, 0L, 0L));
    st = tactions_withdrawal(&bank, &session, NULL, 1, 30000L);
    CHECK("TC-T03c", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 99990L &&
                     bank.accounts[0].transaction_count == 2 &&
                     session.withdrawn == 50000L &&
                     bank.history_count == 2);

    /* TC-T04: Withdrawal insufficient funds due to fee & exact zero balance */
    setup_env();
    bank.accounts[0].balance = 1000L;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T04a", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(1000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_withdrawal(&bank, &session, NULL, 1, 995L);
    CHECK("TC-T04b", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 0L &&
                     bank.accounts[0].transaction_count == 1 &&
                     session.withdrawn == 995L);

    /* TC-T05: Admin withdrawal (limit exempt, fee still charged, ownerInput required) */
    setup_env();
    session.role = ROLE_ADMIN;
    st = tactions_withdrawal(&bank, &session, "Arsenal", 1, 60000L);
    CHECK("TC-T05a", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 89995L &&
                     bank.accounts[0].transaction_count == 1 &&
                     session.withdrawn == 0L);
    st = tactions_withdrawal(&bank, &session, "WrongOwner", 1, 1000L);
    CHECK("TC-T05b", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(89995L, 1, 50000L, 0, 1, 0L, 0L, 0L, 0L, 0L));
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T05c", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(89995L, 1, 50000L, 0, 1, 0L, 0L, 0L, 0L, 0L));

    /* TC-T06: NP plan fee on withdrawal */
    setup_env();
    bank.accounts[0].plan = PLAN_NP;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 10000L);
    CHECK("TC-T06", st == TACTIONS_OK &&
                    bank.accounts[0].balance == 139990L &&
                    bank.accounts[0].transaction_count == 1);

    /* TC-T07: GR-06 invariance on common error codes */
    setup_env();
    st = tactions_withdrawal(&bank, &session, NULL, 1, 0L);
    CHECK("TC-T07a", st == TACTIONS_ERR_INVALID_AMOUNT &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    st = tactions_withdrawal(&bank, &session, NULL, 1, -500L);
    CHECK("TC-T07b", st == TACTIONS_ERR_INVALID_AMOUNT &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    st = tactions_withdrawal(&bank, &session, NULL, 999, 1000L);
    CHECK("TC-T07c", st == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    bank.accounts[0].created_this_session = true;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T07d", st == TACTIONS_ERR_NEW_ACCOUNT_LOCKED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].created_this_session = false;

    bank.accounts[0].status = ACCOUNT_DISABLED;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T07e", st == TACTIONS_ERR_ACCOUNT_DISABLED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;

    strcpy(session.owner, "arsenal");
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T07f", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    strcpy(session.owner, "Arsenal");

    session.role = ROLE_NONE;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T07g", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* TC-T07h: Tanimsiz rol (99) reddedilir, durum degismez. */
    session.role = (Role)99;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T07h", st == TACTIONS_ERR_ROLE_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* --- DEPOSIT (FR-05) --- */
    /* TC-T08: Standart ve Admin para yatirmada aninda bakiye artisi ve SP/NP ucretini dogrular. */
    setup_env();
    st = tactions_deposit(&bank, &session, NULL, 1, 10000L);
    CHECK("TC-T08a", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 159995L &&
                     bank.accounts[0].transaction_count == 1 &&
                     bank.history_count == 1 &&
                     bank.history[0].command == CMD_DEPOSIT);
    session.role = ROLE_ADMIN;
    st = tactions_deposit(&bank, &session, "Chelsea", 2, 10000L);
    CHECK("TC-T08b", st == TACTIONS_OK &&
                     bank.accounts[1].balance == 59990L &&
                     bank.accounts[1].transaction_count == 1 &&
                     bank.history_count == 2);

    /* TC-T09: Deposit underflow (balance + amount < fee) */
    setup_env();
    bank.accounts[0].balance = 0L;
    st = tactions_deposit(&bank, &session, NULL, 1, 4L);
    CHECK("TC-T09a", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(0L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_deposit(&bank, &session, NULL, 1, 5L);
    CHECK("TC-T09b", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 0L &&
                     bank.accounts[0].transaction_count == 1);

    /* TC-T10: Deposit BALANCE_MAX (9999999L) exact boundary & overflow */
    setup_env();
    bank.accounts[0].balance = 9999000L;
    st = tactions_deposit(&bank, &session, NULL, 1, 1005L);
    CHECK("TC-T10a", st == TACTIONS_ERR_BALANCE_OVERFLOW &&
                     state_unchanged(9999000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_deposit(&bank, &session, NULL, 1, 1004L);
    CHECK("TC-T10b", st == TACTIONS_OK &&
                     bank.accounts[0].balance == BALANCE_MAX &&
                     bank.accounts[0].transaction_count == 1);

    /* --- TRANSFER (FR-03) --- */
    /* TC-T11: Basarili havale; ucret yalnizca kaynaktan kesilir, iki hesap sayaci +1 artar (FS-02). */
    setup_env();
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 20000L);
    CHECK("TC-T11", st == TACTIONS_OK &&
                    bank.accounts[0].balance == 129995L &&
                    bank.accounts[0].transaction_count == 1 &&
                    bank.accounts[1].balance == 70000L &&
                    bank.accounts[1].transaction_count == 1 &&
                    session.transferred == 20000L &&
                    bank.history_count == 1 &&
                    bank.history[0].command == CMD_TRANSFER &&
                    bank.history[0].account_id == 1 &&
                    bank.history[0].target_id == 2 &&
                    bank.history[0].amount == 20000L);

    /* TC-T12: Transfer error cases & GR-06 invariance */
    setup_env();
    st = tactions_transfer(&bank, &session, NULL, 1, 1, 1000L);
    CHECK("TC-T12a", st == TACTIONS_ERR_SAME_ACCOUNT &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    st = tactions_transfer(&bank, &session, NULL, 1, 999, 1000L);
    CHECK("TC-T12b", st == TACTIONS_ERR_TARGET_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    bank.accounts[1].balance = 9999000L;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T12c", st == TACTIONS_ERR_BALANCE_OVERFLOW &&
                     state_unchanged(150000L, 0, 9999000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* --- PAYBILL (FR-04) --- */
    /* TC-T13: EC, CQ, FI sirketleri icin fatura odeme ve sirket bazli limit bagimsizligini dogrular. */
    setup_env();
    bank.accounts[0].balance = 500000L;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 50000L);
    CHECK("TC-T13a", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 449995L &&
                     session.paid[COMPANY_EC] == 50000L &&
                     session.paid[COMPANY_CQ] == 0L &&
                     session.paid[COMPANY_FI] == 0L &&
                     bank.history[0].command == CMD_PAYBILL &&
                     bank.history[0].company == COMPANY_EC);
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_CQ, 50000L);
    CHECK("TC-T13b", st == TACTIONS_OK &&
                     session.paid[COMPANY_CQ] == 50000L);
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_FI, 50000L);
    CHECK("TC-T13c", st == TACTIONS_OK &&
                     session.paid[COMPANY_FI] == 50000L);

    /* TC-T14: PayBill invalid company & above limit (200001L) */
    setup_env();
    bank.accounts[0].balance = 500000L;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_NONE, 1000L);
    CHECK("TC-T14a", st == TACTIONS_ERR_INVALID_COMPANY &&
                     state_unchanged(500000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 200001L);
    CHECK("TC-T14b", st == TACTIONS_ERR_SESSION_LIMIT &&
                     state_unchanged(500000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* TC-T15: PayBill exact PAYBILL_LIMIT (200000L) boundary (Phase B) */
    setup_env();
    bank.accounts[0].balance = 500000L;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 100000L);
    CHECK("TC-T15a", st == TACTIONS_OK &&
                     session.paid[COMPANY_EC] == 100000L);
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 100000L);
    CHECK("TC-T15b", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 299990L &&
                     bank.accounts[0].transaction_count == 2 &&
                     session.paid[COMPANY_EC] == PAYBILL_LIMIT &&
                     bank.history_count == 2);

    /* =====================================================================
     * BOLUM B (TC-T16..TC-T20n): White-Box / gcov Eksik Dal Kapatma Testleri
     * ===================================================================== */

    /* TC-T16: Gecersiz plan degeri (99) icin ucretin 0 dondugunu dogrular. */
    CHECK("TC-T16", tactions_calculateFee((Plan)99) == 0);

    /* TC-T17: Withdrawal remaining branches + Admin insufficient funds DU-path */
    setup_env();
    st = tactions_withdrawal(NULL, &session, NULL, 1, 1000L);
    CHECK("TC-T17a", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_withdrawal(&bank, NULL, NULL, 1, 1000L);
    CHECK("TC-T17b", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_DELETED;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T17c", st == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_NONE;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T17d", st == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    bank.accounts[0].balance = 2L;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1L);
    CHECK("TC-T17e", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(2L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    setup_env();
    session.role = ROLE_ADMIN;
    st = tactions_withdrawal(&bank, &session, "Arsenal", 1, 200000L);
    CHECK("TC-T17f", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* TC-T18: Deposit remaining branches & GR-06 invariance */
    setup_env();
    st = tactions_deposit(NULL, &session, NULL, 1, 1000L);
    CHECK("TC-T18a", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_deposit(&bank, NULL, NULL, 1, 1000L);
    CHECK("TC-T18b", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_NONE;
    st = tactions_deposit(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T18c", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_STANDARD;
    st = tactions_deposit(&bank, &session, NULL, 1, 0L);
    CHECK("TC-T18d", st == TACTIONS_ERR_INVALID_AMOUNT &&
                     tactions_deposit(&bank, &session, NULL, 1, -10L) == TACTIONS_ERR_INVALID_AMOUNT &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_deposit(&bank, &session, NULL, 999, 1000L);
    bank.accounts[0].status = ACCOUNT_DELETED;
    CHECK("TC-T18e", st == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     tactions_deposit(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     (bank.accounts[0].status = ACCOUNT_NONE,
                      tactions_deposit(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND) &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    bank.accounts[0].created_this_session = true;
    st = tactions_deposit(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T18f", st == TACTIONS_ERR_NEW_ACCOUNT_LOCKED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].created_this_session = false;
    bank.accounts[0].status = ACCOUNT_DISABLED;
    st = tactions_deposit(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T18g", st == TACTIONS_ERR_ACCOUNT_DISABLED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    session.role = (Role)99;
    st = tactions_deposit(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T18h", st == TACTIONS_ERR_ROLE_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_STANDARD;
    strcpy(session.owner, "Wrong");
    st = tactions_deposit(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T18i", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_ADMIN;
    st = tactions_deposit(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T18j", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     tactions_deposit(&bank, &session, "Wrong", 1, 1000L) == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    setup_env();
    bank.accounts[0].balance = 10L;
    st = tactions_deposit(&bank, &session, NULL, 1, 3L);
    CHECK("TC-T18k", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 8L &&
                     bank.accounts[0].transaction_count == 1 &&
                     bank.history_count == 1);

    /* TC-T19: PayBill remaining branches & Admin payBill */
    setup_env();
    st = tactions_payBill(NULL, &session, NULL, 1, COMPANY_EC, 1000L);
    CHECK("TC-T19a", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     tactions_payBill(&bank, NULL, NULL, 1, COMPANY_EC, 1000L) == TACTIONS_ERR_NOT_LOGGED_IN &&
                     (session.role = ROLE_NONE,
                      tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L) == TACTIONS_ERR_NOT_LOGGED_IN) &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_STANDARD;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 0L);
    CHECK("TC-T19b", st == TACTIONS_ERR_INVALID_AMOUNT &&
                     tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, -5L) == TACTIONS_ERR_INVALID_AMOUNT &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_payBill(&bank, &session, NULL, 999, COMPANY_EC, 1000L);
    bank.accounts[0].status = ACCOUNT_DELETED;
    CHECK("TC-T19c", st == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     (bank.accounts[0].status = ACCOUNT_NONE,
                      tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND) &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    bank.accounts[0].created_this_session = true;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L);
    CHECK("TC-T19d", st == TACTIONS_ERR_NEW_ACCOUNT_LOCKED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].created_this_session = false;
    bank.accounts[0].status = ACCOUNT_DISABLED;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L);
    CHECK("TC-T19e", st == TACTIONS_ERR_ACCOUNT_DISABLED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    session.role = (Role)99;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L);
    CHECK("TC-T19f", st == TACTIONS_ERR_ROLE_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_STANDARD;
    strcpy(session.owner, "Wrong");
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L);
    CHECK("TC-T19g", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     (session.role = ROLE_ADMIN,
                      tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L) == TACTIONS_ERR_OWNER_MISMATCH) &&
                     tactions_payBill(&bank, &session, "Wrong", 1, COMPANY_EC, 1000L) == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    setup_env();
    bank.accounts[0].balance = 500000L;
    bank.accounts[1].balance = 500000L;
    session.role = ROLE_ADMIN;
    st = tactions_payBill(&bank, &session, "Arsenal", 1, COMPANY_EC, 250000L);
    CHECK("TC-T19h", st == TACTIONS_OK &&
                     tactions_payBill(&bank, &session, "Chelsea", 2, COMPANY_EC, 250000L) == TACTIONS_OK &&
                     bank.accounts[0].balance == 249995L &&
                     bank.accounts[1].balance == 249990L &&
                     session.paid[COMPANY_EC] == 0L);
    setup_env();
    bank.accounts[0].balance = 2L;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1L);
    CHECK("TC-T19i", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(2L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].balance = 1000L;
    st = tactions_payBill(&bank, &session, NULL, 1, COMPANY_EC, 1000L);
    CHECK("TC-T19j", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(1000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* TC-T20: Transfer remaining branches, TRANSFER_LIMIT BVA, and Admin transfer */
    setup_env();
    st = tactions_transfer(NULL, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20a", st == TACTIONS_ERR_NOT_LOGGED_IN &&
                     tactions_transfer(&bank, NULL, NULL, 1, 2, 1000L) == TACTIONS_ERR_NOT_LOGGED_IN &&
                     (session.role = ROLE_NONE,
                      tactions_transfer(&bank, &session, NULL, 1, 2, 1000L) == TACTIONS_ERR_NOT_LOGGED_IN) &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_STANDARD;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 0L);
    CHECK("TC-T20b", st == TACTIONS_ERR_INVALID_AMOUNT &&
                     tactions_transfer(&bank, &session, NULL, 1, 2, -10L) == TACTIONS_ERR_INVALID_AMOUNT &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    st = tactions_transfer(&bank, &session, NULL, 999, 2, 1000L);
    bank.accounts[0].status = ACCOUNT_DELETED;
    CHECK("TC-T20c", st == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     tactions_transfer(&bank, &session, NULL, 1, 2, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND &&
                     (bank.accounts[0].status = ACCOUNT_NONE,
                      tactions_transfer(&bank, &session, NULL, 1, 2, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND) &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    bank.accounts[0].created_this_session = true;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20d", st == TACTIONS_ERR_NEW_ACCOUNT_LOCKED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].created_this_session = false;
    bank.accounts[0].status = ACCOUNT_DISABLED;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20e", st == TACTIONS_ERR_ACCOUNT_DISABLED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    session.role = (Role)99;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20f", st == TACTIONS_ERR_ROLE_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    session.role = ROLE_STANDARD;
    strcpy(session.owner, "Wrong");
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20g", st == TACTIONS_ERR_OWNER_MISMATCH &&
                     (session.role = ROLE_ADMIN,
                      tactions_transfer(&bank, &session, NULL, 1, 2, 1000L) == TACTIONS_ERR_OWNER_MISMATCH) &&
                     tactions_transfer(&bank, &session, "Wrong", 1, 2, 1000L) == TACTIONS_ERR_OWNER_MISMATCH &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    setup_env();
    bank.accounts[1].status = ACCOUNT_DELETED;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20h", st == TACTIONS_ERR_TARGET_NOT_FOUND &&
                     (bank.accounts[1].status = ACCOUNT_NONE,
                      tactions_transfer(&bank, &session, NULL, 1, 2, 1000L) == TACTIONS_ERR_TARGET_NOT_FOUND) &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[1].status = ACCOUNT_ACTIVE;
    bank.accounts[1].created_this_session = true;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20i", st == TACTIONS_ERR_NEW_ACCOUNT_LOCKED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[1].created_this_session = false;
    bank.accounts[1].status = ACCOUNT_DISABLED;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20j", st == TACTIONS_ERR_ACCOUNT_DISABLED &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    setup_env();
    st = tactions_transfer(&bank, &session, NULL, 1, 2, TRANSFER_LIMIT);
    CHECK("TC-T20k", st == TACTIONS_OK &&
                     session.transferred == TRANSFER_LIMIT &&
                     tactions_transfer(&bank, &session, NULL, 1, 2, 1L) == TACTIONS_ERR_SESSION_LIMIT &&
                     state_unchanged(49995L, 1, 150000L, 1, 1, 0L, TRANSFER_LIMIT, 0L, 0L, 0L));
    setup_env();
    session.role = ROLE_ADMIN;
    st = tactions_transfer(&bank, &session, "Arsenal", 1, 2, 120000L);
    CHECK("TC-T20l", st == TACTIONS_OK &&
                     bank.accounts[0].balance == 29995L &&
                     bank.accounts[1].balance == 170000L &&
                     bank.accounts[0].transaction_count == 1 &&
                     bank.accounts[1].transaction_count == 1 &&
                     session.transferred == 0L);
    setup_env();
    bank.accounts[0].balance = 2L;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1L);
    CHECK("TC-T20m", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(2L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));
    bank.accounts[0].balance = 1000L;
    st = tactions_transfer(&bank, &session, NULL, 1, 2, 1000L);
    CHECK("TC-T20n", st == TACTIONS_ERR_INSUFFICIENT_FUNDS &&
                     state_unchanged(1000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    printf("Failures: %d\n", failures);
    bank_free(&bank);
    return failures == 0 ? 0 : 1;
}
