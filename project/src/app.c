#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include"structs.h"
#include"get_stdin_user.h"

int main ( void ) {
  printf("Bienvenido a la app \n");
  
  char * code = get_stdin_code ();
  char * password = get_stdin_password ();
  Rol rol = get_stdin_rol ();

  User user;

  strcpy( user.code , code );
  free(code);
  strcpy( user.password , password );
  free(password);
  user.rol = rol;


  // Student student = {
  //   .code = code,
  //   .name = get_stdin_name (),
  //   .last_name = get_stdin_last_name (),
  //   .carrer = get_stdin_carrer (),
  //   .semester = get_stdin_semester ()
  // };


  return EXIT_SUCCESS;
}