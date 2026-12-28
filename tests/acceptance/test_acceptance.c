/*
 * tests/acceptance/test_acceptance.c
 * Uye 3 (Burak) - Acceptance (Kabul) test paketi.
 * Sartname Bolum 4.3 (Ahmet-Mehmet-Ayse), standart oturum limitleri,
 * Admin muafiyeti/ucretleri ve EOF/iptal senaryolarini dogrular.
 */
#include <stdio.h>
#include <string.h>

#include "bank.h"
#include "storage.h"
#include "transactions.h"

static Bank g_bank;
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
    memset(&g_bank, 0, sizeof(g_bank));
    memset(&g_session, 0, sizeof(g_session));
}

static void write_file_text(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    if (f) {
        fwrite(text, 1, strlen(text), f);
        fclose(f);
    }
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

/* TC-A01: Sartname Bolum 4.3 Ahmet-Mehmet-Ayse standart oturum kabul testi (300.01 TL limit asim reddi ve GR-06 koruma dahil) ve birebir CSV cikti kontrolu. */
static void tc_a01(void) {
    const char *acc_path = "tmp_a01_accounts.csv";
    const char *tx_path = "tmp_a01_transactions.csv";
    char acc_buf[1024];
    char tx_buf[1024];
    int ok = 1;

    reset_env();
    write_file_text(acc_path,
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00001,Ahmet,A,1500.00,SP,0\n"
        "00002,Mehmet,A,300.00,NP,0\n"
        "00003,Ayse,D,50.00,SP,0\n");

    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;

    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Ahmet");

    if (tactions_withdrawal(&g_bank, &g_session, NULL, 1, 20000L) != TACTIONS_OK) ok = 0;
    /* Bolum 4.3 adimi: ikinci 300.01 TL (30001 kr) cekim denemesi 500.00 TL oturum limitini asar -> reddedilir ve GR-06 korunur */
    if (tactions_withdrawal(&g_bank, &g_session, NULL, 1, 30001L) != TACTIONS_ERR_SESSION_LIMIT) ok = 0;
    if (g_bank.accounts[0].balance != 129995L ||
        g_bank.accounts[0].transaction_count != 1 ||
        g_session.withdrawn != 20000L ||
        g_bank.history_count != 1) {
        ok = 0;
    }
    if (tactions_transfer(&g_bank, &g_session, NULL, 1, 2, 10000L) != TACTIONS_OK) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_EC, 5000L) != TACTIONS_OK) ok = 0;

    if (g_bank.accounts[0].balance != 114985L || g_bank.accounts[0].transaction_count != 3) ok = 0;
    if (g_bank.accounts[1].balance != 40000L || g_bank.accounts[1].transaction_count != 1) ok = 0;
    if (g_bank.accounts[2].balance != 5000L || g_bank.accounts[2].transaction_count != 0) ok = 0;

    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    if (!read_file_text(acc_path, acc_buf, sizeof(acc_buf))) ok = 0;
    if (strcmp(acc_buf,
               "account_id,owner,status,balance,plan,transaction_count\n"
               "00001,Ahmet,A,1149.85,SP,3\n"
               "00002,Mehmet,A,400.00,NP,1\n"
               "00003,Ayse,D,50.00,SP,0\n") != 0) {
        ok = 0;
    }

    if (!read_file_text(tx_path, tx_buf, sizeof(tx_buf))) ok = 0;
    if (strcmp(tx_buf,
               "command,account_id,target_id,owner,amount,company\n"
               "withdrawal,00001,,,200.00,\n"
               "transfer,00001,00002,,100.00,\n"
               "paybill,00001,,,50.00,EC\n") != 0) {
        ok = 0;
    }

    remove(acc_path);
    remove(tx_path);
    report_tc("TC-A01", ok, "Spec Section 4.3 Ahmet-Mehmet-Ayse mismatch");
}

