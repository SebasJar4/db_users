#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "structs.h"
#include "user.h"
#include "admin.h"

int main ( void ) {
  printf("Bienvenido a la app \n");

  users_init();

  User *root = malloc(sizeof(User));
  user_set(root, "1", "pass1234.", ADMINISTRATOR);

  admin_create(root);

  free_users_list();
  return EXIT_SUCCESS;
}