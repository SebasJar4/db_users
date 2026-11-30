#ifndef ADMIN_h
#define ADMIN_h
#include <stdbool.h>
#include "structs.h"

/* Pide datos por consola y crea un usuario si caller es administrador.
 * Retorna true solo si el usuario creado tiene rol de administrador.
 */
bool admin_create ( User *caller );

/* Crea un usuario con los datos recibidos si caller tiene permisos.
 * Retorna true si la validacion y la insercion tuvieron exito.
 */
bool admin_create_user( User *caller, const char *code, const char *password, Rol rol );

/* Actualiza la contraseña y el rol de user si caller es administrador. */
bool admin_user_update ( User *caller, User *user, const char *password, Rol rol );

/* Elimina user de la tabla y libera su memoria si caller tiene permisos. */
bool admin_user_delete ( User *caller, User *user );

/* Devuelve un arreglo de punteros a usuarios; el caller libera el arreglo,
 * pero los usuarios pertenecen a la tabla. Escribe su cantidad en count.
 */
User **admin_users_listed ( User *caller, size_t *count );

#endif