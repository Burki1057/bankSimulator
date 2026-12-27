#include <string.h>
#include "session.h"
#include "validate.h"

bool session_login(Session *session, Role role, const char *owner)
{
    if (!session || session->role != ROLE_NONE)
        return false;
    if (role != ROLE_STANDARD && role != ROLE_ADMIN)
        return false;
    if (role == ROLE_STANDARD &&
        (!valid_owner(owner) || strlen(owner) >= OWNER_SIZE))
        return false;

    memset(session, 0, sizeof *session);
    session->role = role;
    if (role == ROLE_STANDARD)
        strcpy(session->owner, owner);
    return true;
}

bool session_logout(Session *session)
{
    if (!session || session->role == ROLE_NONE)
        return false;
    memset(session, 0, sizeof *session);
    return true;
}

bool session_is_admin(const Session *session)
{
    return session && session->role == ROLE_ADMIN;
}
