#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "accounts.h"
#include "money.h"
#include "session.h"
#include "storage.h"
#include "transactions.h"
#include "validate.h"

#define ACCOUNTS_FILE     "data/accounts.csv"
#define TRANSACTIONS_FILE "transactions.csv"
#define LINE_LEN          256

static Bank bank; /* buyuk oldugu icin static */

/* Soruyu yazar ve bir satir okur. Girdi bittiyse false. */
static bool ask(const char *prompt, char *buf)
{
    if (prompt)
        puts(prompt);
    if (!fgets(buf, LINE_LEN, stdin))
        return false;
    buf[strcspn(buf, "\r\n")] = '\0';
    return true;
}

static bool do_login(Session *session)
{
    char type[LINE_LEN], name[LINE_LEN] = "";
    Role role = ROLE_NONE;

    if (session->role != ROLE_NONE) {
        puts("Already logged in");
        return true;
    }
    if (!ask("Session type:", type))
        return false;
    if (strcmp(type, "admin") == 0) {
        role = ROLE_ADMIN;
    } else if (strcmp(type, "standard") == 0) {
        role = ROLE_STANDARD;
        if (!ask("Name:", name))
            return false;
    }

    bank_free(&bank);
    if (storage_load_accounts(&bank, ACCOUNTS_FILE, NULL) != STORAGE_OK) {
        p