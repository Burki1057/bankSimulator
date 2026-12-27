
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "accounts.h"


static bool g_history_should_fail = false;
static size_t g_history_calls = 0;
static Transaction g_last_tx;

bool history_add(Bank *bank, const Transaction *transaction) {
    (void)bank;
    g_history_calls++;
    if (g_history_should_fail) {
        return false;
    }
    if (transaction != NULL) {
        g_last_tx = *transaction;
    }
    return true;
}


static Bank bank;
static Session admin_session;
static Session std_session;

static void reset_env(void) {
    memset(&bank, 0, sizeof(bank));
    memset(&admin_session, 0, sizeof(admin_session));
    memset(&std_session, 0, sizeof(std_session));
    admin_session.role = ROLE_ADMIN;
    std_session.role = ROLE_STANDARD;
    g_history_should_fail = false;
    g_history_calls = 0;
    memset(&g_last_tx, 0, sizeof(g_last_tx));
}

static void seed_account(int id, const char *owner, AccountStatus status,
                         Kurus balance, Plan plan, long tx_count) {
    Account *a = &bank.accounts[bank.account_count++];
    memset(a, 0, sizeof(*a));
    a->id = id;
    snprintf(a->owner, sizeof(a->owner), "%s", owner);
    a->status = status;
    a->balance = balance;
    a->plan = plan;
    a->transaction_count = tx_count;
    a->created_this_session = false;
}



static void test_find_and_usable(void) {
    reset_env();
    assert(account_find(&bank, 1) == NULL);
    seed_account(1, "Ahmet", ACCOUNT_ACTIVE, 10000L, PLAN_SP, 0);
    seed_account(2, "Ayse", ACCOUNT_DISABLED, 5000L, PLAN_NP, 1);
    seed_account(3, "Mehmet", ACCOUNT_DELETED, 0L, PLAN_SP, 2);

    assert(account_find(NULL, 1) == NULL);
    assert(account_find_const(NULL, 1) == NULL);
    assert(account_find(&bank, 999) == NULL);


    assert(account_find(&bank, 3) != NULL);
    assert(account_find_const(&bank, 3)->status == ACCOUNT_DELETED);

    assert(account_is_usable(NULL) == false);
    assert(account_is_usable(account_find(&bank, 1)) == true);
    assert(account_is_usable(account_find(&bank, 2)) == false);
    assert(account_is_usable(account_find(&bank, 3)) == false);
}

static void test_create(void) {
    reset_env();
    seed_account(10, "Ali", ACCOUNT_DELETED, 0L, PLAN_SP, 1);

    assert(account_create(NULL, &admin_session, 1, "Ahmet", 0L) == ACC_ERR_NULL);
    assert(account_create(&bank, NULL, 1, "Ahmet", 0L) == ACC_ERR_NULL);
    assert(account_create(&bank, &admin_session, 1, NULL, 0L) == ACC_ERR_NULL);
    assert(account_create(&bank, &std_session, 1, "Ahmet", 0L) == ACC_ERR_UNAUTHORIZED);
    assert(account_create(&bank, &admin_session, 0, "Ahmet", 0L) == ACC_ERR_INVALID_ID);
    assert(account_create(&bank, &admin_session, ACCOUNT_ID_MAX + 1, "Ahmet", 0L) == ACC_ERR_INVALID_ID);
    assert(account_create(&bank, &admin_session, 1, "   ", 0L) == ACC_ERR_INVALID_OWNER);

  
    assert(account_create(&bank, &admin_session, 1, "Ahmet", -1L) == ACC_ERR_INVALID_BALANCE);
    assert(account_create(&bank, &admin_session, 1, "Ahmet", BALANCE_MAX + 1L) == ACC_ERR_INVALID_BALANCE);

    assert(account_create(&bank, &admin_session, 20, "Ahmet", 1L) == ACC_OK);
    assert(account_create(&bank, &admin_session, 21, "Ahmet", BALANCE_MAX - 1L) == ACC_OK);

    assert(account_create(&bank, &admin_session, 1, "Ahmet", BALANCE_MIN) == ACC_OK);
    Account *a = account_find(&bank, 1);
    assert(a != NULL);
    assert(a->status == ACCOUNT_ACTIVE);
    assert(a->plan == PLAN_SP);
    assert(a->balance == 0L);
    assert(a->transaction_count == 1);     
    assert(a->created_this_session == true);  
    assert(account_is_usable(a) == false);
    assert(g_last_tx.command == CMD_CREATE);
    assert(g_last_tx.account_id == 1);

  
    assert(account_create(&bank, &admin_session, 1, "Veli", 500L) == ACC_ERR_DUPLICATE_ID);
    assert(account_create(&bank, &admin_session, 10, "Veli", 500L) == ACC_ERR_DUPLICATE_ID);

   
    assert(account_create(&bank, &admin_session, 2, "Veli", BALANCE_MAX) == ACC_OK);

  
    size_t count_before = bank.account_count;
    g_history_should_fail = true;
    assert(account_create(&bank, &admin_session, 3, "Can", 100L) == ACC_ERR_HISTORY);
    assert(bank.account_count == count_before);
    assert(account_find(&bank, 3) == NULL);
}

