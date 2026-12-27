
# Regression Test Report (Controlled Requirement Change)

**Coordinator:** Member 2  
**Controlled Change Tested:** Account owner name character limit (`OWNER_MAX_CHARS`): `20` → `25`  
**Isolated Branch:** `regression/controlled-change` (not merged into `main`)  
**Environment:** macOS (`zsh`), `gcc -Wall -Wextra -Iinclude`

---

## 1. Objective and Scope

This regression test verifies whether the existing unit test suite detects a controlled change in a defined business rule, confirms system consistency once tests are updated for the new requirement, and ensures that the `main` branch remains intact after reverting to the original specification.

**Modified Source Files (temporary, during test only):**
- `include/bank.h:21` → `#define OWNER_MAX_CHARS 20` → `25`
- `src/validate.c:22` → `return nonspace && len <= 20;` → `len <= 25`

**Updated Test File (Step 3):**
- `tests/unit/test_validate_money.c`
  - Line 22: 20-character valid boundary test → 25 characters (`"abcdefghijklmnopqrstuvwxy"`, expected `1`)
  - Line 28: 21-character invalid boundary test → 26 characters (`"abcdefghijklmnopqrstuvwxyz"`, expected `0`)

---

## 2. Regression Test Steps and Results

| Step | Branch | Rule (`OWNER_MAX_CHARS`) | Test Suite | Result | Evidence / Output |
| :--- | :--- | :---: | :--- | :---: | :--- |
| **1. Before Change** | `regression/controlled-change` | `20` | Original tests | **PASS** | `Tum testler gecti` |
| **2. After Controlled Change** | `regression/controlled-change` | `25` | Original tests (unmodified) | **FAIL** | `Assertion failed: (valid_owner("abcdefghijklmnopqrstu") == 0), function test_owner, file test_validate_money.c, line 28.` |
| **3. After Test Update** | `regression/controlled-change` | `25` | Updated tests (25/26 boundary) | **PASS** | `Tum testler gecti` |
| **4. Revert to Original Rule** | `main` | `20` | Original tests | **PASS** | `Tum testler gecti` |

---

## 3. Terminal Evidence

### Step 2 — Old Tests Catching the Controlled Change (`FAIL`)
```text
$ gcc -Wall -Wextra -Iinclude tests/unit/test_validate_money.c src/validate.c src/money.c -o build/test_validate_money && ./build/test_validate_money
Assertion failed: (valid_owner("abcdefghijklmnopqrstu") == 0), function test_owner, file test_validate_money.c, line 28.
zsh: abort      ./build/test_validate_money