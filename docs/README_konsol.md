# Console Rules

Each input is entered on a separate line.

## Commands and prompt order
| Command | Admin | Standard |
|---|---|---|
| login | Session type | Session type, Name |
| logout | - | - |
| withdrawal | Name, Account number, Amount | Account number, Amount |
| deposit | Name, Account number, Amount | Account number, Amount |
| transfer | Name, Account number, Target account number, Amount | Account number, Target account number, Amount |
| paybill | Name, Account number, Company, Amount | Account number, Company, Amount |
| create | Name, Account number, Initial balance | not authorized |
| delete, disable, changeplan | Name, Account number | not authorized |

## Formats
- Session type: admin or standard
- Account number: 5 digits, not 00000
- Amount: 12, 12.5 or 12.50
- Name: at most 20 characters; not blank, no commas or double quotes

## Error priority
Session, authorization, account number format, amount format, business rules.

## End of input
Without logout the session is cancelled and no file is saved.