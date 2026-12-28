# Regression: owner name limit 20 to 25 (GR-01)

Branch regression/controlled-change. The change is not merged; main keeps the specified limit.

## Before updating tests
FAIL TC-L21
Assertion failed: valid_owner("abcdefghijklmnopqrstu") == 0, file C:\Users\belks\bank-regression\tests\unit\test_validate_money.c, line 28
Test programs: 10, failed: 2

## After updating TC-L21 (uses OWNER_SIZE)
PASS TC-L21
Assertion failed: valid_owner("abcdefghijklmnopqrstu") == 0, file C:\Users\belks\bank-regression\tests\unit\test_validate_money.c, line 28
Test programs: 10, failed: 1

test_validate_money belongs to Member 2 and expects a 21 character name to be rejected.

## Original rules restored (limit 20)
Test programs: 10, failed: 0
