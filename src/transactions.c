#include "transactions.h"
#include <string.h>

static Account *findAccountByID(Bank *bank, int accountID) //! GEÇİCİ SELMANIN ARAMA FONK İLE DEĞİŞECEK
{
  if (bank == NULL) //*Boşsa null
    return NULL;

  for (size_t i = 0; i < bank->account_count; i++) //*Bulduysan buldun
  {
    if (bank->accounts[i].id == accountID)
      return &bank->accounts[i];
  }
  return NULL; //*Hiç bulamadıysan null;
}

Kurus tactions_calculateFee(Plan plan)
{
  if (plan == PLAN_SP)
    return FEE_SP;
  else if (plan == PLAN_NP)
    return FEE_NP;
  else
    return 0;
}

TransactionStatus tactions_withdrawal(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus)
{
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  if (amountKurus <= 0)
    return TACTIONS_ERR_INVALID_AMOUNT;

  Account *acc = findAccountByID(bank, accountID);
  if (!acc || acc->status == ACCOUNT_DELETED || acc->status == ACCOUNT_NONE)
    return TACTIONS_ERR_ACCOUNT_NOT_FOUND;

  if (acc->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  if (acc->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  const char *expectedOwner = NULL;
  if (session->role == ROLE_STANDARD)
  {
    expectedOwner = session->owner;
  }
  else if (session->role == ROLE_ADMIN)
  {
    expectedOwner = ownerInput;
  }
  else
  {
    return TACTIONS_ERR_ROLE_NOT_FOUND;
  }

  if (!expectedOwner || strcmp(acc->owner, expectedOwner) != 0)
    return TACTIONS_ERR_OWNER_MISMATCH;

  if (session->role == ROLE_STANDARD)
  {
    if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)
      return TACTIONS_ERR_SESSION_LIMIT;
  }

  Kurus fee = tactions_calculateFee(acc->plan);
  if (acc->balance < fee || amountKurus > acc->balance - fee)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  Kurus newBalance = acc->balance - amountKurus - fee;

  Transaction tx;
  memset(&tx, 0, sizeof(tx)); //! Neden böyle kontrol, neden pointer değil
  tx.command = CMD_WITHDRAWAL;
  tx.account_id = acc->id;
  tx.amount = amountKurus;
  if (!history_add(bank, &tx))
    return TACTIONS_ERR_HISTORY_ALLOC;

  acc->balance = newBalance;
  acc->transaction_count += 1;
  if (session->role == ROLE_STANDARD)
    session->withdrawn += amountKurus;

  return TACTIONS_OK; //* :)
}