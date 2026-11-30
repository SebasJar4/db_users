#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#include "structs.h"
#include "user.h"
#include "admin.h"
#include "save_info.h"
#include "recover_info.h"
#include "login.h"
#include "session.h"
#include "professor.h"
#include "professor_students.h"
#include "student.h"
#include "get_stdin_user.h"
#include "get_stdin_student.h"
#include "basic_inputs.h"
#include "input_string.h"

/* Solicita nombres con las mismas reglas usadas por los perfiles persistidos. */
static char *app_read_profile_name(void)
{
  return get_x_string("el nombre", MIN_NAME_LENGTH, MAX_NAME_LENGTH,
                      true, NAME_REGEX_EXTEND);
}

/* Solicita un apellido dentro del limite de su estructura. */
static char *app_read_profile_last_name(void)
{
  return get_x_string("el apellido", MIN_LAST_NAME_LENGTH, MAX_LAST_NAME_LENGTH,
                      true, LAST_NAME_REGEX_EXTEND);
}

/* Pide y persiste los campos del perfil correspondiente al rol de user. */
static bool app_save_user_profile(User *user)
{
  if (user == NULL)
    return false;

  if (user->rol == ADMINISTRATOR) {
    char *name = app_read_profile_name();
    char *last_name = app_read_profile_last_name();
    Administrator profile = {0};
    strcpy(profile.code, user->code);
    strcpy(profile.name, name);
    strcpy(profile.last_name, last_name);
    bool saved = db_save_administrator(&profile);
    free(last_name);
    free(name);
    return saved;
  }

  if (user->rol == PROFESSOR) {
    char *name = app_read_profile_name();
    char *last_name = app_read_profile_last_name();
    Professor profile = {0};
    strcpy(profile.code, user->code);
    strcpy(profile.name, name);
    strcpy(profile.last_name, last_name);
    bool saved = db_save_professor(&profile);
    free(last_name);
    free(name);
    return saved;
  }

  if (user->rol == STUDENT) {
    char *name = get_stdin_name();
    char *last_name = get_stdin_last_name();
    char *career = get_stdin_carrer();
    Student profile = {0};
    strcpy(profile.code, user->code);
    strcpy(profile.name, name);
    strcpy(profile.last_name, last_name);
    strcpy(profile.carrer, career);
    profile.semester = get_stdin_semester();
    bool saved = db_save_student(&profile);
    free(career);
    free(last_name);
    free(name);
    return saved;
  }

  fprintf(stderr, "No se puede crear un perfil para un rol invalido.\n");
  return false;
}

/* Comprueba en las asignaciones persistidas si un alumno sigue vinculado. */
static bool app_student_has_assignments(Session *session, const char *student_code,
                                        bool *has_assignments)
{
  size_t count = 0;
  User **accounts = admin_users_listed(session->user, &count);
  if (accounts == NULL) {
    fprintf(stderr, "No se pudo consultar la lista de cuentas para validar asignaciones.\n");
    return false;
  }

  *has_assignments = false;
  bool ok = true;
  for (size_t i = 0; ok && i < count; i++) {
    if (accounts[i]->rol != PROFESSOR)
      continue;

    Professor professor = {0};
    t_hash *students = hash_new(100);
    if (students == NULL ||
        !db_recover_professor(accounts[i]->code, &professor) ||
        !db_recover_professor_students(&professor, students)) {
      fprintf(stderr, "No se pudieron comprobar las asignaciones del profesor '%s'.\n",
              accounts[i]->code);
      if (students != NULL)
        db_professor_students_destroy(students);
      ok = false;
      break;
    }

    if (hash_get(students, student_code) != NULL)
      *has_assignments = true;
    if (!db_professor_students_destroy(students)) {
      fprintf(stderr, "No se pudo liberar una lista de asignaciones.\n");
      ok = false;
    }
  }
  free(accounts);
  return ok;
}

/* Solicita datos de cuenta y crea el perfil requerido antes de confirmar el alta. */
static void app_create_user(Session *session)
{
  char *code = get_stdin_code();
  char *password = get_stdin_password();
  Rol role = get_stdin_rol();

  if (!admin_create_user(session->user, code, password, role)) {
    printf("No se pudo crear el usuario.\n");
  } else {
    User *created_user = user_find_by_code(code);
    if (created_user == NULL || !app_save_user_profile(created_user)) {
      fprintf(stderr, "No se guardo el perfil; se revertira el alta del usuario.\n");
      if (created_user != NULL &&
          !admin_user_delete(session->user, created_user))
        fprintf(stderr, "No se pudo revertir el alta del usuario.\n");
      printf("No se pudo crear el usuario.\n");
    } else {
      printf("Usuario y perfil creados correctamente.\n");
    }
  }

  free(code);
  free(password);
}

