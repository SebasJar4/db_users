#ifndef LOGIN_H
#define LOGIN_H

#include "structs.h"

/* Solicita credenciales hasta tres veces y devuelve la cuenta autenticada.
 * El User pertenece a la tabla global y no debe liberarse directamente.
 */
User *auth_login_user(void);

#endif
