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

TransactionStatus tactions_deposit(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus)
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

  Kurus fee = tactions_calculateFee(acc->plan);
  if (amountKurus < fee && acc->balance < fee - amountKurus)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  if (amountKurus - fee > BALANCE_MAX - acc->balance)
    return TACTIONS_ERR_BALANCE_OVERFLOW;
  Kurus newBalance = acc->balance - fee + amountKurus;

  Transaction tx;
  memset(&tx, 0, sizeof(tx));
  tx.command = CMD_DEPOSIT;
  tx.account_id = acc->id;
  tx.amount = amountKurus;
  if (!history_add(bank, &tx))
    return TACTIONS_ERR_HISTORY_ALLOC;

  acc->balance = newBalance;
  acc->transaction_count += 1;

  return TACTIONS_OK;
}

TransactionStatus tactions_payBill(Bank *bank, Session *session, const char *ownerInput, const int accountID, Company company, Kurus amountKurus)
{
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  if (company != COMPANY_EC && company != COMPANY_CQ && company != COMPANY_FI)
    return TACTIONS_ERR_INVALID_COMPANY;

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
    if (amountKurus > PAYBILL_LIMIT - session->paid[company])
      return TACTIONS_ERR_SESSION_LIMIT;
  }

  Kurus fee = tactions_calculateFee(acc->plan);
  if (acc->balance < fee || amountKurus > acc->balance - fee)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  Kurus newBalance = acc->balance - amountKurus - fee;

  Transaction tx;
  memset(&tx, 0, sizeof(tx));
  tx.command = CMD_PAYBILL;
  tx.account_id = acc->id;
  tx.amount = amountKurus;
  tx.company = company;
  if (!history_add(bank, &tx))
    return TACTIONS_ERR_HISTORY_ALLOC;

  acc->balance = newBalance;
  acc->transaction_count += 1;
  if (session->role == ROLE_STANDARD)
    session->paid[company] += amountKurus;

  return TACTIONS_OK;
}

TransactionStatus tactions_transfer(Bank *bank, Session *session, const char *ownerInput, const int sourceID, const int targetID, Kurus amountKurus)
{
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  if (amountKurus <= 0)
    return TACTIONS_ERR_INVALID_AMOUNT;

  Account *source = findAccountByID(bank, sourceID);
  if (!source || source->status == ACCOUNT_DELETED || source->status == ACCOUNT_NONE)
    return TACTIONS_ERR_ACCOUNT_NOT_FOUND;

  if (source->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  if (source->status != ACCOUNT_ACTIVE)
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

  if (!expectedOwner || strcmp(source->owner, expectedOwner) != 0)
    return TACTIONS_ERR_OWNER_MISMATCH;

  if (sourceID == targetID)
    return TACTIONS_ERR_SAME_ACCOUNT;

  Account *target = findAccountByID(bank, targetID);
  if (!target || target->status == ACCOUNT_DELETED || target->status == ACCOUNT_NONE)
    return TACTIONS_ERR_TARGET_NOT_FOUND;

  if (target->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  if (target->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  if (session->role == ROLE_STANDARD)
  {
    if (amountKurus > TRANSFER_LIMIT - session->transferred)
      return TACTIONS_ERR_SESSION_LIMIT;
  }

  Kurus fee = tactions_calculateFee(source->plan);
  if (source->balance < fee || amountKurus > source->balance - fee)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  if (amountKurus > BALANCE_MAX - target->balance)
    return TACTIONS_ERR_BALANCE_OVERFLOW;

  Transaction tx;
  memset(&tx, 0, sizeof(tx));
  tx.command = CMD_TRANSFER;
  tx.account_id = source->id;
  tx.target_id = target->id;
  tx.amount = amountKurus;
  if (!history_add(bank, &tx))
    return TACTIONS_ERR_HISTORY_ALLOC;

  source->balance = source->balance - amountKurus - fee;
  target->balance = target->balance + amountKurus;
  source->transaction_count += 1;
  target->transaction_count += 1;
  if (session->role == ROLE_STANDARD)
    session->transferred += amountKurus;

  return TACTIONS_OK;
}