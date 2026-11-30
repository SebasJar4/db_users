#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "structs.h"
#include "user.h"
#include "admin.h"
#include "save_info.h"
#include "recover_info.h"
#include "login.h"
#include "get_stdin_user.h"
#include "basic_inputs.h"

/* Solicita datos nuevos y delega su validacion e insercion a la capa administrativa. */
static void app_create_user(User *user_session)
{
  char *code = get_stdin_code();
  char *password = get_stdin_password();
  Rol role = get_stdin_rol();

  if (admin_create_user(user_session, code, password, role))
    printf("Usuario creado correctamente.\n");
  else
    printf("No se pudo crear el usuario.\n");

  free(code);
  free(password);
}

/* Busca un usuario por codigo y delega la actualizacion de sus credenciales y rol. */
static void app_update_user(User *user_session)
{
  char *code = get_stdin_code();
  User *user_to_update = user_find_by_code(code);
  if (user_to_update == NULL) {
    printf("No existe un usuario con ese codigo.\n");
    free(code);
    return;
  }

  char *password = get_stdin_password();
  Rol role = get_stdin_rol();
  if (strcmp(user_to_update->code, "1") == 0 && role != ADMINISTRATOR) {
    printf("El administrador demo debe conservar el rol administrador.\n");
  } else if (admin_user_update(user_session, user_to_update, password, role)) {
    printf("Usuario actualizado correctamente.\n");
  } else {
    printf("No se pudo actualizar el usuario.\n");
  }

  free(password);
  free(code);
}

/* Busca y elimina un usuario tras proteger la cuenta activa y la cuenta demo. */
static void app_delete_user(User *user_session)
{
  char *code = get_stdin_code();
  User *user_to_delete = user_find_by_code(code);
  if (user_to_delete == NULL) {
    printf("No existe un usuario con ese codigo.\n");
  } else if (strcmp(user_to_delete->code, user_session->code) == 0 ||
             strcmp(user_to_delete->code, "1") == 0) {
    printf("No se puede eliminar la cuenta activa ni el administrador demo.\n");
  } else if (get_yes_or_not("eliminar este usuario")) {
    if (admin_user_delete(user_session, user_to_delete))
      printf("Usuario eliminado correctamente.\n");
  }

  free(code);
}

/* Obtiene la lista de usuarios, muestra sus datos no confidenciales y libera el arreglo. */
static void app_list_users(User *user_session)
{
  if (hash_size(users_list) == 0) {
    printf("No hay usuarios registrados.\n");
    return;
  }

  size_t count = 0;
  User **users = admin_users_listed(user_session, &count);
  if (users == NULL) {
    fprintf(stderr, "No se pudo obtener la lista de usuarios.\n");
    return;
  }

  printf("Usuarios registrados:\n");
  for (size_t i = 0; i < count; i++)
    printf(" - Codigo: %s, rol: %d\n", users[i]->code, users[i]->rol);
  free(users);
}

/* Ejecuta el menu permitido para el rol de la sesion hasta que se solicite salir. */
static void app_run_role_menu(User *user_session)
{
  int option;

  do {
    printf("\nSesion activa: %s\n", user_session->code);
    if (user_session->rol == ADMINISTRATOR) {
      printf("1. Crear usuario\n");
      printf("2. Actualizar usuario\n");
      printf("3. Eliminar usuario\n");
      printf("4. Listar usuarios\n");
      printf("0. Cerrar sesion y salir\n");
    } else {
      printf("Las funciones para este rol aun no estan implementadas.\n");
      printf("0. Cerrar sesion y salir\n");
    }

    option = get_input_int("una opcion");
    if (user_session->rol == ADMINISTRATOR) {
      switch (option) {
        case 1:
          app_create_user(user_session);
          break;
        case 2:
          app_update_user(user_session);
          break;
        case 3:
          app_delete_user(user_session);
          break;
        case 4:
          app_list_users(user_session);
          break;
        case 0:
          break;
        default:
          printf("Opcion invalida.\n");
          break;
      }
    } else if (option != 0) {
      printf("Opcion no disponible para este rol.\n");
    }
  } while (option != 0);
}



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

  if (!db_save_users()) {
    free_users_list();
    return EXIT_FAILURE;
  }

  User *user_session = auth_login_user();
  if (user_session == NULL) {
    free_users_list();
    return EXIT_FAILURE;
  }

  app_run_role_menu(user_session);

  if (!db_save_users()) {
    free_users_list();
    return EXIT_FAILURE;
  }

  free_users_list();
  return EXIT_SUCCESS;
}