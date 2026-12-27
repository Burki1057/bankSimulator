#include <stdio.h>
#include <string.h>
#include "session.h"

static int failed = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

int main(void)
{
    Session s = {0};

    CHECK(!session_logout(&s));
    CHECK(!session_login(&s, ROLE_NONE, "Ahmet"));
    CHECK(!session_login(&s, ROLE_STANDARD, ""));
    CHECK(!session_login(&s, ROLE_STANDARD, NULL));
    CHECK(s.role == ROLE_NONE);

    CHECK(session_login(&s, ROLE_STANDARD, "Ahmet"));
    CHECK(strcmp(s.owner, "Ahmet") == 0);
    CHECK(!session_is_admin(&s));
    CHECK(!session_login(&s, ROLE_ADMIN, NULL));   /* GR-06 */
    CHECK(s.role == ROLE_STANDARD && strcmp(s.owner, "Ahmet") == 0);

    s.withdrawn = 100;
    s.paid[COMPANY_EC] = 200;
    CHECK(session_logout(&s));
    CHECK(s.role == ROLE_NONE && s.owner[0] == '\0');
    CHECK(s.withdrawn == 0 && s.paid[COMPANY_EC] == 0);

    CHECK(session_login(&s, ROLE_ADMIN, NULL));
    CHECK(session_is_admin(&s));

    printf("session tests: %d failed\n", failed);
    return failed ? 1 : 0;
}
