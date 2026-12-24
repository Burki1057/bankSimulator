#include "storage.h"

#include <stdlib.h>

#define HISTORY_INITIAL_CAPACITY 16

bool history_add(Bank *bank, const Transaction *transaction)
{
    if (bank->history_count == bank->history_capacity) {
        size_t new_capacity = bank->history_capacity == 0
                                  ? HISTORY_INITIAL_CAPACITY
                                  : bank->history_capacity * 2;
        Transaction *grown = realloc(bank->history,
                                     new_capacity * sizeof *grown);

        if (grown == NULL) {
            return false;   
        }
        bank->history = grown;
        bank->history_capacity = new_capacity;
    }

    bank->history[bank->history_count] = *transaction;
    bank->history_count++;
    return true;
}

void bank_free(Bank *bank)
{
    free(bank->history);
    bank->history = NULL;
    bank->history_count = 0;
    bank->history_capacity = 0;
}