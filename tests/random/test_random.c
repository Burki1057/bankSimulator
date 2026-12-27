#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bank.h"
#include "accounts.h"
#include "money.h"
#include "validate.h"
#include "storage.h"
#include "session.h"
#include "transactions.h"

static Bank bank;

static void rand_str(char *buf, int max_len) {
    const char charset[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-_'\"\t\n!";
    int len = rand() % max_len;
    for (int i = 0; i < len; i++) {
        buf[i] = charset[rand() % (int)(sizeof(charset) - 1)];
    }
    buf[len] = '\0';
}

static void test_random_money(int iterations) {
    int passed = 0;
    for (int i = 0; i < iterations; i++) {
        char input[32];
        long kurus = -1;

        if (i % 2 == 0) {
            long lira = rand() % 100000L;
            long kr = rand() % 100L;
            snprintf(input, sizeof(input), "%ld.%02ld", lira, kr);

            int ok = parse_amount(input, &kurus);
            assert(ok == 1);
            assert(kurus == lira * 100L + kr);

            char formatted[32];
            format_money(kurus, formatted);
            assert(strcmp(formatted, input) == 0);
        } else {
            rand_str(input, (int)sizeof(input));
            int ok = parse_amount(input, &kurus);
            if (ok == 1) {
                assert(kurus >= BALANCE_MIN && kurus <= BALANCE_MAX);
            }
        }
        passed++;
    }
    printf("[OK] test_random_money: %d/%d senaryo gecti.\n", passed, iterations);
}

static void test_random_accounts(int iterations) {
    memset(&bank, 0, sizeof(bank));
    Session admin = {0};
    admin.role = ROLE_ADMIN;

    Session std_user = {0};
    std_user.role = ROLE_STANDARD;

    int passed = 0;
    for (int i = 0; i < iterations; i++) {
        int id = (rand() % (ACCOUNT_ID_MAX + 100)) - 50;
        Kurus bal = (Kurus)(rand() % (int)(BALANCE_MAX + 50000L)) - 25000L;
        char owner[OWNER_SIZE];
        rand_str(owner, 25);

        const Session *s = (rand() % 5 == 0) ? &std_user : &admin;
        AccountResult r = account_create(&bank, s, id, owner, bal);

        if (r == ACC_OK) {
            assert(s->role == ROLE_ADMIN);
            assert(id >= ACCOUNT_ID_MIN && id <= ACCOUNT_ID_MAX);
            assert(valid_owner(owner));
            assert(bal >= BALANCE_MIN && bal <= BALANCE_MAX);

            Account *a = account_find(&bank, id);
            assert(a != NULL);
            assert(a->balance == bal);
            assert(a->status == ACCOUNT_ACTIVE);
            assert(a->created_this_session == true);
            assert(!account_is_usable(a));

            assert(account_create(&bank, &admin, id, owner, bal) == ACC_ERR_DUPLICATE_ID);
        } else {
            assert(r != ACC_OK);
        }
        passed++;
    }

    for (size_t i = 0; i < bank.account_count && i < 50; i++) {
        int id = bank.accounts[i].id;
        const char *owner = bank.accounts[i].owner;
        assert(account_delete(&bank, &admin, id, owner) == ACC_ERR_CREATED_THIS_SESSION);
        assert(account_disable(&bank, &admin, id, owner) == ACC_ERR_CREATED_THIS_SESSION);
        assert(account_changeplan(&bank, &admin, id, owner) == ACC_ERR_CREATED_THIS_SESSION);
    }

    size_t opened = bank.account_count;
    bank_free(&bank);
    printf("[OK] test_random_accounts: %d/%d senaryo gecti (toplam %zu hesap acildi).\n",
           passed, iterations, opened);
}

static void test_random_session(int iterations) {
    Session s = {0};
    int passed = 0;
    for (int i = 0; i < iterations; i++) {
        char owner[OWNER_SIZE];
        rand_str(owner, 25);
        Role role = (Role)(rand() % 3);
        Session before = s;

        if (rand() % 3 == 0) {
            bool ok = session_logout(&s);
            assert(ok == (before.role != ROLE_NONE));
            assert(s.role == ROLE_NONE && s.withdrawn == 0);
        } else {
            bool expected = before.role == ROLE_NONE &&
                (role == ROLE_ADMIN ||
                 (role == ROLE_STANDARD && valid_owner(owner)));
            bool ok = session_login(&s, role, owner);
            assert(ok == expected);
            if (ok) {
                assert(s.role == role);
                assert(strcmp(s.owner, role == ROLE_ADMIN ? "" : owner) == 0);
                s.withdrawn = 100;
            } else {
                assert(memcmp(&s, &before, sizeof s) == 0); /* GR-06 */
            }
        }
        passed++;
    }
    printf("[OK] test_random_session: %d/%d senaryo gecti.\n", passed, iterations);
}

#define RANDOM_FILE "random_accounts.csv"
#define MAX_RANDOM  20

static Bank loaded;

static long rand_up_to(long max) {
    long wide = (long)(rand() % 32768) * 32768L + rand() % 32768;
    return wide % (max + 1);
}

static void rand_bank(int count) {
    static const char *const parts[] = { "a", "e", "n", "r", "B", " ", "\xC5\x9F" };

    memset(&bank, 0, sizeof(bank));
    while (bank.account_count < (size_t)count) {
        int id = (int)rand_up_to(ACCOUNT_ID_MAX - 1) + 1;
        if (account_find(&bank, id) != NULL) continue;

        Account *a = &bank.accounts[bank.account_count++];
        a->id = id;
        strcpy(a->owner, "A");
        for (int n = rand() % 20; n > 0; n--) strcat(a->owner, parts[rand() % 7]);
        a->status = (rand() % 2 == 0) ? ACCOUNT_ACTIVE : ACCOUNT_DISABLED;
        a->balance = rand_up_to(BALANCE_MAX);
        a->plan = (rand() % 2 == 0) ? PLAN_SP : PLAN_NP;
        a->transaction_count = rand_up_to(1000);
    }
}

static void test_random_round_trip(int iterations) {
    for (int i = 0; i < iterations; i++) {
        rand_bank(rand() % (MAX_RANDOM + 1));

        assert(storage_save_accounts(&bank, RANDOM_FILE) == STORAGE_OK);
        assert(storage_load_accounts(&loaded, RANDOM_FILE, NULL) == STORAGE_OK);
        assert(loaded.account_count == bank.account_count);

        for (size_t k = 0; k < loaded.account_count; k++) {
            const Account *got = &loaded.accounts[k];
            const Account *want = account_find(&bank, got->id);

            assert(k == 0 || loaded.accounts[k - 1].id < got->id);
            assert(want != NULL);
            assert(strcmp(got->owner, want->owner) == 0);
            assert(got->status == want->status);
            assert(got->balance == want->balance);
            assert(got->plan == want->plan);
            assert(got->transaction_count == want->transaction_count);
        }
    }
    printf("[OK] test_random_round_trip: %d/%d senaryo gecti.\n",
           iterations, iterations);
}

static void test_random_broken_file(int iterations) {
    static const char *const broken[] = {
        "abcde,Can,A,1.00,SP,0",
        "09999,,A,1.00,SP,0",
        "09999,Can,X,1.00,SP,0",
        "09999,Can,A,1.5,SP,0",
        "09999,Can,A,100000.00,SP,0",
        "09999,Can,A,1.00,XP,0",
        "09999,Can,A,1.00,SP,-1",
        "09999,Can,A,1.00,SP"
    };

    for (int i = 0; i < iterations; i++) {
        int good = rand() % 10;
        int kind = rand() % 8;
        size_t error_line = 0;
        FILE *file = fopen(RANDOM_FILE, "wb");

        assert(file != NULL);
        fputs("account_id,owner,status,balance,plan,transaction_count\n", file);
        for (int k = 1; k <= good; k++) {
            fprintf(file, "%05d,Ali,A,1.00,SP,0\n", k);
        }
        fprintf(file, "%s\n", broken[kind]);
        fclose(file);

        assert(storage_load_accounts(&loaded, RANDOM_FILE, &error_line)
               == STORAGE_FORMAT_ERROR);
        assert(error_line == (size_t)good + 2);
        assert(loaded.account_count == 0);
    }
    printf("[OK] test_random_broken_file: %d/%d senaryo gecti.\n",
           iterations, iterations);
}

/* =========================================================================
 * Uye 3 (Burak): Para islemleri (withdrawal, deposit, transfer, payBill)
 * icin sabit seed (srand(42)) altinda 300 rastgele shotgun senaryosu.
 * GR-06 (reddedilen islemde tam durum degismezligi), GR-04 (standart limitler)
 * ve GR-03/FS-03 (bakiye sinirlari ve gecmis tutarliligi) degismezlerini dogrular.
 * ========================================================================= */
static Bank tx_snap_bank;
static Session tx_session;
static Session tx_snap_session;

/* Ortak Bank ve oturum durumunu 5 farkli hesap durumuyla (aktif/pasif/kilitli/silinmis) kurar. */
static void tx_init_bank(void) {
    bank_free(&bank);
    memset(&bank, 0, sizeof(bank));
    memset(&tx_session, 0, sizeof(tx_session));

    bank.account_count = 5;

    bank.accounts[0].id = 1;
    bank.accounts[0].status = ACCOUNT_ACTIVE;
    bank.accounts[0].balance = 250000L;
    bank.accounts[0].plan = PLAN_SP;
    strcpy(bank.accounts[0].owner, "Ali");

    bank.accounts[1].id = 2;
    bank.accounts[1].status = ACCOUNT_ACTIVE;
    bank.accounts[1].balance = 150000L;
    bank.accounts[1].plan = PLAN_NP;
    strcpy(bank.accounts[1].owner, "Veli");

    bank.accounts[2].id = 3;
    bank.accounts[2].status = ACCOUNT_DISABLED;
    bank.accounts[2].balance = 50000L;
    bank.accounts[2].plan = PLAN_SP;
    strcpy(bank.accounts[2].owner, "Ali");

    bank.accounts[3].id = 4;
    bank.accounts[3].status = ACCOUNT_ACTIVE;
    bank.accounts[3].balance = 80000L;
    bank.accounts[3].plan = PLAN_SP;
    bank.accounts[3].created_this_session = true;
    strcpy(bank.accounts[3].owner, "Ali");

    bank.accounts[4].id = 5;
    bank.accounts[4].status = ACCOUNT_DELETED;
    bank.accounts[4].balance = 10000L;
    bank.accounts[4].plan = PLAN_NP;
    strcpy(bank.accounts[4].owner, "Silinen");
}

/* Islem oncesi Bank ve Session durumunun bellek kopyasini alir (GR-06 karsilastirmasi). */
static void tx_snapshot_state(void) {
    memcpy(&tx_snap_bank, &bank, sizeof(Bank));
    memcpy(&tx_snap_session, &tx_session, sizeof(Session));
}

/* Reddedilen islem sonrasi hicbir verinin degismedigini dogrular (GR-06). */
static int tx_snapshots_equal(void) {
    if (memcmp(tx_snap_bank.accounts, bank.accounts,
               bank.account_count * sizeof(Account)) != 0) {
        return 0;
    }
    if (tx_snap_bank.account_count != bank.account_count) return 0;
    if (tx_snap_bank.history_count != bank.history_count) return 0;
    if (memcmp(&tx_snap_session, &tx_session, sizeof(Session)) != 0) return 0;
    return 1;
}

/* Sinir degerleri ile rastgele pozitif kurus tutarlarini karisik olarak uretir. */
static Kurus tx_pick_amount(void) {
    static const Kurus boundary_amounts[] = {
        -100L, 0L, 1L, 5L, 10L, 50000L, 50001L, 100000L, 200000L, 9999999L
    };
    int r = rand();
    if ((r % 3) == 0) {
        return boundary_amounts[r % (int)(sizeof(boundary_amounts) / sizeof(boundary_amounts[0]))];
    }
    return (Kurus)((r % 60000) + 1);
}

/* N adet rastgele para islemi calistirip GR-06, GR-03, GR-04 ve FS-03 degismezlerini denetler. */
static void test_random_transactions(int iterations) {
    static const char *owners[] = { "Ali", "Veli", "Other", "" };
    int passed = 0;

    for (int i = 0; i < iterations; i++) {
        if (i == 0 || i == iterations / 2) {
            tx_init_bank();
        }

        int op = rand() % 4;
        int acc_id = (rand() % 6) + 1; /* 1..5 + eksik 6 */
        int tgt_id = (rand() % 6) + 1;
        Kurus amt = tx_pick_amount();
        Company comp = (Company)(rand() % (COMPANY_COUNT + 1));
        const char *owner_in = NULL;
        TransactionStatus st;
        size_t prev_hist = bank.history_count;

        int role_pick = rand() % 8;
        if (role_pick == 0) {
            tx_session.role = ROLE_NONE;
            tx_session.owner[0] = '\0';
        } else if (role_pick <= 2) {
            tx_session.role = ROLE_ADMIN;
            tx_session.owner[0] = '\0';
            owner_in = owners[rand() % 4];
        } else {
            tx_session.role = ROLE_STANDARD;
            strcpy(tx_session.owner, (rand() % 2) == 0 ? "Ali" : "Veli");
        }

        tx_snapshot_state();

        if (op == 0) {
            st = tactions_withdrawal(&bank, &tx_session, owner_in, acc_id, amt);
        } else if (op == 1) {
            st = tactions_deposit(&bank, &tx_session, owner_in, acc_id, amt);
        } else if (op == 2) {
            st = tactions_transfer(&bank, &tx_session, owner_in, acc_id, tgt_id, amt);
        } else {
            st = tactions_payBill(&bank, &tx_session, owner_in, acc_id, comp, amt);
        }

        if (st != TACTIONS_OK) {
            assert(tx_snapshots_equal());
        } else {
            assert(bank.history_count == prev_hist + 1);
            for (size_t k = 0; k < bank.account_count; k++) {
                assert(bank.accounts[k].balance >= BALANCE_MIN &&
                       bank.accounts[k].balance <= BALANCE_MAX);
            }
            if (tx_session.role == ROLE_STANDARD) {
                assert(tx_session.withdrawn <= WITHDRAWAL_LIMIT);
                assert(tx_session.transferred <= TRANSFER_LIMIT);
                for (int c = COMPANY_EC; c < COMPANY_COUNT; c++) {
                    assert(tx_session.paid[c] <= PAYBILL_LIMIT);
                }
            }
        }
        passed++;
    }

    bank_free(&bank);
    printf("[OK] test_random_transactions: %d/%d senaryo gecti.\n", passed, iterations);
}

int main(void) {
    srand(42);
    printf("Random/robustness testleri basliyor (seed=42)...\n");

    test_random_money(200);
    test_random_accounts(200);
    test_random_round_trip(100);
    test_random_broken_file(100);
    test_random_session(200);
    test_random_transactions(300);

    printf("Tum random testler basariyla tamamlandi.\n");
    return 0;
}