static void test_delete(void) {
    reset_env();
    seed_account(1, "Ahmet", ACCOUNT_ACTIVE, 50000L, PLAN_SP, 2);
    seed_account(2, "Mehmet", ACCOUNT_DISABLED, 1000L, PLAN_NP, 1);
    seed_account(3, "Ayse", ACCOUNT_DELETED, 0L, PLAN_SP, 3);
    assert(account_create(&bank, &admin_session, 4, "Yeni", 100L) == ACC_OK);

    assert(account_delete(&bank, &std_session, 1, "Ahmet") == ACC_ERR_UNAUTHORIZED);
    assert(account_delete(&bank, &admin_session, 99, "Ahmet") == ACC_ERR_NOT_FOUND);
    assert(account_delete(&bank, &admin_session, 3, "Ayse") == ACC_ERR_ALREADY_DELETED);
    assert(account_delete(&bank, &admin_session, 1, "ahmet") == ACC_ERR_OWNER_MISMATCH);
    assert(account_delete(&bank, &admin_session, 4, "Yeni") == ACC_ERR_CREATED_THIS_SESSION);

    g_history_should_fail = true;
    assert(account_delete(&bank, &admin_session, 1, "Ahmet") == ACC_ERR_HISTORY);
    assert(account_find(&bank, 1)->status == ACCOUNT_ACTIVE);
    assert(account_find(&bank, 1)->transaction_count == 2);
    g_history_should_fail = false;

    assert(account_delete(&bank, &admin_session, 1, "Ahmet") == ACC_OK);
    assert(account_find(&bank, 1)->status == ACCOUNT_DELETED);
    assert(account_find(&bank, 1)->transaction_count == 3);
    assert(g_last_tx.command == CMD_DELETE);

    assert(account_delete(&bank, &admin_session, 2, "Mehmet") == ACC_OK);
    assert(account_find(&bank, 2)->status == ACCOUNT_DELETED);
    assert(account_find(&bank, 2)->transaction_count == 2);
}

static void test_disable(void) {
    reset_env();
    seed_account(1, "Ahmet", ACCOUNT_ACTIVE, 1000L, PLAN_SP, 0);
    seed_account(2, "Mehmet", ACCOUNT_DISABLED, 1000L, PLAN_NP, 1);
    assert(account_create(&bank, &admin_session, 3, "Yeni", 100L) == ACC_OK);

    assert(account_disable(&bank, &std_session, 1, "Ahmet") == ACC_ERR_UNAUTHORIZED);
    assert(account_disable(&bank, &admin_session, 99, "Ahmet") == ACC_ERR_NOT_FOUND);
    assert(account_disable(&bank, &admin_session, 1, "Yanlis") == ACC_ERR_OWNER_MISMATCH);
    assert(account_disable(&bank, &admin_session, 3, "Yeni") == ACC_ERR_CREATED_THIS_SESSION);
    assert(account_disable(&bank, &admin_session, 2, "Mehmet") == ACC_ERR_NOT_ACTIVE);

    g_history_should_fail = true;
    assert(account_disable(&bank, &admin_session, 1, "Ahmet") == ACC_ERR_HISTORY);
    assert(account_find(&bank, 1)->status == ACCOUNT_ACTIVE);
    g_history_should_fail = false;

    assert(account_disable(&bank, &admin_session, 1, "Ahmet") == ACC_OK);
    assert(account_find(&bank, 1)->status == ACCOUNT_DISABLED);
    assert(account_find(&bank, 1)->transaction_count == 1);
    assert(g_last_tx.command == CMD_DISABLE);
}

static void test_changeplan(void) {
    reset_env();
    seed_account(1, "Ahmet", ACCOUNT_ACTIVE, 1000L, PLAN_SP, 4);
    seed_account(2, "Mehmet", ACCOUNT_DISABLED, 1000L, PLAN_SP, 1);
    assert(account_create(&bank, &admin_session, 3, "Yeni", 100L) == ACC_OK);

    assert(account_changeplan(&bank, &std_session, 1, "Ahmet") == ACC_ERR_UNAUTHORIZED);
    assert(account_changeplan(&bank, &admin_session, 99, "Ahmet") == ACC_ERR_NOT_FOUND);
    assert(account_changeplan(&bank, &admin_session, 1, "ahmet") == ACC_ERR_OWNER_MISMATCH);
    assert(account_changeplan(&bank, &admin_session, 3, "Yeni") == ACC_ERR_CREATED_THIS_SESSION);
    assert(account_changeplan(&bank, &admin_session, 2, "Mehmet") == ACC_ERR_NOT_ACTIVE);

    g_history_should_fail = true;
    assert(account_changeplan(&bank, &admin_session, 1, "Ahmet") == ACC_ERR_HISTORY);
    assert(account_find(&bank, 1)->plan == PLAN_SP);
    assert(account_find(&bank, 1)->transaction_count == 4);
    g_history_should_fail = false;

    assert(account_changeplan(&bank, &admin_session, 1, "Ahmet") == ACC_OK);
    assert(account_find(&bank, 1)->plan == PLAN_NP);
    assert(account_find(&bank, 1)->transaction_count == 5);
    assert(g_last_tx.command == CMD_CHANGEPLAN);

    assert(account_changeplan(&bank, &admin_session, 1, "Ahmet") == ACC_ERR_ALREADY_NP);
    assert(account_find(&bank, 1)->transaction_count == 5);
}
static void test_extra(void) {
    reset_env();
    seed_account(1, "Ali", ACCOUNT_DELETED, 0L, PLAN_SP, 1);

    assert(account_disable(&bank, &admin_session, 1, "Ali") == ACC_ERR_ALREADY_DELETED);
    assert(account_changeplan(&bank, &admin_session, 1, "Ali") == ACC_ERR_ALREADY_DELETED);
    assert(g_history_calls == 0);  

    assert(account_create(&bank, &admin_session, 2, "Can", 750L) == ACC_OK);
    assert(g_last_tx.amount == 750L);         
    assert(strcmp(g_last_tx.owner, "Can") == 0);
}

int main(void) {
    test_find_and_usable();
    test_create();
    test_delete();
    test_disable();
    test_changeplan();
    test_extra();
    printf("Tum accounts testleri gecti.\n");
    return 0;
}


