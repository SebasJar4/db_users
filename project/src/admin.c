#include"admin.h"
#include"structs.h"
#include"user.h"
#include"hash.h"
#include"general_input_functions.h"

#include <assert.h>
#include <string.h>

// proteccion para que solo un administrador pueda crear otro administrador
static bool is_an_admin ( User * caller ) {
  assert( caller != NULL && "El usuario que llama no puede ser nulo");

  if ( caller->rol != ADMINISTRATOR ) {
    print_input_exception("El usuario '%s' no tiene permisos para actualizar usuarios", caller->code);
    return false;
  }

  return true;
}

/* ===============
  CRUD ADMINISTRATOR
   ============== */ 
   
bool admin_create ( User * caller ) {

  if ( !is_an_admin( caller ) ) {
    return false;
  }

  User *user = user_create();
  return user != NULL && user->rol == ADMINISTRATOR;

}

bool admin_create_user ( User * caller , const char *code , const char *password , Rol rol ) {
  
  if ( !is_an_admin( caller ) ) {
    return false;
  }

  assert( code != NULL && "El codigo no puede ser nulo");
  assert( password != NULL && "La contraseña no puede ser nula");
  assert( rol >= ROL_MIN && rol <= ROL_MAX && "El rol no es valido");

  User *user = malloc(sizeof(User));

  if ( user == NULL ) {
    print_input_exception("Error de memoria, no se pudo crear el usuario");
    return false;
  }

  if (user_set(user, code, password, rol) == NULL) {
    free(user);
    return false;
  }

  return true;
}

bool admin_user_update ( User * caller , User *user_to_update, const char *new_password, Rol new_rol ) {
  
  if ( !is_an_admin( caller ) ) {
    return false;
  }
  
  assert( user_to_update != NULL && "El usuario a actualizar no puede ser nulo");
  assert( new_password != NULL && "La contraseña no puede ser nula");
  assert( new_rol >= ROL_MIN && new_rol <= ROL_MAX && "El rol no es valido");

  strncpy( user_to_update->password , new_password , MAX_PASSWORD_LENGTH );
  user_to_update->rol = new_rol;

  return true;

}

bool admin_user_delete ( User * caller , User *user_to_delete ) {
  
  if ( !is_an_admin( caller ) ) {
    return false;
  }

  assert( user_to_delete != NULL && "El usuario a eliminar no puede ser nulo");

  if ( hash_remove( users_list , user_to_delete->code ) != 0 ) {
    print_input_exception("El usuario '%s' no se pudo eliminar de la tabla", user_to_delete->code);
    return false;
  }

  free( user_to_delete );

  return true;
}

User **admin_users_listed ( User * caller , size_t *count ) {
  
  if ( !is_an_admin( caller ) ) {
    return NULL;
  }

  assert( count != NULL && "El puntero a count no puede ser nulo");

  return users_listed( count );
}