/* Busca un usuario por codigo y delega la actualizacion de sus credenciales y rol. */
static void app_update_user(Session *session)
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
  Rol previous_role = user_to_update->rol;
  char previous_password[MAX_PASSWORD_LENGTH + 1];
  memcpy(previous_password, user_to_update->password, sizeof(previous_password));
  if (strcmp(user_to_update->code, "1") == 0 && role != ADMINISTRATOR) {
    printf("El administrador demo debe conservar el rol administrador.\n");
  } else if (role != previous_role &&
             strcmp(user_to_update->code, session->user->code) == 0) {
    printf("No se puede cambiar el rol de la sesion activa.\n");
  } else if (previous_role == STUDENT && role != STUDENT) {
    bool has_assignments = false;
    if (!app_student_has_assignments(session, user_to_update->code, &has_assignments)) {
      fprintf(stderr, "No se puede cambiar el rol sin validar sus asignaciones.\n");
    } else if (has_assignments) {
      printf("Primero quita el estudiante de sus profesores asignados.\n");
    } else if (!admin_user_update(session->user, user_to_update, password, role)) {
      printf("No se pudo actualizar el usuario.\n");
    } else if (!app_save_user_profile(user_to_update)) {
      user_to_update->rol = previous_role;
      memcpy(user_to_update->password, previous_password, sizeof(previous_password));
      fprintf(stderr, "No se actualizo el perfil; se revirtieron los cambios de cuenta.\n");
    } else {
      printf("Usuario actualizado correctamente.\n");
    }
  } else if (!admin_user_update(session->user, user_to_update, password, role)) {
    printf("No se pudo actualizar el usuario.\n");
  } else if (role != previous_role && !app_save_user_profile(user_to_update)) {
    user_to_update->rol = previous_role;
    memcpy(user_to_update->password, previous_password, sizeof(previous_password));
    fprintf(stderr, "No se actualizo el perfil; se revirtieron los cambios de cuenta.\n");
  } else {
    printf("Usuario actualizado correctamente.\n");
  }

  free(password);
  free(code);
}

/* Busca y elimina un usuario tras proteger la cuenta activa y la cuenta demo. */
static void app_delete_user(Session *session)
{
  char *code = get_stdin_code();
  User *user_to_delete = user_find_by_code(code);
  if (user_to_delete == NULL) {
    printf("No existe un usuario con ese codigo.\n");
  } else if (strcmp(user_to_delete->code, session->user->code) == 0 ||
             strcmp(user_to_delete->code, "1") == 0) {
    printf("No se puede eliminar la cuenta activa ni el administrador demo.\n");
  } else if (user_to_delete->rol == STUDENT) {
    bool has_assignments = false;
    if (!app_student_has_assignments(session, user_to_delete->code, &has_assignments)) {
      fprintf(stderr, "No se puede eliminar el estudiante sin validar sus asignaciones.\n");
    } else if (has_assignments) {
      printf("Primero quita el estudiante de sus profesores asignados.\n");
    } else if (get_yes_or_not("eliminar este usuario") &&
               admin_user_delete(session->user, user_to_delete)) {
      printf("Usuario eliminado correctamente.\n");
    }
  } else if (get_yes_or_not("eliminar este usuario")) {
    if (admin_user_delete(session->user, user_to_delete))
      printf("Usuario eliminado correctamente.\n");
  }

  free(code);
}

/* Obtiene la lista de usuarios, muestra sus datos no confidenciales y libera el arreglo. */
static void app_list_users(Session *session)
{
  if (hash_size(users_list) == 0) {
    printf("No hay usuarios registrados.\n");
    return;
  }

  size_t count = 0;
  User **users = admin_users_listed(session->user, &count);
  if (users == NULL) {
    fprintf(stderr, "No se pudo obtener la lista de usuarios.\n");
    return;
  }

  printf("Usuarios registrados:\n");
  for (size_t i = 0; i < count; i++)
    printf(" - Codigo: %s, rol: %d\n", users[i]->code, users[i]->rol);
  free(users);
}

