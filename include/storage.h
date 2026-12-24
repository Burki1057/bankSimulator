/**
 * @file storage.h
 * @brief Loading and saving of the CSV files (FS-01 to FS-03).
 *
 * CSV values:
 *   status   A, D (deleted accounts are not written)
 *   plan     SP, NP
 *   company  EC, CQ, FI (empty for other commands)
 *   command  withdrawal, transfer, paybill, deposit,
 *            create, delete, disable, changeplan
 *
 * Save functions write a temporary file first and replace the target
 * only after writing and closing succeed.
 */
#ifndef STORAGE_H
#define STORAGE_H

#include "bank.h"

typedef enum {
    STORAGE_OK,
    STORAGE_OPEN_ERROR,     /* file is missing or cannot be opened */
    STORAGE_FORMAT_ERROR,   /* a record cannot be read */
    STORAGE_WRITE_ERROR
} StorageStatus;

/**
 * Loads accounts.csv into a zero-initialised bank (FS-01).
 *
 * A header-only file is valid. LF, CRLF and a UTF-8 BOM are accepted.
 * Format errors: wrong header, wrong field count, a value that breaks
 * GR-01 to GR-03, money without two decimals, duplicate account number.
 * On any failure no partly loaded account remains.
 *
 * @param error_line May be NULL. Receives the bad line number (the header
 *                   is line 1) on STORAGE_FORMAT_ERROR, otherwise 0.
 */
StorageStatus storage_load_accounts(Bank *bank, const char *path,
                                    size_t *error_line);

/**
 * Saves all non-deleted accounts in ascending number order (FS-01, FS-02).
 * The order of the accounts in memory does not change.
 */
StorageStatus storage_save_accounts(const Bank *bank, const char *path);

/**
 * Replaces the history file with the header and one row per accepted
 * change of this session, in order (FS-03). With no changes, only the
 * header is written.
 */
StorageStatus storage_save_transactions(const Bank *bank, const char *path);

/**
 * Saves both files at logout. Neither file is replaced unless both new
 * contents were written. If replacing the second file fails, the first
 * one is already updated.
 */
StorageStatus storage_save_session(const Bank *bank, const char *accounts_path,
                                   const char *transactions_path);

#endif /* STORAGE_H */