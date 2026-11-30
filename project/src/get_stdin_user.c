#include<assert.h>
#include "input_string.h"
#include "basic_inputs.h"
#include "general_input_functions.h"

#include "structs.h"
#include "get_stdin_user.h"

char * get_stdin_code_for(char *description) {

  // revisa parametros y macros
  assert(description != NULL && "Descripcion de codigo nula");
  assert(MIN_CODE_LENGTH > 0 && MIN_CODE_LENGTH <= MAX_CODE_LENGTH && "Limites de codigo invalidos");
  assert(CODE_REGEX_EXTEND != NULL && "Regex de codigo nula");

  return get_x_string(description, MIN_CODE_LENGTH, MAX_CODE_LENGTH, true, CODE_REGEX_EXTEND);
}

char * get_stdin_code(void) {
  return get_stdin_code_for("el codigo");
}

/* Comprueba que la contraseña incluya letras, digitos y caracteres especiales. */
static bool password_validator_regex(const char *password) {

  // revisa parametros y macros
  assert(password != NULL && "Password nula en validador");
  assert(PASSWORD_REGEX_EXTEND_alpha != NULL && "Regex alfabetica de password nula");
  assert(PASSWORD_REGEX_EXTEND_digit != NULL && "Regex numerica de password nula");
  assert(PASSWORD_REGEX_EXTEND_special_character != NULL && "Regex especial de password nula");

  // revisa los regex 
  bool valid = validate_data(PASSWORD_REGEX_EXTEND_alpha, (char *)password) &&
               validate_data(PASSWORD_REGEX_EXTEND_digit, (char *)password) &&
               validate_data(PASSWORD_REGEX_EXTEND_special_character, (char *)password);

  if ( !valid ) print_input_exception( "La password es invalida, debe contener por lo menos un caracter alfabetico, numero y un caracter especial como %s", PASSWORD_REGEX_EXTEND_special_character );

  return valid;
}

char * get_stdin_password(void) {
  // revisa parametros
  assert(MIN_PASSWORD_LENGTH > 0 && MIN_PASSWORD_LENGTH <= MAX_PASSWORD_LENGTH && "Limites de password invalidos");
  
  char *password = NULL;

  while (true) {
    password = get_x_string("la password", MIN_PASSWORD_LENGTH, MAX_PASSWORD_LENGTH, false, NULL);
    
    // revisa si es null
    assert(password != NULL && "get_x_string devolvio NULL para password");
    
    if ( password_validator_regex(password) ) break;
    // libera para repetir
    free(password);
    password = NULL;
  }

  return password;
}

Rol get_stdin_rol () {

  int rol;
  while ( true ) {
    
    rol = get_input_int( "el rol" );
    if ( rol >= ROL_MIN && rol <= ROL_MAX ) break; // rol ok
    
    // Error de input
    print_input_exception("El dato ingresado esta fuera de los limites, debe estar entre %d y %d, el valor ingresado fue %d" , ROL_MIN , ROL_MAX , rol );
  }

  return rol;
}