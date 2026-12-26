#include "transactions.h"
#include <string.h>

/*
 * Gecici hesap arama yardimcisi (Uye 2'nin account_find fonksiyonu main'e
 * merge edildiginde onunla degistirilecektir).
 */
static Account *findAccountByID(Bank *bank, int accountID)
{
  if (bank == NULL)
    return NULL;

  for (size_t i = 0; i < bank->account_count; i++)
  {
    if (bank->accounts[i].id == accountID)
      return &bank->accounts[i];
  }
  return NULL;
}

/*
 * tactions_calculateFee (GR-05)
 * Plan turune gore islem ucretini kurus cinsinden dondurur:
 * PLAN_SP -> FEE_SP (5 kr), PLAN_NP -> FEE_NP (10 kr), diger -> 0.
 */
Kurus tactions_calculateFee(Plan plan)
{
  if (plan == PLAN_SP)
    return FEE_SP;
  else if (plan == PLAN_NP)
    return FEE_NP;
  else
    return 0;
}

/*
 * tactions_withdrawal (FR-02, GR-03, GR-04, GR-05, GR-06, FS-02, FS-03)
 * Hesaptan para ceker. Standart oturumda WITHDRAWAL_LIMIT (500.00 TL) uygulanir;
 * Admin oturumu limitten muaftir ancak SP/NP ucreti her iki rolde de kesilir.
 */