/* Añade o quita un alumno y persiste el cambio de asignacion inmediatamente. */
static void app_change_professor_assignment(bool assign)
{
  char *professor_code = get_stdin_code();
  User *professor_account = user_find_by_code(professor_code);
  if (professor_account == NULL || professor_account->rol != PROFESSOR) {
    fprintf(stderr, "El codigo indicado no pertenece a un profesor.\n");
    free(professor_code);
    return;
  }

  Professor professor = {0};
  if (!db_recover_professor(professor_code, &professor)) {
    free(professor_code);
    return;
  }
  t_hash *students = hash_new(100);
  if (students == NULL) {
    fprintf(stderr, "No se pudo reservar la lista de asignaciones.\n");
    free(professor_code);
    return;
  }
  if (!db_recover_professor_students(&professor, students)) {
    db_professor_students_destroy(students);
    free(professor_code);
    return;
  }

  char *student_code = get_stdin_code();
  User *student_account = user_find_by_code(student_code);
  if (assign && (student_account == NULL || student_account->rol != STUDENT)) {
    fprintf(stderr, "Solo se pueden asignar cuentas con rol de estudiante.\n");
    db_professor_students_destroy(students);
    free(student_code);
    free(professor_code);
    return;
  }
  bool changed = assign
                   ? db_professor_assign_student(&professor, students, student_code)
                   : db_professor_unassign_student(&professor, students, student_code);
  if (changed)
    printf("La asignacion del estudiante se actualizo correctamente.\n");
  if (!db_professor_students_destroy(students))
    fprintf(stderr, "No se pudo liberar la lista de asignaciones.\n");
  free(student_code);
  free(professor_code);
}

/* Ejecuta las opciones permitidas y delega cada rol a su propio menu. */
static bool app_run_role_menu(Session *session)
{
  if (session->user->rol == PROFESSOR)
    return professor_run_menu(&session->profile.professor, session->role_data.students);
  if (session->user->rol == STUDENT)
    return student_run_menu(&session->profile.student, session->role_data.materias);

  int option;
  do {
    printf("\nSesion de administrador: %s %s\n",
           session->profile.administrator.name,
           session->profile.administrator.last_name);
    printf("1. Crear usuario\n");
    printf("2. Actualizar usuario\n");
    printf("3. Eliminar usuario\n");
    printf("4. Listar usuarios\n");
    printf("5. Asignar estudiante a profesor\n");
    printf("6. Quitar estudiante de profesor\n");
    printf("0. Cerrar sesion y salir\n");
    option = get_input_int("una opcion");
    switch (option) {
      case 1:
        app_create_user(session);
        break;
      case 2:
        app_update_user(session);
        break;
      case 3:
        app_delete_user(session);
        break;
      case 4:
        app_list_users(session);
        break;
      case 5:
        app_change_professor_assignment(true);
        break;
      case 6:
        app_change_professor_assignment(false);
        break;
      case 0:
        break;
      default:
        printf("Opcion invalida.\n");
        break;
    }
  } while (option != 0);
  return true;
}

/* Inicializa una ficha demo solo si todavia no existe; no tapa archivos corruptos. */
static bool app_ensure_demo_administrator_profile(const User *root)
{
  char path[sizeof("db/0/") + MAX_CODE_LENGTH + sizeof(".bin")];
  int length = snprintf(path, sizeof(path), "db/0/%s.bin", root->code);
  if (length < 0 || (size_t)length >= sizeof(path)) {
    fprintf(stderr, "La ruta del perfil administrador es demasiado larga.\n");
    return false;
  }

  struct stat info;
  if (stat(path, &info) == 0) {
    if (!S_ISREG(info.st_mode)) {
      fprintf(stderr, "La ruta del perfil administrador no es un archivo regular.\n");
      return false;
    }
    return true;
  }
  if (errno != ENOENT) {
    fprintf(stderr, "No se pudo consultar el perfil inicial '%s': %s\n",
            path, strerror(errno));
    return false;
  }

  Administrator profile = {0};
  strcpy(profile.code, root->code);
  strcpy(profile.name, "Administrador");
  strcpy(profile.last_name, "Demo");
  return db_save_administrator(&profile);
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

  if (!app_ensure_demo_administrator_profile(root)) {
    free_users_list();
    return EXIT_FAILURE;
  }

  if (!db_save_users()) {
    free_users_list();
    return EXIT_FAILURE;
  }

  User *authenticated_user = auth_login_user();
  if (authenticated_user == NULL) {
    free_users_list();
    return EXIT_FAILURE;
  }

  Session session;
  if (!session_open(&session, authenticated_user)) {
    free_users_list();
    return EXIT_FAILURE;
  }
  bool menu_ok = app_run_role_menu(&session);
  bool session_closed = session_close(&session);

  if (!db_save_users() || !menu_ok || !session_closed) {
    free_users_list();
    return EXIT_FAILURE;
  }

  free_users_list();
  return EXIT_SUCCESS;
}