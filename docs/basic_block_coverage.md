# Basic Block Coverage: src/storage.c

A compound condition is treated as one block; its atomic outcomes are
covered by the branch report in coverage_storage.md.

## read_line
| Block | Code | Test cases |
|---|---|---|
| B1 | read first character, `if (c == EOF)` | TC-L01, TC-L05 |
| B2 | `return LINE_END` | TC-L05 |
| B3 | `while (c != EOF && c != '\n')` | TC-L01 |
| B4 | `if (c == '\0' \|\| length == LINE_SIZE - 1)` | TC-L01 |
| B5 | `return LINE_BAD` | TC-L20, TC-L27 |
| B6 | store the character, read the next one | TC-L01 |
| B7 | `if (length > 0 && line[length - 1] == '\r')` | TC-L01 |
| B8 | `length--` | TC-L03 |
| B9 | terminate the string, `return LINE_OK` | TC-L01 |

Covered: 9 of 9 blocks.

## read_number
| Block | Code | Test cases |
|---|---|---|
| B1 | initialise, `if (!is_digit(*p))` | TC-L01, TC-L16 |
| B2 | `return false` (no digit) | TC-L16 |
| B3 | `while (is_digit(*p))` | TC-L01 |
| B4 | `if (result > (max - digit) / 10)` | TC-L01 |
| B5 | `return false` (above max) | TC-L13, TC-L17 |
| B6 | add the digit, `p++` | TC-L01 |
| B7 | set outputs, `return true` | TC-L01 |

Covered: 7 of 7 blocks.

Evidence: run coverage.ps1; storage.c.gcov shows no unexecuted line in
either function.