/* TC-A02: Standart musteri oturum limitleri (500/1000/sirket basi 2000 TL) ve +0.01 TL asim reddi. */
static void tc_a02(void) {
    int ok = 1;
    reset_env();

    g_bank.account_count = 2;
    g_bank.accounts[0].id = 1;
    g_bank.accounts[0].status = ACCOUNT_ACTIVE;
    g_bank.accounts[0].balance = 900000L;
    g_bank.accounts[0].plan = PLAN_SP;
    strcpy(g_bank.accounts[0].owner, "Ahmet");

    g_bank.accounts[1].id = 2;
    g_bank.accounts[1].status = ACCOUNT_ACTIVE;
    g_bank.accounts[1].balance = 10000L;
    g_bank.accounts[1].plan = PLAN_NP;
    strcpy(g_bank.accounts[1].owner, "Mehmet");

    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Ahmet");

    if (tactions_withdrawal(&g_bank, &g_session, NULL, 1, WITHDRAWAL_LIMIT) != TACTIONS_OK) ok = 0;
    if (tactions_withdrawal(&g_bank, &g_session, NULL, 1, 1L) != TACTIONS_ERR_SESSION_LIMIT) ok = 0;

    if (tactions_transfer(&g_bank, &g_session, NULL, 1, 2, TRANSFER_LIMIT) != TACTIONS_OK) ok = 0;
    if (tactions_transfer(&g_bank, &g_session, NULL, 1, 2, 1L) != TACTIONS_ERR_SESSION_LIMIT) ok = 0;

    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_EC, PAYBILL_LIMIT) != TACTIONS_OK) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_EC, 1L) != TACTIONS_ERR_SESSION_LIMIT) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_CQ, PAYBILL_LIMIT) != TACTIONS_OK) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_CQ, 1L) != TACTIONS_ERR_SESSION_LIMIT) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_FI, PAYBILL_LIMIT) != TACTIONS_OK) ok = 0;
    if (tactions_payBill(&g_bank, &g_session, NULL, 1, COMPANY_FI, 1L) != TACTIONS_ERR_SESSION_LIMIT) ok = 0;

    if (g_bank.history_count != 5) ok = 0;
    report_tc("TC-A02", ok, "standard session limits failed");
}

/* TC-A03: Admin oturumunda limit muafiyeti, zorunlu SP/NP ucret kesintisi ve sahip dogrulamasi. */
static void tc_a03(void) {
    int ok = 1;
    reset_env();

    g_bank.account_count = 2;
    g_bank.accounts[0].id = 1;
    g_bank.accounts[0].status = ACCOUNT_ACTIVE;
    g_bank.accounts[0].balance = 500000L;
    g_bank.accounts[0].plan = PLAN_SP;
    strcpy(g_bank.accounts[0].owner, "Ahmet");

    g_bank.accounts[1].id = 2;
    g_bank.accounts[1].status = ACCOUNT_ACTIVE;
    g_bank.accounts[1].balance = 500000L;
    g_bank.accounts[1].plan = PLAN_NP;
    strcpy(g_bank.accounts[1].owner, "Mehmet");

    g_session.role = ROLE_ADMIN;

    /* Exceeds standard withdrawal limit (600.00) -> allowed for admin, SP fee 0.05 */
    if (tactions_withdrawal(&g_bank, &g_session, "Ahmet", 1, 60000L) != TACTIONS_OK) ok = 0;
    if (g_bank.accounts[0].balance != 439995L) ok = 0;

    /* Wrong owner for admin -> rejected */
    if (tactions_withdrawal(&g_bank, &g_session, "Mehmet", 1, 1000L) != TACTIONS_ERR_OWNER_MISMATCH) ok = 0;

    /* NP fee 0.10 */
    if (tactions_deposit(&g_bank, &g_session, "Mehmet", 2, 10000L) != TACTIONS_OK) ok = 0;
    if (g_bank.accounts[1].balance != 509990L) ok = 0;

    report_tc("TC-A03", ok, "admin unlimited/fee/owner verification failed");
}

/* TC-A04: Logout oncesi EOF iptali (diskteki CSV degismez) ve tumu reddedilen oturum (yalnizca baslik). */
static void tc_a04(void) {
    const char *acc_path = "tmp_a04_accounts.csv";
    const char *tx_path = "tmp_a04_transactions.csv";
    const char *initial_acc =
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00001,Ahmet,A,100.00,SP,0\n";
    char buf[512];
    int ok = 1;

    reset_env();
    write_file_text(acc_path, initial_acc);
    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;

    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Ahmet");
    if (tactions_deposit(&g_bank, &g_session, NULL, 1, 5000L) != TACTIONS_OK) ok = 0;
    /* Simulated EOF before logout: do not call storage_save_session */
    if (!read_file_text(acc_path, buf, sizeof(buf)) || strcmp(buf, initial_acc) != 0) ok = 0;

    /* All-rejected session -> header-only transactions.csv */
    reset_env();
    if (storage_load_accounts(&g_bank, acc_path, NULL) != STORAGE_OK) ok = 0;
    g_session.role = ROLE_STANDARD;
    strcpy(g_session.owner, "Ahmet");
    if (tactions_withdrawal(&g_bank, &g_session, NULL, 1, 20000L) != TACTIONS_ERR_INSUFFICIENT_FUNDS) ok = 0;
    if (storage_save_session(&g_bank, acc_path, tx_path) != STORAGE_OK) ok = 0;
    if (!read_file_text(tx_path, buf, sizeof(buf))) ok = 0;
    if (strcmp(buf, "command,account_id,target_id,owner,amount,company\n") != 0) ok = 0;

    remove(acc_path);
    remove(tx_path);
    report_tc("TC-A04", ok, "aborted / all-rejected session check failed");
}

int main(void) {
    tc_a01();
    tc_a02();
    tc_a03();
    tc_a04();
    reset_env();
    return g_failures == 0 ? 0 : 1;
}
