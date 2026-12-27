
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

int main(void) {
    srand(42);
    printf("Random/robustness testleri basliyor (seed=42)...\n");

    test_random_money(200);
    test_random_accounts(200);
    test_random_round_trip(100);
    test_random_broken_file(100);
    test_random_session(200);

    printf("Tum random testler basariyla tamamlandi.\n");
    return 0;
}

