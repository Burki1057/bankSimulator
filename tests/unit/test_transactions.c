#include <stdio.h>
#include <string.h>

#include "transactions.h"

static Bank bank;
static Session session;
static int failures = 0;

#define CHECK(id, condition)                                  \
    do {                                                      \
        if (condition) {                                      \
            printf("PASS %s\n", id);                          \
        } else {                                              \
            printf("FAIL %s (line %d)\n", id, __LINE__);      \
            failures++;                                       \
        }                                                     \
    } while (0)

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

    /* TC-T01: Fee calculation SP (5L) and NP (10L) */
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

    session.role = (Role)99;
    st = tactions_withdrawal(&bank, &session, NULL, 1, 1000L);
    CHECK("TC-T07h", st == TACTIONS_ERR_ROLE_NOT_FOUND &&
                     state_unchanged(150000L, 0, 50000L, 0, 0, 0L, 0L, 0L, 0L, 0L));

    /* TC-T08: Deposit happy path (SP & NP fees) */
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

    /* TC-T11: Transfer happy path (dual transaction_count increment) */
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

    /* TC-T13: PayBill happy path & per-company (EC, CQ, FI) independence */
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

    printf("Failures: %d\n", failures);
    bank_free(&bank);
    return failures == 0 ? 0 : 1;
}
