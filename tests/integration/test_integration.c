/*
 * tests/integration/test_integration.c
 * Uye 3 (Burak) - Integration ve Gray-Box test paketi.
 * storage.c, validate.c, money.c ve transactions.c modulleri arasindaki veri akisini,
 * CSV yukleme/kaydetme dongusunu ve Gray-Box sinir degerlerini dogrular.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bank.h"
#include "money.h"
#include "storage.h"
#include "transactions.h"
#include "validate.h"

static Bank g_bank;
static Bank g_reloaded;
static Session g_session;

static int g_failures = 0;

static void report_tc(const char *tc, int ok, const char *detail) {
    if (ok) {
        printf("PASS %s\n", tc);
    } else {
        printf("FAIL %s: %s\n", tc, detail ? detail : "assertion failed");
        g_failures++;
    }
}

static void reset_env(void) {
    bank_free(&g_bank);
    bank_free(&g_reloaded);
    memset(&g_bank, 0, sizeof(g_bank));
    memset(&g_reloaded, 0, sizeof(g_reloaded));
    memset(&g_session, 0, sizeof(g_session));
}

static int read_file_text(const char *path, char *buf, size_t cap) {
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) return 0;
    n = fread(buf, 1, cap - 1, f);
    buf[n] = '\0';
    fclose(f);
    return 1;
}

static void write_file_text(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    if (f) {
        fwrite(text, 1, strlen(text), f);
        fclose(f);
    }
}

/* TC-I01: CSV yukleme, string/tutar dogrulama, para cekme/yatirma, kaydetme ve yeniden yukleme entegrasyonu. */
static void tc_i01(void) {
    const char *acc_path = "tmp_i01_accounts.csv";
    const char *tx_path = "tmp_i01_transactions.csv";
    size_t err_line = 99;
    Kurus amt_w = 0, amt_d = 0;
    char money_buf[32];
    char csv_buf[1024];
    int ok = 1;

    reset_env();
    write_file_text(acc_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00020,Zeynep,A,500.00,NP,1\n"
        "00010,Ali,A,1000.00,SP,0\n");

    if (storage_load_accounts(&g_bank, acc_path, &err_line) != STORAGE_OK || err_line != 0) ok = 0;
    if (!valid_account_id("00010") || !valid_owner("Ali") || !valid_company("EC")) ok = 0;
    if (!parse_amount("150.00", &amt_w) || amt_w != 15000L) ok = 0;
    if (!parse_amount("25.5", &amt_d) || amt_d != 2550L) ok = 0;

    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Ali");
    if (tactions_withdrawal(&g_bank, &g_session, NULL, 10, amt_w) != TACTIONS_OK) ok = 0;
    if (tactions_deposit(&g_bank, &g_session, NULL, 10, amt_d) != TACTIONS_OK) ok = 0;

    /* 1000.00 - 150.00 - 0.05 + 25.50 - 0.05 = 875.40 (87540 kurus) */
    format_money(g_bank.accounts[1].balance, money_buf);
    if (strcmp(money_buf, "875.40") != 0) ok = 0;

    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    if (!read_file_text(acc_path, csv_buf, sizeof(csv_buf))) ok = 0;
    if (!strstr(csv_buf, "00010,Ali,A,875.40,SP,2\n00020,Zeynep,A,500.00,NP,1\n")) ok = 0;

    if (!read_file_text(tx_path, csv_buf, sizeof(csv_buf))) ok = 0;
    if (!strstr(csv_buf, "withdrawal,00010,,,150.00,\n")) ok = 0;
    if (!strstr(csv_buf, "deposit,00010,,,25.50,\n")) ok = 0;

    if (storage_load_accounts(&g_reloaded, acc_path, &err_line) != STORAGE_OK) ok = 0;
    if (g_reloaded.account_count != 2 || g_reloaded.accounts[0].id != 10 ||
        g_reloaded.accounts[0].balance != 87540L || g_reloaded.accounts[0].transaction_count != 2) {
        ok = 0;
    }

    remove(acc_path);
    remove(tx_path);
    report_tc("TC-I01", ok, "end-to-end load/validate/tx/save/reload mismatch");
}

