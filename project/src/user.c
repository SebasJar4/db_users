#include "structs.h"
#include "hash.h"
#include "user.h"
#include "input_string.h"
#include "get_stdin_user.h"
#include "general_input_functions.h"

#include<string.h>
#include<stdio.h>

// Tabla global que mantiene los usuarios durante la ejecucion.
t_hash *users_list = NULL;

void users_init(void) {
    if (users_list == NULL) {
        users_list = hash_new( 100 );
    }
}

/* Inserta el usuario en la tabla global y reporta errores de insercion. */
static bool insert_user_in_hash( User * user ) {
  assert( user != NULL && "El usuario no puede ser nulo");
  assert( users_list != NULL && "La tabla de usuarios no puede ser nula");

  users_init();

  if (hash_insert(users_list, user->code, user) != 0) {
    print_input_exception("El usuario no se pudo agregar a la tabla");
    return false;
  }

  return true;
}

/* Busca una clave en la tabla ya inicializada sin emitir mensajes. */
static User *find_by_code(const char *code) {
  return users_list == NULL ? NULL : hash_get(users_list, code);
}

/* Valida el formato del codigo antes de insertarlo en la tabla de usuarios. */
bool is_valid_code ( const char * code ) {
  return validate_data( CODE_REGEX_EXTEND , code );
}

User *user_find_by_code(const char *code) {
  if (code == NULL) {
    print_input_exception("El código es nulo");
    return NULL;
  }
  return hash_get(users_list, code);
}


bool is_unique_code( const char * code ) {
  return find_by_code( code ) == NULL;
}

/* Solicita codigos hasta recibir uno que no este registrado. */
static char * get_unique_code() {
  char * code; 
  
  while ( true ) {
    code = get_stdin_code();
    if ( is_unique_code( code ) ) { break; }
    // Error
    print_input_exception("El codigo '%s' , ya existe en la db" , code);
    free( code );
  }

  return code;
}

User * user_set ( User * user , const char * code , const char * password , Rol rol ) {
  assert( user != NULL && "El usuario no puede ser nulo");
  assert( code != NULL && "El codigo no puede ser nulo");
  assert( password != NULL && "La contraseña no puede ser nula");
  assert( rol >= ROL_MIN && rol <= ROL_MAX && "El rol no es valido");

  if ( !is_valid_code( code ) ) {
    print_input_exception("El codigo '%s' no es valido" , code);
    return NULL;
  }
  
  if ( !is_unique_code( code ) ) {
    print_input_exception("El codigo '%s' ya existe en la db" , code);
    return NULL;
  }

  if ( !validate_data( PASSWORD_REGEX_EXTEND_alpha , password ) ||
       !validate_data( PASSWORD_REGEX_EXTEND_digit , password ) ||
       !validate_data( PASSWORD_REGEX_EXTEND_special_character , password ) ) {
    print_input_exception("La contraseña '%s' no es valida" , password);
    return NULL;
  }  

  size_t code_length = strlen(code);
  size_t password_length = strlen(password);
  if (code_length > MAX_CODE_LENGTH ||
      password_length < MIN_PASSWORD_LENGTH ||
      password_length > MAX_PASSWORD_LENGTH) {
    print_input_exception("El codigo o la contraseña excede los limites permitidos");
    return NULL;
  }

  memcpy(user->code, code, code_length + 1);
  memcpy(user->password, password, password_length + 1);
  user->rol = rol;

  if ( !insert_user_in_hash( user ) ) {
    return NULL;
  }

  return user;
}

User * user_create () {
  char * code = get_unique_code(); // evita crear otro code 
  char * password = get_stdin_password();

  User *user = malloc(sizeof(*user));
  if (user == NULL) {
    free(code);
    free(password);
    print_input_exception("No se pudo reservar memoria para el usuario");
    return NULL;
  }

  users_init();
  if (users_list == NULL) {
    free(code);
    free(password);
    free(user);
    print_input_exception("No se pudo inicializar la tabla de usuarios");
    return NULL;
  }

  strcpy(user->code, code);
  strcpy(user->password, password);
  user->rol = get_stdin_rol();

  if ( !insert_user_in_hash( user ) ) {
    free(code);
    free(password);
    free(user);
    print_input_exception("No se pudo insertar el usuario en la tabla");
    return NULL;
  }

  free( code );
  free( password );

  return user;
}

User **users_listed(size_t *count) {
  if (users_list == NULL) {
    if (count != NULL)
      *count = 0;
    return NULL;
  }

  *count = hash_size(users_list);
  char **keys = hash_get_keys(users_list);
  if (keys == NULL)
    return NULL;

  User **list = malloc(*count * sizeof(*list));
  if (list == NULL) {
    for (size_t i = 0; i < *count && keys[i] != NULL; i++)
      free(keys[i]);
    free(keys);
    *count = 0;
    return NULL;
  }

  for (size_t i = 0; i < *count; i++) {
    list[i] = find_by_code(keys[i]);
    if (list[i] == NULL) {
      fprintf(stderr, "Error, no se encontro la referencia para la key %s ", keys[i]);
      press_enter_to_continue();
    }
    free(keys[i]);
  }

  free( keys );
  return list;
}

bool user_print_user ( User * user ) {
  if ( user == NULL ) {
    print_input_exception("El usuario es nulo");
    return false;
  }

  printf("Usuario:\n");
  printf(" - Codigo: %s\n", user->code);
  printf(" - Password: %s\n", user->password);
  printf(" - Rol: %d\n", user->rol);

  return true;
}

char * user_get_code ( User * user ) {
  if ( user == NULL ) {
    print_input_exception("El usuario es nulo");
    return NULL;
  }
  return user->code;
}

char * user_get_password ( User * user ) {
  if ( user == NULL ) {
    print_input_exception("El usuario es nulo");
    return NULL;
  }
  return user->password;
}

Rol * user_get_rol ( User * user ) {
  if ( user == NULL ) {
    print_input_exception("El usuario es nulo");
    return NULL;
  }

  return &user->rol;
}

void free_users_list ( ) {
  size_t count = 0;
  User **list_user = users_listed(&count);
  for (size_t i = 0; i < count; i++)
    free(list_user[i]);
  free(list_user);
  hash_destroy(users_list);
  users_list = NULL;
}