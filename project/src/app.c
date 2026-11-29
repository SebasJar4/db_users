#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "structs.h"
#include "user.h"

int main ( void ) {
  printf("Bienvenido a la app \n");
  
  user_create();

  User ** list_user = users_listed();

  for ( size_t i = 0 ; i < sizeof(list_user) / sizeof (User) ; i ++ ) {
    printf ( 
      "[%zu]: code: '%s', password: '%s' , rol : %u \n" 
      ,i
      ,list_user[ i ]->code
      , list_user[ i ]->password 
      ,list_user[ i ]->rol 
    );
  }

  return EXIT_SUCCESS;
}