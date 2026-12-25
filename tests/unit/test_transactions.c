#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../include/transactions.h"

static Bank bank;
static Session session;

static void setup_env(Bank *bank, Session *session)
{
  bank_free(bank);
  memset(bank, 0, sizeof(*bank));
  memset(session, 0, sizeof(*session));

  bank->account_count = 1;
  bank->accounts[0].id = 1;
  bank->accounts[0].status = ACCOUNT_ACTIVE;
  bank->accounts[0].balance = 150000L;
  bank->accounts[0].plan = PLAN_SP;
  bank->accounts[0].transaction_count = 0;
  bank->accounts[0].created_this_session = false;
  strcpy(bank->accounts[0].owner, "Arsenal");

  session->role = ROLE_STANDARD;
  strcpy(session->owner, "Arsenal");
}

int main(void)
{
  //* TEST 1 - Geçerli standart çekim (Happy Path + SP ücreti + FS-02 + FS-03) 
  setup_env(&bank, &session);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 20000L) == TACTIONS_OK);
  assert(bank.accounts[0].balance == 129995L);
  assert(bank.accounts[0].transaction_count == 1);
  assert(session.withdrawn == 20000L);
  assert(bank.history_count == 1);
  assert(bank.history[0].command == CMD_WITHDRAWAL);
  assert(bank.history[0].account_id == 1);
  assert(bank.history[0].amount == 20000L);
  assert(bank.history[0].target_id == 0);
  assert(bank.history[0].company == COMPANY_NONE);

  //* TEST 2 - Oturum limiti sınır değeri (BVA) ve GR-06 değişmezlik 
  setup_env(&bank, &session);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 20000L) == TACTIONS_OK);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 30001L) == TACTIONS_ERR_SESSION_LIMIT);
  assert(bank.accounts[0].balance == 129995L);
  assert(bank.accounts[0].transaction_count == 1);
  assert(session.withdrawn == 20000L);
  assert(bank.history_count == 1);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 30000L) == TACTIONS_OK);
  assert(bank.accounts[0].balance == 99990L);
  assert(bank.accounts[0].transaction_count == 2);
  assert(session.withdrawn == 50000L);
  assert(bank.history_count == 2);

  //* TEST 3 - Ücret yüzünden yetersiz bakiye (GR-03 + GR-05 tuzağı) 
  setup_env(&bank, &session);
  bank.accounts[0].balance = 1000L;
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_INSUFFICIENT_FUNDS);
  assert(bank.accounts[0].balance == 1000L);
  assert(bank.accounts[0].transaction_count == 0);
  assert(session.withdrawn == 0L);
  assert(bank.history_count == 0);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 995L) == TACTIONS_OK);
  assert(bank.accounts[0].balance == 0L);
  assert(bank.accounts[0].transaction_count == 1);
  assert(session.withdrawn == 995L);
  assert(bank.history_count == 1);

  //* TEST 4 - Admin oturumu (Limit muafiyeti var, ama ÜCRET KESİLİR) 
  setup_env(&bank, &session);
  session.role = ROLE_ADMIN;
  assert(tactions_withdrawal(&bank, &session, "Arsenal", 1, 60000L) == TACTIONS_OK);
  assert(bank.accounts[0].balance == 89995L);
  assert(bank.accounts[0].transaction_count == 1);
  assert(session.withdrawn == 0L);
  assert(bank.history_count == 1);
  assert(tactions_withdrawal(&bank, &session, "YanlisIsim", 1, 1000L) == TACTIONS_ERR_OWNER_MISMATCH);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_OWNER_MISMATCH);
  assert(bank.accounts[0].balance == 89995L);
  assert(bank.history_count == 1);

  //* TEST 5 - Aynı oturumda yeni açılan hesap kilidi (FR-06) 
  setup_env(&bank, &session);
  bank.accounts[0].created_this_session = true;
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_NEW_ACCOUNT_LOCKED);
  assert(bank.accounts[0].balance == 150000L);
  assert(bank.accounts[0].transaction_count == 0);
  assert(bank.history_count == 0);

  //* TEST 6 - Sahip uyuşmazlığı (case-sensitive) ve pasif hesap (GR-03) 
  setup_env(&bank, &session);
  strcpy(session.owner, "arsenal");
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_OWNER_MISMATCH);
  assert(bank.accounts[0].balance == 150000L);
  assert(bank.history_count == 0);

  setup_env(&bank, &session);
  bank.accounts[0].status = ACCOUNT_DISABLED;
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_ACCOUNT_DISABLED);
  assert(bank.accounts[0].balance == 150000L);
  assert(bank.history_count == 0);

  //* TEST 7 - NP plan ücreti, geçersiz tutar, girişsiz oturum ve silinmiş/yok hesap 
  setup_env(&bank, &session);
  bank.accounts[0].plan = PLAN_NP;
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 10000L) == TACTIONS_OK);
  assert(bank.accounts[0].balance == 139990L); //* 150000 - 10000 - 10 

  setup_env(&bank, &session);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 0L) == TACTIONS_ERR_INVALID_AMOUNT);
  assert(tactions_withdrawal(&bank, &session, NULL, 1, -500L) == TACTIONS_ERR_INVALID_AMOUNT);

  session.role = ROLE_NONE;
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_NOT_LOGGED_IN);

  setup_env(&bank, &session);
  assert(tactions_withdrawal(&bank, &session, NULL, 999, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND);
  bank.accounts[0].status = ACCOUNT_DELETED;
  assert(tactions_withdrawal(&bank, &session, NULL, 1, 1000L) == TACTIONS_ERR_ACCOUNT_NOT_FOUND);

  printf("Tum withdrawal unit testleri basariyla gecti!\n");
  bank_free(&bank);
  return 0;
}