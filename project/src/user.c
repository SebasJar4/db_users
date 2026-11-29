#include "structs.h"
#include "hash.h"
#include "user.h"
#include "input_string.h"
#include "get_stdin_user.h"
#include "general_input_functions.h"

#include<string.h>
#include<stdio.h>

// tenemos hast_t users_list
t_hash *users_list = NULL;

void users_init(void) {
    if (users_list == NULL) {
        users_list = hash_new( 100 );
    }
}

User *find_by_code(char *code) {
  return users_list == NULL ? NULL : hash_get(users_list, code);
}

bool is_valid_code ( char * code ) {
  return validate_data( CODE_REGEX_EXTEND , code );
}

User *user_find_by_code(char *code) {
  assert(is_valid_code(code) && "Codigo invalido");
  return find_by_code(code);
}

bool is_unique_code( char * code ) {
  return find_by_code( code ) == NULL;
}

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

  if (hash_insert(users_list, code, user) != 0) {
    free(code);
    free(password);
    free(user);
    print_input_exception("El usuario no se pudo agregar a la tabla");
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