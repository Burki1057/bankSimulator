# White-Box Coverage

## Condition Coverage

### CC-1: `account_is_usable` (`accounts.c`)
`account != NULL && account->status == ACCOUNT_ACTIVE && !account->created_this_session`

| ID | Input / State | C1 | C2 | C3 | Short-circuit skipped | Expected | Test case |
|----|---------------|----|----|----|-----------------------|----------|-----------|
| CC-A01 | `account == NULL` | F | - | - | C2, C3 skipped (C1=F) | `false` | `test_find_and_usable` (`account_is_usable(NULL)`) |
| CC-A02 | `ACTIVE`, `created_this_session = false` | T | T | T | None | `true` | `test_find_and_usable` (`id = 1`) |
| CC-A03 | `DISABLED`, `created_this_session = false` | T | F | - | C3 skipped (C2=F) | `false` | `test_find_and_usable` (`id = 2`) |
| CC-A04 | `ACTIVE`, `created_this_session = true` | T | T | F | None | `false` | `test_create` (`id = 1`) |

### CC-2: `check_request` (`accounts.c` — ID range)
`id < ACCOUNT_ID_MIN || id > ACCOUNT_ID_MAX`

| ID | Input (`id`) | C1 | C2 | Short-circuit skipped | Expected | Test case |
|----|--------------|----|----|-----------------------|----------|-----------|
| CC-A05 | `ACCOUNT_ID_MIN - 1` (`0`) | T | - | C2 skipped (C1=T) | `ACC_ERR_INVALID_ID` | `test_create` (`id = 0`) |
| CC-A06 | `ACCOUNT_ID_MIN` (`1`, valid) | F | F | None | continue (`ACC_OK` path) | `test_create` (`id = 1`) |
| CC-A07 | `ACCOUNT_ID_MAX + 1` | F | T | None | `ACC_ERR_INVALID_ID` | `test_create` (`id = ACCOUNT_ID_MAX + 1`) |

### CC-3: `valid_owner` (`validate.c`)
`s[i] == ',' || s[i] == '"' || s[i] == '\n' || s[i] == '\r'`

| ID | Input (`s`) | C1 (`,`) | C2 (`"`) | C3 (`\n`) | C4 (`\r`) | Short-circuit skipped | Expected | Test case |
|----|-------------|----------|----------|-----------|-----------|-----------------------|----------|-----------|
| CC-V01 | `"Ali,Veli"` | T | - | - | - | C2, C3, C4 skipped (C1=T) | `0` | `test_owner` (`valid_owner("Ali,Veli")`) |
| CC-V02 | `"Ali\"Veli"` | F | T | - | - | C3, C4 skipped (C2=T) | `0` | `test_owner` (`valid_owner("Ali\"Veli")`) |
| CC-V03 | `"Ali\nVeli"` | F | F | T | - | C4 skipped (C3=T) | `0` | `test_owner` (`valid_owner("Ali\nVeli")`) |
| CC-V04 | `"Ali\rVeli"` | F | F | F | T | None | `0` | `test_owner` (`valid_owner("Ali\rVeli")`) |
| CC-V05 | `"Ali Veli"` | F | F | F | F | None | continue (`1` path) | `test_owner` (`valid_owner("Ali Veli")`) |

### CC-4: `valid_company` (`validate.c`)
`strcmp(s, "EC") == 0 || strcmp(s, "CQ") == 0 || strcmp(s, "FI") == 0`

| ID | Input (`s`) | C1 (`EC`) | C2 (`CQ`) | C3 (`FI`) | Short-circuit skipped | Expected | Test case |
|----|-------------|-----------|-----------|-----------|-----------------------|----------|-----------|
| CC-V06 | `"EC"` | T | - | - | C2, C3 skipped (C1=T) | `1` | `test_company` (`valid_company("EC")`) |
| CC-V07 | `"CQ"` | F | T | - | C3 skipped (C2=T) | `1` | `test_company` (`valid_company("CQ")`) |
| CC-V08 | `"FI"` | F | F | T | None | `1` | `test_company` (`valid_company("FI")`) |
| CC-V09 | `"XX"` | F | F | F | None | `0` | `test_company` (`valid_company("XX")`) |

