#ifndef SESSION_H
#define SESSION_H

#include "bank.h"

/* FR-01: standard rolde gecerli bir isim gerekir, admin rolde isim tutulmaz.
   Acik oturum varken tekrar login reddedilir. */
bool session_login(Session *session, Role role, const char *owner);

/* FR-10: oturum yoksa false. Rol, isim ve limit sayaclari sifirlanir. */
bool session_logout(Session *session);

bool session_is_admin(const Session *session);

#endif
