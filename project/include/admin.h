#ifndef ADMIN_h
#define ADMIN_h
#include "structs.h"

bool admin_create ( User *caller );
bool admin_create_user( User *caller, const char *code, const char *password, Rol rol );
bool admin_user_update ( User *caller, User *user, const char *password, Rol rol );
bool admin_user_delete ( User *caller, User *user );
User **admin_users_listed ( User *caller, size_t *count );

#endif