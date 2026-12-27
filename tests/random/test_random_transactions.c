/*
 * tests/random/test_random_transactions.c
 * Uye 3 (Burak) - Sabit seed (20261225u) ile deterministik Random/Shotgun test paketi.
 * 300 rastgele para islemi boyunca GR-06 (reddedilen islemde tam durum degismezligi)
 * ve GR-03/FS-03 (bakiye sinirlari ve gecmis tutarliligi) degismezlerini dogrular.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bank.h"
#include "transactions.h"

static Bank g_bank;
static Bank g_snap_bank;
static Session g_session;
static Session g_snap_session;
static int g_failures = 0;

static uint32_t g_rng_state = 20261225u;

/* Deterministik xorshift32 PRNG: tum platformlarda ayni sabit seed dizisini uretir. */
static uint32_t next_u32(void) {
    uint32_t x = g_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng_state = x;
    return x;
}

static void report_tc(const char *tc, int ok, const char *detail) {
    if (ok) {
        printf("PASS %s\n", tc);
    } else {
        printf("FAIL %s: %s\n", tc, detail ? detail : "assertion failed");
        g_failures++;
    }
}

static void init_random_bank(void) {
    bank_free(&g_bank);
    memset(&g_bank, 0, sizeof(g_bank));
    memset(&g_session, 0, sizeof(g_session));

    g_bank.account_count = 5;

    g_bank.accounts[0].id = 1;
    g_bank.accounts[0].status = ACCOUNT_ACTIVE;
    g_bank.accounts[0].balance = 250000L;
    g_bank.accounts[0].plan = PLAN_SP;
    strcpy(g_bank.accounts[0].owner, "Ali");

    g_bank.accounts[1].id = 2;
    g_bank.accounts[1].status = ACCOUNT_ACTIVE;
    g_bank.accounts[1].balance = 150000L;
    g_bank.accounts[1].plan = PLAN_NP;
    strcpy(g_bank.accounts[1].owner, "Veli");

    g_bank.accounts[2].id = 3;
    g_bank.accounts[2].status = ACCOUNT_DISABLED;
    g_bank.accounts[2].balance = 50000L;
    g_bank.accounts[2].plan = PLAN_SP;
    strcpy(g_bank.accounts[2].owner, "Ali");

    g_bank.accounts[3].id = 4;
    g_bank.accounts[3].status = ACCOUNT_ACTIVE;
    g_bank.accounts[3].balance = 80000L;
    g_bank.accounts[3].plan = PLAN_SP;
    g_bank.accounts[3].created_this_session = true;
    strcpy(g_bank.accounts[3].owner, "Ali");

    g_bank.accounts[4].id = 5;
    g_bank.accounts[4].status = ACCOUNT_DELETED;
    g_bank.accounts[4].balance = 10000L;
    g_bank.accounts[4].plan = PLAN_NP;
    strcpy(g_bank.accounts[4].owner, "Deleted");
}

/* Islem oncesi Bank ve Session durumunun bellek kopyasini alir (GR-06 karsilastirmasi icin). */
static void snapshot_state(void) {
    memcpy(&g_snap_bank, &g_bank, sizeof(Bank));
    memcpy(&g_snap_session, &g_session, sizeof(Session));
}

static int snapshots_equal(void) {
    if (memcmp(g_snap_bank.accounts, g_bank.accounts,
               g_bank.account_count * sizeof(Account)) != 0) {
        return 0;
    }
    if (g_snap_bank.account_count != g_bank.account_count) return 0;
    if (g_snap_bank.history_count != g_bank.history_count) return 0;
    if (memcmp(&g_snap_session, &g_session, sizeof(Session)) != 0) return 0;
    return 1;
}

static Kurus pick_amount(void) {
    static const Kurus boundary_amounts[] = {
        -100L, 0L, 1L, 5L, 10L, 50000L, 50001L, 100000L, 200000L, 9999999L
    };
    uint32_t r = next_u32();
    if ((r % 3u) == 0u) {
        return boundary_amounts[r % (sizeof(boundary_amounts) / sizeof(boundary_amounts[0]))];
    }
    return (Kurus)((r % 60000u) + 1u);
}

/* Rastgele secilen N adet para islemini calistirir; hata veya basari degismezlerini denetler. */
static int run_shotgun(int iterations) {
    static const char *owners[] = { "Ali", "Veli", "Other", "" };
    int i;

    for (i = 0; i < iterations; i++) {
        uint32_t op = next_u32() % 4u;
        int acc_id = (int)((next_u32() % 6u) + 1u); /* 1..5 + missing 6 */
        int tgt_id = (int)((next_u32() % 6u) + 1u);
        Kurus amt = pick_amount();
        Company comp = (Company)(next_u32() % (COMPANY_COUNT + 1));
        const char *owner_in = NULL;
        TransactionStatus st;
        size_t prev_hist = g_bank.history_count;

        if ((next_u32() % 4u) == 0u) {
            g_session.role = ROLE_ADMIN;
            g_session.owner[0] = '\0';
            owner_in = owners[next_u32() % 4u];
        } else {
            g_session.role = ROLE_STANDARD;
            strcpy(g_session.owner, (next_u32() % 2u) == 0u ? "Ali" : "Veli");
            owner_in = NULL;
        }

        snapshot_state();

        if (op == 0u) {
            st = tactions_withdrawal(&g_bank, &g_session, owner_in, acc_id, amt);
        } else if (op == 1u) {
            st = tactions_deposit(&g_bank, &g_session, owner_in, acc_id, amt);
        } else if (op == 2u) {
            st = tactions_transfer(&g_bank, &g_session, owner_in, acc_id, tgt_id, amt);
        } else {
            st = tactions_payBill(&g_bank, &g_session, owner_in, acc_id, comp, amt);
        }

        if (st != TACTIONS_OK) {
            if (!snapshots_equal()) return 0;
        } else {
            size_t k;
            if (g_bank.history_count != prev_hist + 1) return 0;
            for (k = 0; k < g_bank.account_count; k++) {
                if (g_bank.accounts[k].balance < BALANCE_MIN ||
                    g_bank.accounts[k].balance > BALANCE_MAX) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

int main(void) {
    g_rng_state = 20261225u;
    init_random_bank();
    report_tc("TC-R01", run_shotgun(150), "shotgun phase 1 invariant failed");

    init_random_bank();
    report_tc("TC-R02", run_shotgun(150), "shotgun phase 2 invariant failed");

    bank_free(&g_bank);
    return g_failures == 0 ? 0 : 1;
}