/* TC-I02: Gray-Box parse_amount sinir dizgileri ve deposit BALANCE_MAX tavan/tasma kontrolu. */
static void tc_i02(void) {
    const char *acc_path = "tmp_i02_accounts.csv";
    const char *tx_path = "tmp_i02_transactions.csv";
    Kurus a1 = 0, a2 = 0, a3 = 0;
    int ok = 1;

    reset_env();
    if (!parse_amount("99999.99", &a1) || a1 != BALANCE_MAX) ok = 0;
    if (!parse_amount("0.05", &a2) || a2 != 5L) ok = 0;
    if (!parse_amount("12.5", &a3) || a3 != 1250L) ok = 0;

    write_file_text(acc_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00001,Burak,A,99900.00,SP,0\n");
    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;

    g_session.role = ROLE_ADMIN;
    /* Deposit 100.04 with SP fee 0.05 -> +99.99 -> exact 99999.99 */
    if (tactions_deposit(&g_bank, &g_session, "Burak", 1, 10004L) != TACTIONS_OK) ok = 0;
    if (g_bank.accounts[0].balance != BALANCE_MAX) ok = 0;

    /* Next deposit 0.06 with SP fee 0.05 -> +0.01 -> overflow rejected (GR-06) */
    if (tactions_deposit(&g_bank, &g_session, "Burak", 1, 6L) != TACTIONS_ERR_BALANCE_OVERFLOW) ok = 0;
    if (g_bank.accounts[0].balance != BALANCE_MAX || g_bank.accounts[0].transaction_count != 1) ok = 0;
    if (g_bank.history_count != 1) ok = 0;

    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    remove(acc_path);
    remove(tx_path);
    report_tc("TC-I02", ok, "BALANCE_MAX ceiling/overflow integration failed");
}

/* TC-I03: Transfer hedef tasma reddinin GR-06 ve FS-03.5 geregi transactions.csv'ye yazilmamasi. */
static void tc_i03(void) {
    const char *acc_path = "tmp_i03_accounts.csv";
    const char *tx_path = "tmp_i03_transactions.csv";
    char tx_buf[512];
    int ok = 1;

    reset_env();
    write_file_text(acc_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00001,Ali,A,500.00,SP,0\n"
        "00002,Veli,A,99990.00,NP,0\n");
    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;

    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Ali");

    /* Target 00002 has 99990.00; transfer 10.00 -> 100000.00 > 99999.99 -> rejected */
    if (tactions_transfer(&g_bank, &g_session, NULL, 1, 2, 1000L) != TACTIONS_ERR_BALANCE_OVERFLOW) ok = 0;
    if (g_bank.accounts[0].balance != 50000L || g_bank.accounts[1].balance != 9999000L) ok = 0;
    if (g_bank.history_count != 0) ok = 0;

    /* Valid transfer 9.99 -> target 99999.99 */
    if (tactions_transfer(&g_bank, &g_session, NULL, 1, 2, 999L) != TACTIONS_OK) ok = 0;
    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    if (!read_file_text(tx_path, tx_buf, sizeof(tx_buf))) ok = 0;
    if (strcmp(tx_buf,
               "command,account_id,target_id,owner,amount,company\n"
               "transfer,00001,00002,,9.99,\n") != 0) {
        ok = 0;
    }

    remove(acc_path);
    remove(tx_path);
    report_tc("TC-I03", ok, "transfer overflow / rejected omission failed");
}

/* TC-I04: valid_company ile payBill ve transactions.csv sirket sutunu entegrasyonu. */
static void tc_i04(void) {
    const char *acc_path = "tmp_i04_accounts.csv";
    const char *tx_path = "tmp_i04_transactions.csv";
    char tx_buf[512];
    int ok = 1;

    reset_env();
    write_file_text(acc_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00005,Deniz,A,300.00,NP,0\n");
    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;

    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Deniz");

    if (!valid_company("FI") || valid_company("XX")) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 5, COMPANY_FI, 10000L) != TACTIONS_OK) ok = 0;
    if (g_bank.accounts[0].balance != 19990L) ok = 0;

    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    if (!read_file_text(tx_path, tx_buf, sizeof(tx_buf))) ok = 0;
    if (!strstr(tx_buf, "paybill,00005,,,100.00,FI\n")) ok = 0;

    remove(acc_path);
    remove(tx_path);
    report_tc("TC-I04", ok, "payBill + transactions.csv integration failed");
}

/* TC-I05: Pasif (D) ve silinmis hesaplarin transactions reddi ve CSV kayit filtresi (silinenler yazilmaz). */
static void tc_i05(void) {
    const char *acc_path = "tmp_i05_accounts.csv";
    const char *tx_path = "tmp_i05_transactions.csv";
    char acc_buf[512];
    int ok = 1;

    reset_env();
    write_file_text(acc_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00001,Ali,A,200.00,SP,0\n"
        "00002,Veli,D,100.00,SP,0\n"
        "00003,Can,A,50.00,NP,0\n");
    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;

    g_session.role = ROLE_ADMIN;
    if (tactions_withdrawal(&g_bank, &g_session, "Veli", 2, 1000L) != TACTIONS_ERR_ACCOUNT_DISABLED) ok = 0;
    g_bank.accounts[2].status = ACCOUNT_DELETED;
    if (tactions_deposit(&g_bank, &g_session, "Can", 3, 1000L) != TACTIONS_ERR_ACCOUNT_NOT_FOUND) ok = 0;

    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    if (!read_file_text(acc_path, acc_buf, sizeof(acc_buf))) ok = 0;
    if (strstr(acc_buf, "00003") != NULL) ok = 0;
    if (!strstr(acc_buf, "00002,Veli,D,100.00,SP,0\n")) ok = 0;

    remove(acc_path);
    remove(tx_path);
    report_tc("TC-I05", ok, "disabled/deleted account integration failed");
}

/* TC-I06: Bozuk CSV yuklemesinde storage_load_accounts'un Bank yapisini temiz birakmasi. */
static void tc_i06(void) {
    const char *bad_path = "tmp_i06_bad.csv";
    size_t err_line = 0;
    int ok = 1;

    reset_env();
    write_file_text(bad_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00001,Ali,A,100.00,SP,0\n"
        "00002,BadOwner,A,10.5,SP,0\n");
    if (storage_load_accounts(&g_bank, bad_path, &err_line) != STORAGE_FORMAT_ERROR) ok = 0;
    if (err_line != 3 || g_bank.account_count != 0) ok = 0;

    remove(bad_path);
    report_tc("TC-I06", ok, "malformed CSV cleanup failed");
}

int main(void) {
    tc_i01();
    tc_i02();
    tc_i03();
    tc_i04();
    tc_i05();
    tc_i06();
    reset_env();
    return g_failures == 0 ? 0 : 1;
}
