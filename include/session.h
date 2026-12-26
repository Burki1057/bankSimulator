#ifndef SESSION_H
#define SESSION_H

#include "bank.h"


bool session_login(Session *session, Role role, const char *owner);


bool session_logout(Session *session);

bool session_is_admin(const Session *session);

#endif
