#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "structs.h"
#include "user.h"

int main ( void ) {
  printf("Bienvenido a la app \n");

  users_init();

  for ( size_t i = 0; i < 2; i++ ) {
    user_create();
  }

  size_t count = 0;
  User **list_user = users_listed(&count);

  for (size_t i = 0; i < count; i++) {
    printf ( 
      "[%zu]: code: '%s', password: '%s' , rol : %u \n" 
      ,i
      ,list_user[ i ]->code
      , list_user[ i ]->password 
      ,list_user[ i ]->rol 
    );
  }

  for (size_t i = 0; i < count; i++)
    free(list_user[i]);
  free(list_user);
  hash_destroy(users_list);
  users_list = NULL;

  return EXIT_SUCCESS;
}