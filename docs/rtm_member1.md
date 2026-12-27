# Requirements Traceability Matrix: File Handling

| Rule | Description | Test cases | Status |
|------|-------------|------------|--------|
| FS-01.1 | A valid accounts.csv is loaded | TC-L01, L02, L03, L22, L30, SR01 | Pass |
| FS-01.2 | A missing file is reported | TC-L04, console missing_file | Pass |
| FS-01.3 | A file with an unreadable record is rejected | TC-L05 to L21, L23 to L29, SR02 | Pass |
| FS-01.4 | Accounts are saved in ascending number order | TC-W01, W02, W13 | Pass |
| FS-01.5 | Status is written as A or D | TC-W01 | Pass |
| FS-01.6 | Only remaining accounts are written | TC-W01, W09 | Pass |
| FS-01.7 | The file is replaced; on failure it stays unchanged | TC-W06 to W08, W10, W11, W15, W16 | Pass |
| FS-02.1 | Transaction counts are loaded, validated and saved | TC-L01, L16, L17, L26, W01 | Pass |
| FS-02.2 | Counts change only for successful changes | Console admin_session, admin_money, standard_session | Pass |
| FS-03.1 | Changes are written in order | TC-S02, W03, W04 | Pass |
| FS-03.2 | The previous history is replaced | TC-W04 | Pass |
| FS-03.3 | Only the header is written when there are no changes | TC-W05, W07 | Pass |
| FS-03.4 | Each command fills only its own fields | TC-W03, W04, W14 | Pass |
| FS-03.5 | Login, logout and rejected requests are omitted | TC-CSV06, console standard_session, admin_session | Pass |

## Added by the CSV output check

| Requirement | Test cases |
|---|---|
| FS-01, FS-02, FS-03 | TC-CSV05, TC-CSV06 |
| GR-06 | TC-CSV03, TC-CSV06 |
