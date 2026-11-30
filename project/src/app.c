#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "structs.h"
#include "user.h"
#include "admin.h"
#include "save_info.h"
#include "recover_info.h"

int main ( void ) {
  printf("Bienvenido a la app \n");

  if (!db_recover_users()) {
    free_users_list();
    return EXIT_FAILURE;
  }
  // Si no existe el usuario inicial con código "1", se crea uno con contraseña "pass1234." y rol de administrador
  User *root = user_find_by_code("1");
  if (root == NULL) {
    root = calloc(1, sizeof(*root));
    if (root == NULL || user_set(root, "1", "pass1234.", ADMINISTRATOR) == NULL) {
      free(root);
      free_users_list();
      return EXIT_FAILURE;
    }
  }


  if (root->rol != ADMINISTRATOR) {
    fprintf(stderr, "El usuario inicial '1' no tiene rol de administrador.\n");
    free_users_list();
    return EXIT_FAILURE;
  }

  admin_create(root);

  if (!db_save_users()) {
    free_users_list();
    return EXIT_FAILURE;
  }

  free_users_list();
  return EXIT_SUCCESS;
}