### CC-5: `is_digit` (`money.c`)
`c >= '0' && c <= '9'`

| ID | Input (`c`) | C1 (`>= '0'`) | C2 (`<= '9'`) | Short-circuit skipped | Expected | Test case |
|----|-------------|---------------|---------------|-----------------------|----------|-----------|
| CC-M01 | `'-'` (ASCII 45, in `"-5.00"`) | F | - | C2 skipped (C1=F) | `0` | `test_money` (`parse_amount("-5.00", &kurus)`) |
| CC-M02 | `'5'` (in `"100.5"`) | T | T | None | `1` | `test_money` (`parse_amount("100.5", &kurus)`) |
| CC-M03 | `'a'` (ASCII 97, in `"abc"`) | T | F | None | `0` | `test_money` (`parse_amount("abc", &kurus)`) |

### CC-6: `parse_amount` (`money.c`)
`!s || !kurus`

| ID | Input (`s`, `kurus`) | C1 (`!s`) | C2 (`!kurus`) | Short-circuit skipped | Expected | Test case |
|----|----------------------|-----------|---------------|-----------------------|----------|-----------|
| CC-M04 | `NULL, &kurus` | T | - | C2 skipped (C1=T) | `0` | `test_money` (`parse_amount(NULL, &kurus)`) |
| CC-M05 | `"10", NULL` | F | T | None | `0` | `test_money` (`parse_amount("10", NULL)`) |
| CC-M06 | `"100", &kurus` | F | F | None | continue (`1` path) | `test_money` (`parse_amount("100", &kurus)`) |

## Loop Coverage

### LC-1: `account_find_const` (`accounts.c`)
`for (size_t i = 0; i < bank->account_count; i++)`

| ID | Iterations | `account_count` | Searched `id` | Expected | Test case |
|----|------------|-----------------|---------------|----------|-----------|
| LC-A01 | 0 | 0 | `1` | `NULL` | `test_find_and_usable` (`account_find(&bank, 1) == NULL`) |
| LC-A02 | 1 | 3 | `1` (first account) | `&bank->accounts[0]` | `test_find_and_usable` (`id = 1`) |
| LC-A03 | 2 | 3 | `2` (second account) | `&bank->accounts[1]` | `test_find_and_usable` (`id = 2`) |
| LC-A04 | Many (3) | 3 | `3` / `999` (last / missing) | `&bank->accounts[2]` / `NULL` | `test_find_and_usable` (`id = 3`, `999`) |

### LC-2: `valid_owner` (`validate.c`)
`for (int i = 0; s[i] != '\0'; i++)`

| ID | Iterations | Input (`s`) | Expected | Test case |
|----|------------|-------------|----------|-----------|
| LC-V01 | 0 | `""` (empty string) | `0` (`nonspace == 0`) | `test_owner` (`valid_owner("")`) |
| LC-V02 | 1 | `"A"` (single valid char) | `1` | `test_owner` (`valid_owner("A")`) |
| LC-V03 | 2 | `"Al"` (two valid chars) | `1` | `main` (`valid_owner("Al")`) |
| LC-V04 | Many (20) | `"abcdefghijklmnopqrst"` (max valid length) | `1` | `test_owner` (20 char max valid) |
| LC-V05 | Many (21) | `"abcdefghijklmnopqrstu"` (exceeds max length) | `0` (`len > 20`) | `test_owner` (21 char exceeds max) |

### LC-3: `parse_amount` (`money.c`)
`while (is_digit(s[i]))`

| ID | Iterations | Input (`s`) | Expected | Test case |
|----|------------|-------------|----------|-----------|
| LC-M01 | 0 | *(Unreachable: guarded by `if (!is_digit(s[0])) return 0;`)* | `0` | N/A |
| LC-M02 | 1 | `"0"` | `1` (`0` kurus) | `test_money` (`parse_amount("0", &kurus)`) |
| LC-M03 | 2 | `"12"` | `1` (`1200` kurus) | `main` (`parse_amount("12", &kurus)`) |
| LC-M04 | Many (5) | `"99999"` | `1` (`9999900` kurus) | `main` (`parse_amount("99999", &kurus)`) |