TransactionStatus tactions_withdrawal(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus)
{
  /* 1. Oturum ve NULL kontrolu (FR-01) */
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  /* 2. Pozitif tutar kontrolu (GR-02) */
  if (amountKurus <= 0)
    return TACTIONS_ERR_INVALID_AMOUNT;

  /* 3. Hesap arama ve silinmis/bos hesap kontrolu (GR-03, FR-07) */
  Account *acc = findAccountByID(bank, accountID);
  if (!acc || acc->status == ACCOUNT_DELETED || acc->status == ACCOUNT_NONE)
    return TACTIONS_ERR_ACCOUNT_NOT_FOUND;

  /* 4. Ayni oturumda acilan hesap kilidi (FR-06) */
  if (acc->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  /* 5. Pasif hesap kontrolu (GR-03, FR-08) */
  if (acc->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  /* 6. Rol ve beklenen sahip belirleme (FR-01) */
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

  /* 7. Standart oturum cekim limiti kontrolu (GR-04); toplama yerine cikarma ile overflow korunur */
  if (session->role == ROLE_STANDARD)
  {
    if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)
      return TACTIONS_ERR_SESSION_LIMIT;
  }

  /* 8. Ucret (GR-05) ve yetersiz bakiye kontrolu (GR-03) */
  Kurus fee = tactions_calculateFee(acc->plan);
  if (acc->balance < fee || amountKurus > acc->balance - fee)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  Kurus newBalance = acc->balance - amountKurus - fee;

  /* 9. Atomiklik (GR-06): once history_add (FS-03), sonra bakiye/sayac guncelle (FS-02) */
  Transaction tx;
  memset(&tx, 0, sizeof(tx));
  tx.command = CMD_WITHDRAWAL;
  tx.account_id = acc->id;
  tx.amount = amountKurus;
  if (!history_add(bank, &tx))
    return TACTIONS_ERR_HISTORY_ALLOC;

  acc->balance = newBalance;
  acc->transaction_count += 1;
  if (session->role == ROLE_STANDARD)
    session->withdrawn += amountKurus;

  return TACTIONS_OK;
}

/*
 * tactions_deposit (FR-05, GR-03, GR-05, GR-06, FS-02, FS-03)
 * Hesaba para yatirir ve bakiyeyi aninda gunceller. Oturum limiti yoktur;
 * SP/NP ucreti kesilir, bakiye [0, BALANCE_MAX] araliginda kalmalidir.
 */
TransactionStatus tactions_deposit(Bank *bank, Session *session, const char *ownerInput, const int accountID, Kurus amountKurus)
{
  /* 1. Oturum ve NULL kontrolu (FR-01) */
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  /* 2. Pozitif tutar kontrolu (GR-02) */
  if (amountKurus <= 0)
    return TACTIONS_ERR_INVALID_AMOUNT;

  /* 3. Hesap arama ve silinmis/bos hesap kontrolu (GR-03, FR-07) */
  Account *acc = findAccountByID(bank, accountID);
  if (!acc || acc->status == ACCOUNT_DELETED || acc->status == ACCOUNT_NONE)
    return TACTIONS_ERR_ACCOUNT_NOT_FOUND;

  /* 4. Ayni oturumda acilan hesap kilidi (FR-06) */
  if (acc->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  /* 5. Pasif hesap kontrolu (GR-03, FR-08) */
  if (acc->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  /* 6. Rol ve sahip eslesme kontrolu (FR-01) */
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

  /* 7. Overflow-safe alt/ust bakiye siniri ve ucret kontrolu (GR-03, GR-05) */
  Kurus fee = tactions_calculateFee(acc->plan);
  if (amountKurus < fee && acc->balance < fee - amountKurus)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  /* Toplama yerine cikarma kullanilarak long tasma (overflow) riski onlenir */
  if (amountKurus - fee > BALANCE_MAX - acc->balance)
    return TACTIONS_ERR_BALANCE_OVERFLOW;
  Kurus newBalance = acc->balance - fee + amountKurus;

  /* 8. Atomiklik (GR-06): once history_add (FS-03), sonra bakiye/sayac guncelle (FS-02) */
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

/*
 * tactions_payBill (FR-04, GR-03, GR-04, GR-05, GR-06, FS-02, FS-03)
 * EC, CQ veya FI sirketine fatura oder. Standart oturumda her sirket icin
 * ayri PAYBILL_LIMIT (2000.00 TL) uygulanir; SP/NP ucreti kesilir.
 */
TransactionStatus tactions_payBill(Bank *bank, Session *session, const char *ownerInput, const int accountID, Company company, Kurus amountKurus)
{
  /* 1. Oturum ve NULL kontrolu (FR-01) */
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  /* 2. Fatura sirket kodu dogrulamasi (FR-04: yalnizca EC, CQ, FI) */
  if (company != COMPANY_EC && company != COMPANY_CQ && company != COMPANY_FI)
    return TACTIONS_ERR_INVALID_COMPANY;

  /* 3. Pozitif tutar kontrolu (GR-02) */
  if (amountKurus <= 0)
    return TACTIONS_ERR_INVALID_AMOUNT;

  /* 4. Hesap arama ve silinmis/bos hesap kontrolu (GR-03, FR-07) */
  Account *acc = findAccountByID(bank, accountID);
  if (!acc || acc->status == ACCOUNT_DELETED || acc->status == ACCOUNT_NONE)
    return TACTIONS_ERR_ACCOUNT_NOT_FOUND;

  /* 5. Ayni oturumda acilan hesap kilidi (FR-06) */
  if (acc->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  /* 6. Pasif hesap kontrolu (GR-03, FR-08) */
  if (acc->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  /* 7. Rol ve sahip eslesme kontrolu (FR-01) */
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

  /* 8. Sirket bazli standart oturum limiti (GR-04); cikarma ile overflow korunur */
  if (session->role == ROLE_STANDARD)
  {
    if (amountKurus > PAYBILL_LIMIT - session->paid[company])
      return TACTIONS_ERR_SESSION_LIMIT;
  }

  /* 9. Ucret (GR-05) ve yetersiz bakiye kontrolu (GR-03) */
  Kurus fee = tactions_calculateFee(acc->plan);
  if (acc->balance < fee || amountKurus > acc->balance - fee)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  Kurus newBalance = acc->balance - amountKurus - fee;

  /* 10. Atomiklik (GR-06): once history_add (FS-03), sonra bakiye/sayac/limit guncelle (FS-02) */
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

/*
 * tactions_transfer (FR-03, GR-03, GR-04, GR-05, GR-06, FS-02, FS-03)
 * Kaynak hesaptan hedef hesaba para aktarir. Standart limit TRANSFER_LIMIT (1000.00 TL);
 * ucret yalnizca kaynaktan kesilir, basarili transferde iki hesabın da sayaci +1 artar.
 */
TransactionStatus tactions_transfer(Bank *bank, Session *session, const char *ownerInput, const int sourceID, const int targetID, Kurus amountKurus)
{
  /* 1. Oturum ve NULL kontrolu (FR-01) */
  if (!bank || !session || session->role == ROLE_NONE)
    return TACTIONS_ERR_NOT_LOGGED_IN;

  /* 2. Pozitif tutar kontrolu (GR-02) */
  if (amountKurus <= 0)
    return TACTIONS_ERR_INVALID_AMOUNT;

  /* 3. Kaynak hesap arama ve durum kontrolleri (GR-03, FR-06) */
  Account *source = findAccountByID(bank, sourceID);
  if (!source || source->status == ACCOUNT_DELETED || source->status == ACCOUNT_NONE)
    return TACTIONS_ERR_ACCOUNT_NOT_FOUND;

  if (source->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  if (source->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  /* 4. Rol ve kaynak sahip eslesme kontrolu (FR-01) */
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

  /* 5. Ayni hesaba transfer kontrolu (FR-03) */
  if (sourceID == targetID)
    return TACTIONS_ERR_SAME_ACCOUNT;

  /* 6. Hedef hesap arama ve durum kontrolleri (FR-03, FR-06, GR-03) */
  Account *target = findAccountByID(bank, targetID);
  if (!target || target->status == ACCOUNT_DELETED || target->status == ACCOUNT_NONE)
    return TACTIONS_ERR_TARGET_NOT_FOUND;

  if (target->created_this_session)
    return TACTIONS_ERR_NEW_ACCOUNT_LOCKED;

  if (target->status != ACCOUNT_ACTIVE)
    return TACTIONS_ERR_ACCOUNT_DISABLED;

  /* 7. Standart oturum transfer limiti kontrolu (GR-04); cikarma ile overflow korunur */
  if (session->role == ROLE_STANDARD)
  {
    if (amountKurus > TRANSFER_LIMIT - session->transferred)
      return TACTIONS_ERR_SESSION_LIMIT;
  }

  /* 8. Kaynak bakiye/ucret (GR-03, GR-05) ve hedef tavan kontrolu (cikarma ile overflow korunur) */
  Kurus fee = tactions_calculateFee(source->plan);
  if (source->balance < fee || amountKurus > source->balance - fee)
    return TACTIONS_ERR_INSUFFICIENT_FUNDS;
  if (amountKurus > BALANCE_MAX - target->balance)
    return TACTIONS_ERR_BALANCE_OVERFLOW;

  /* 9. Atomiklik (GR-06): once history_add (FS-03), sonra iki hesabin bakiye ve sayacini guncelle (FS-02) */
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
