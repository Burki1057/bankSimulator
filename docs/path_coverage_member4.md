# Path Coverage and CFG (Member 4)

## session_login
```mermaid
flowchart TD
  S([start]) --> D1{no session or already logged in}
  D1 -- yes --> F([return false])
  D1 -- no --> D2{role is not standard and not admin}
  D2 -- yes --> F
  D2 -- no --> D3{standard and invalid name}
  D3 -- yes --> F
  D3 -- no --> M[clear session, set role] --> D4{standard}
  D4 -- yes --> C[copy name] --> T([return true])
  D4 -- no --> T
```
Cyclomatic complexity: 4 decisions + 1 = 5.

| Path | Route | Test input |
|---|---|---|
| P1 | D1 yes | login while logged in |
| P2 | D2 yes | ROLE_NONE, "Ahmet" |
| P3 | D3 yes | standard, "" |
| P4 | D4 yes | standard, "Ahmet" |
| P5 | D4 no | admin, NULL |

## session_logout
```mermaid
flowchart TD
  S([start]) --> D1{no session or not logged in}
  D1 -- yes --> F([return false])
  D1 -- no --> C[clear session] --> T([return true])
```
Cyclomatic complexity: 2.

| Path | Route | Test input |
|---|---|---|
| P1 | D1 yes | logout before login |
| P2 | D1 no | logout after login |

All listed paths are run by tests/unit/test_session.c. Compound conditions are one node each.