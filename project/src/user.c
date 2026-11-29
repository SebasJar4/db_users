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

User * find_by_code ( char * code ) {
  return hash_get( users_list , code );
}

bool is_valid_code ( char * code ) {
  return validate_data( CODE_REGEX_EXTEND , code );
}

const User user_find_by_code ( char * code ) { 
  
  assert( is_valid_code( code ) && "Codigo invalido" );

  User * tmp = find_by_code( code );

  User user;
  strcpy( user.code , tmp->code );
  strcpy( user.password , tmp->password );
  user.rol = tmp->rol;

  const User return_user = user;
  return return_user;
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
  User * user;
  
  char * code = get_unique_code(); // evita crear otro code 

  hash_insert( users_list , code , user ); // inserta usuario con key/code unique

  if ( hash_get( users_list , code ) == NULL ) {
    print_input_exception( "El user no se a;adio a el hash" );
    return NULL;
  }

  strcpy( user->code , code );
  free( code );

  char * password = get_stdin_password();
  strcpy ( user->password , password );
  free( password );

  user->rol = get_stdin_rol();

  return user;
}

User ** users_listed () {
  char ** keys = hash_get_keys( users_list );
  User ** list = malloc( hash_size( users_list ) * sizeof( User ) );

  for ( size_t i = 0 ; i < hash_size( users_list ) ; i ++ ) {
    list[ i ] = find_by_code( keys[ i ] );
    if ( list[ i ] == NULL ) {
      fprintf( stderr , "Error, no se encontro la referencia para la key %s " , keys[ i ] );
      press_enter_to_continue();
    }
  }

  free( keys );
  return list;
}