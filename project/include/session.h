#ifndef SESSION_H
#define SESSION_H

#include <stdbool.h>
#include "structs.h"

/* Recupera el perfil y los datos del rol para una cuenta ya autenticada. */
bool session_open(Session *session, User *authenticated_user);

/* Libera los datos asociados a la sesion, pero no la cuenta de users_list. */
bool session_close(Session *session);

/* Devuelve el nombre del perfil activo; el puntero pertenece a session. */
const char *session_display_name(const Session *session);

#endif
