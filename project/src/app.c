#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <math.h>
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
#include "general_input_functions.h"
#include "general_input_functions.h"
#include "input_string.h"

typedef union AppUserProfile {
  Administrator administrator;
  Professor professor;
  Student student;
} AppUserProfile;

static bool app_print_user_information(Session *session, const User *user);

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

static const char *app_role_name(Rol role)
{
  switch (role) {
    case ADMINISTRATOR:
      return "administrador";
    case PROFESSOR:
      return "profesor";
    case STUDENT:
      return "estudiante";
    default:
      return "rol invalido";
  }
}

/* Recopila el perfil de un rol para poder mostrarlo antes de confirmarlo. */
static bool app_read_user_profile(Rol role, const char *code, AppUserProfile *profile)
{
  if (code == NULL || profile == NULL)
    return false;

  memset(profile, 0, sizeof(*profile));
  if (role == ADMINISTRATOR) {
    char *name = app_read_profile_name();
    char *last_name = app_read_profile_last_name();
    strcpy(profile->administrator.code, code);
    strcpy(profile->administrator.name, name);
    strcpy(profile->administrator.last_name, last_name);
    free(last_name);
    free(name);
    return true;
  }

  if (role == PROFESSOR) {
    char *name = app_read_profile_name();
    char *last_name = app_read_profile_last_name();
    strcpy(profile->professor.code, code);
    strcpy(profile->professor.name, name);
    strcpy(profile->professor.last_name, last_name);
    free(last_name);
    free(name);
    return true;
  }

  if (role == STUDENT) {
    char *name = get_stdin_name();
    char *last_name = get_stdin_last_name();
    char *career = get_stdin_carrer();
    strcpy(profile->student.code, code);
    strcpy(profile->student.name, name);
    strcpy(profile->student.last_name, last_name);
    strcpy(profile->student.carrer, career);
    profile->student.semester = get_stdin_semester();
    free(career);
    free(last_name);
    free(name);
    return true;
  }

  print_input_exception("No se puede recopilar un perfil para un rol invalido.");
  return false;
}

static bool app_save_user_profile(Rol role, const AppUserProfile *profile)
{
  if (profile == NULL)
    return false;
  switch (role) {
    case ADMINISTRATOR:
      return db_save_administrator(&profile->administrator);
    case PROFESSOR:
      return db_save_professor(&profile->professor);
    case STUDENT:
      return db_save_student(&profile->student);
    default:
      print_input_exception("No se puede guardar un perfil para un rol invalido.");
      return false;
  }
}

static void app_print_profile_preview(Rol role, const AppUserProfile *profile)
{
  switch (role) {
    case ADMINISTRATOR:
      printf("  Perfil administrador: %s %s\n",
             profile->administrator.name, profile->administrator.last_name);
      break;
    case PROFESSOR:
      printf("  Perfil profesor: %s %s\n",
             profile->professor.name, profile->professor.last_name);
      break;
    case STUDENT:
      printf("  Perfil estudiante: %s %s; carrera: %s; semestre: %zu\n",
             profile->student.name, profile->student.last_name,
             profile->student.carrer, profile->student.semester);
      break;
    default:
      break;
  }
}

/* Comprueba en las asignaciones persistidas si un alumno sigue vinculado. */
static bool app_student_has_assignments(Session *session, const char *student_code,
                                        bool *has_assignments)
{
  size_t count = 0;
  User **accounts = admin_users_listed(session->user, &count);
  if (accounts == NULL) {
    print_input_exception("No se pudo consultar la lista de cuentas para validar asignaciones.");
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
      print_input_exception("No se pudieron comprobar las asignaciones del profesor '%s'.",
                            accounts[i]->code);
      if (students != NULL)
        db_professor_students_destroy(students);
      ok = false;
      break;
    }

    if (hash_get(students, student_code) != NULL)
      *has_assignments = true;
    if (!db_professor_students_destroy(students)) {
      print_input_exception("No se pudo liberar una lista de asignaciones.");
      ok = false;
    }
  }
  free(accounts);
  return ok;
}

/* Solicita datos de cuenta y crea el perfil requerido antes de confirmar el alta. */
static void app_create_user(Session *session)
{
  char *code = get_stdin_code_for("el codigo de la nueva cuenta");
  char *password = get_stdin_password();
  Rol role = get_stdin_rol();

  if (!admin_create_user(session->user, code, password, role)) {
    print_input_exception("No se pudo crear el usuario.");
  } else {
    User *created_user = user_find_by_code(code);
    AppUserProfile profile;
    if (created_user == NULL ||
        !app_read_user_profile(role, code, &profile) ||
        !app_save_user_profile(role, &profile)) {
      print_input_exception("No se guardo el perfil; se revertira el alta del usuario.");
      if (created_user != NULL &&
          !admin_user_delete(session->user, created_user))
        print_input_exception("No se pudo revertir el alta del usuario.");
      print_input_exception("No se pudo crear el usuario.");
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
  char *code = get_stdin_code_for("el codigo de la cuenta que se actualizara");
  User *user_to_update = user_find_by_code(code);
  if (user_to_update == NULL) {
    print_input_exception("No existe un usuario con ese codigo.");
    free(code);
    return;
  }

  char *password = get_stdin_password();
  Rol role = get_stdin_rol();
  Rol previous_role = user_to_update->rol;
  char previous_password[MAX_PASSWORD_LENGTH + 1];
  memcpy(previous_password, user_to_update->password, sizeof(previous_password));
  bool role_changed = role != previous_role;
  bool password_changed = strcmp(password, previous_password) != 0;
  AppUserProfile profile;
  bool can_continue = true;

  if (strcmp(user_to_update->code, "1") == 0 && role != ADMINISTRATOR) {
    print_input_exception("El administrador demo debe conservar el rol administrador.");
    can_continue = false;
  } else if (role_changed &&
             strcmp(user_to_update->code, session->user->code) == 0) {
    print_input_exception("No se puede cambiar el rol de la sesion activa.");
    can_continue = false;
  } else if (previous_role == STUDENT && role_changed) {
    bool has_assignments = false;
    if (!app_student_has_assignments(session, user_to_update->code, &has_assignments)) {
      print_input_exception("No se puede cambiar el rol sin validar sus asignaciones.");
      can_continue = false;
    } else if (has_assignments) {
      print_input_exception("Primero quita el estudiante de sus profesores asignados.");
      can_continue = false;
    }
  }

  if (can_continue && role_changed &&
      !app_read_user_profile(role, user_to_update->code, &profile)) {
    print_input_exception("No se pudo recopilar el nuevo perfil; no se cambio la cuenta.");
    can_continue = false;
  }

  if (can_continue && !role_changed && !password_changed) {
    printf("La cuenta ya tiene esos datos; no hay cambios que confirmar.\n");
    can_continue = false;
  }

  if (can_continue) {
    printf("\nCambios propuestos para la cuenta %s:\n", user_to_update->code);
    if (role_changed)
      printf("  Rol: %s -> %s\n", app_role_name(previous_role), app_role_name(role));
    if (password_changed)
      printf("  Contrasena: valor actual -> nuevo valor (oculto por seguridad)\n");
    if (role_changed)
      app_print_profile_preview(role, &profile);

    if (!get_yes_or_not("confirmar estos cambios")) {
      printf("No se realizaron cambios.\n");
    } else if (!admin_user_update(session->user, user_to_update, password, role)) {
      print_input_exception("No se pudo actualizar el usuario.");
    } else if (role_changed && !app_save_user_profile(role, &profile)) {
      user_to_update->rol = previous_role;
      memcpy(user_to_update->password, previous_password, sizeof(previous_password));
      print_input_exception("No se actualizo el perfil; se revirtieron los cambios de cuenta.");
    } else {
      printf("Usuario actualizado correctamente.\n");
    }
  }

  free(password);
  free(code);
}

/* Busca y elimina un usuario tras proteger la cuenta activa y la cuenta demo. */
static void app_delete_user(Session *session)
{
  char *code = get_stdin_code_for("el codigo de la cuenta que se eliminara");
  User *user_to_delete = user_find_by_code(code);
  if (user_to_delete == NULL) {
    print_input_exception("No existe un usuario con ese codigo.");
  } else if (strcmp(user_to_delete->code, session->user->code) == 0 ||
             strcmp(user_to_delete->code, "1") == 0) {
    print_input_exception("No se puede eliminar la cuenta activa ni el administrador demo.");
  } else if (user_to_delete->rol == STUDENT) {
    bool has_assignments = false;
    if (!app_student_has_assignments(session, user_to_delete->code, &has_assignments)) {
      print_input_exception("No se puede eliminar el estudiante sin validar sus asignaciones.");
    } else if (has_assignments) {
      print_input_exception("Primero quita el estudiante de sus profesores asignados.");
    } else if (!app_print_user_information(session, user_to_delete)) {
      print_input_exception("No se pudo mostrar la informacion; no se elimino el usuario.");
    } else if (get_yes_or_not("eliminar este usuario")) {
      if (admin_user_delete(session->user, user_to_delete))
        printf("Usuario eliminado correctamente.\n");
    }
  } else if (!app_print_user_information(session, user_to_delete)) {
    print_input_exception("No se pudo mostrar la informacion; no se elimino el usuario.");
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
    print_input_exception("No se pudo obtener la lista de usuarios.");
    return;
  }

  printf("Cuentas registradas:\n");
  for (size_t i = 0; i < count; i++)
    printf(" - Codigo: %s, rol: %s\n",
           users[i]->code, app_role_name(users[i]->rol));
  free(users);
}

static bool app_print_student_information(const Student *student)
{
  printf("  Codigo: %s\n", student->code);
  printf("  Nombre: %s %s\n", student->name, student->last_name);
  printf("  Carrera: %s\n", student->carrer);
  printf("  Semestre: %zu\n", student->semester);

  t_hash *materias = hash_new(16);
  if (materias == NULL) {
    print_input_exception("No se pudo reservar memoria para consultar las materias.");
    return false;
  }
  if (!db_recover_materias(student, materias)) {
    hash_destroy(materias);
    return false;
  }

  size_t count = hash_size(materias);
  bool ok = true;
  if (count == 0) {
    printf("  Materias: ninguna registrada\n");
  } else {
    char **codes = hash_get_keys(materias);
    if (codes == NULL) {
      print_input_exception("No se pudieron enumerar las materias del estudiante.");
      ok = false;
    } else {
      printf("  Materias y notas:\n");
      for (size_t i = 0; i < count; i++) {
        Materia *materia = hash_get(materias, codes[i]);
        if (materia == NULL) {
          print_input_exception("No se encontro la materia '%s'.", codes[i]);
          ok = false;
        } else {
          printf("    - %s: %s, nota %.2f\n",
                 materia->code, materia->name, materia->grade);
        }
        free(codes[i]);
      }
      free(codes);
    }
  }
  hash_for_each_value(materias, free);
  hash_destroy(materias);
  return ok;
}

static bool app_print_professor_students(const Professor *professor)
{
  t_hash *students = hash_new(16);
  if (students == NULL) {
    print_input_exception("No se pudo reservar memoria para consultar asignaciones.");
    return false;
  }
  if (!db_recover_professor_students(professor, students)) {
    db_professor_students_destroy(students);
    return false;
  }

  size_t count = hash_size(students);
  bool ok = true;
  if (count == 0) {
    printf("  Estudiantes asignados: ninguno\n");
  } else {
    char **codes = hash_get_keys(students);
    if (codes == NULL) {
      print_input_exception("No se pudieron enumerar los estudiantes asignados.");
      ok = false;
    } else {
      printf("  Estudiantes asignados:\n");
      for (size_t i = 0; i < count; i++) {
        Student *student = hash_get(students, codes[i]);
        if (student == NULL) {
          print_input_exception("No se encontro el perfil asignado '%s'.", codes[i]);
          ok = false;
        } else {
          printf("    Estudiante asignado:\n");
          if (!app_print_student_information(student))
            ok = false;
        }
        free(codes[i]);
      }
      free(codes);
    }
  }
  return db_professor_students_destroy(students) && ok;
}

/* Muestra el perfil y los datos academicos persistidos, nunca la contrasena. */
static bool app_print_user_information(Session *session, const User *user)
{
  if (session == NULL || user == NULL)
    return false;

  printf("\nInformacion de cuenta:\n");
  printf("  Codigo: %s\n", user->code);
  printf("  Rol: %s\n", app_role_name(user->rol));
  switch (user->rol) {
    case ADMINISTRATOR: {
      Administrator profile = {0};
      if (!db_recover_administrator(user->code, &profile))
        return false;
      printf("  Nombre: %s %s\n", profile.name, profile.last_name);
      return true;
    }
    case PROFESSOR: {
      Professor profile = {0};
      if (!db_recover_professor(user->code, &profile))
        return false;
      printf("  Nombre: %s %s\n", profile.name, profile.last_name);
      return app_print_professor_students(&profile);
    }
    case STUDENT: {
      Student profile = {0};
      if (!db_recover_student(user->code, &profile))
        return false;
      return app_print_student_information(&profile);
    }
    default:
      print_input_exception("No se puede mostrar un usuario con rol invalido.");
      return false;
  }
}

static void app_view_all_user_information(Session *session)
{
  size_t count = 0;
  User **users = admin_users_listed(session->user, &count);
  if (users == NULL) {
    print_input_exception("No se pudo obtener la lista de cuentas.");
    return;
  }
  if (count == 0)
    printf("No hay usuarios registrados.\n");

  bool ok = true;
  for (size_t i = 0; i < count; i++) {
    if (!app_print_user_information(session, users[i]))
      ok = false;
  }
  free(users);
  if (!ok)
    print_input_exception("Algunos datos no pudieron recuperarse; revise los mensajes anteriores.");
}

static void app_view_user_by_code(Session *session)
{
  char *code = get_stdin_code_for("el codigo de la cuenta que desea consultar");
  User *user = user_find_by_code(code);
  if (user == NULL)
    print_input_exception("No existe una cuenta con ese codigo.");
  else if (!app_print_user_information(session, user))
    print_input_exception("No se pudo mostrar la informacion de esta cuenta.");
  free(code);
}

static void app_print_session_profile(const Session *session)
{
  printf("\nMi informacion:\n");
  printf("  Codigo: %s\n", session->user->code);
  printf("  Rol: %s\n", app_role_name(session->user->rol));
  switch (session->user->rol) {
    case ADMINISTRATOR:
      printf("  Nombre: %s %s\n",
             session->profile.administrator.name,
             session->profile.administrator.last_name);
      break;
    case PROFESSOR:
      professor_print_profile(&session->profile.professor);
      break;
    case STUDENT:
      student_print_profile(&session->profile.student);
      student_list_grades(session->role_data.materias);
      break;
    default:
      print_input_exception("El rol de la sesion no es valido.");
      break;
  }
}

static bool app_confirm_assignment_change(const Professor *professor, t_hash *students,
                                          const Student *student, bool assign)
{
  printf("\nCambio propuesto:\n");
  printf("  %s %s (codigo %s) %s %s %s (codigo %s)\n",
         student->name, student->last_name, student->code,
         assign ? "se asignara a" : "se quitara de",
         professor->name, professor->last_name, professor->code);

  for (;;) {
    printf("1. Confirmar\n");
    printf("2. Ver estudiantes actualmente asignados\n");
    printf("0. Cancelar\n");
    int option = get_input_int("una opcion");
    if (option == 1)
      return true;
    if (option == 0) {
      printf("No se realizaron cambios.\n");
      return false;
    }
    if (option == 2) {
      if (!professor_list_students(students))
        print_input_exception("No se pudo mostrar la lista de asignados.");
    } else {
      print_input_exception("Opcion invalida.");
    }
  }
}

/* Añade o quita un alumno tras mostrar el cambio y permitir revisar asignaciones. */
static void app_change_professor_assignment(bool assign)
{
  char *professor_code = get_stdin_code_for("el codigo del profesor");
  User *professor_account = user_find_by_code(professor_code);
  if (professor_account == NULL || professor_account->rol != PROFESSOR) {
    print_input_exception("El codigo indicado no pertenece a un profesor.");
    free(professor_code);
    return;
  }

  Professor professor = {0};
  if (!db_recover_professor(professor_code, &professor)) {
    print_input_exception("No se pudo cargar el perfil del profesor.");
    free(professor_code);
    return;
  }
  t_hash *students = hash_new(100);
  if (students == NULL) {
    print_input_exception("No se pudo reservar la lista de asignaciones.");
    free(professor_code);
    return;
  }
  if (!db_recover_professor_students(&professor, students)) {
    db_professor_students_destroy(students);
    print_input_exception("No se pudieron cargar las asignaciones del profesor.");
    free(professor_code);
    return;
  }
  printf("Profesor seleccionado: %s %s (codigo %s)\n",
         professor.name, professor.last_name, professor.code);
  if (!professor_list_students(students)) {
    db_professor_students_destroy(students);
    free(professor_code);
    return;
  }

  char *student_code = get_stdin_code_for("el codigo del estudiante");
  User *student_account = user_find_by_code(student_code);
  if (assign && (student_account == NULL || student_account->rol != STUDENT)) {
    print_input_exception("Solo se pueden asignar cuentas con rol de estudiante.");
    db_professor_students_destroy(students);
    free(student_code);
    free(professor_code);
    return;
  }
  Student new_student = {0};
  Student *student = NULL;
  if (assign) {
    if (hash_get(students, student_code) != NULL) {
      print_input_exception("El estudiante ya esta asignado a este profesor.");
    } else if (db_recover_student(student_code, &new_student)) {
      student = &new_student;
    } else {
      print_input_exception("No se pudo cargar el perfil del estudiante.");
    }
  } else {
    student = hash_get(students, student_code);
    if (student == NULL)
      print_input_exception("El estudiante no esta asignado a este profesor.");
  }

  if (student != NULL &&
      app_confirm_assignment_change(&professor, students, student, assign)) {
    bool changed = assign
                     ? db_professor_assign_student(&professor, students, student_code)
                     : db_professor_unassign_student(&professor, students, student_code);
    if (changed)
      printf("La asignacion del estudiante se actualizo correctamente.\n");
    else
      print_input_exception("No se pudo actualizar la asignacion.");
  }
  if (!db_professor_students_destroy(students))
    print_input_exception("No se pudo liberar la lista de asignaciones.");
  free(student_code);
  free(professor_code);
}

static bool app_load_student_subjects(const char *student_code, Student *student,
                                      t_hash **materias)
{
  User *account = user_find_by_code(student_code);
  if (account == NULL || account->rol != STUDENT) {
    print_input_exception("El codigo indicado no pertenece a una cuenta de estudiante.");
    return false;
  }
  if (!db_recover_student(student_code, student)) {
    print_input_exception("No se pudo recuperar el perfil del estudiante.");
    return false;
  }
  *materias = hash_new(16);
  if (*materias == NULL) {
    print_input_exception("No se pudo reservar memoria para las materias.");
    return false;
  }
  if (!db_recover_materias(student, *materias)) {
    hash_for_each_value(*materias, free);
    hash_destroy(*materias);
    *materias = NULL;
    print_input_exception("No se pudieron recuperar las materias del estudiante.");
    return false;
  }
  return true;
}

static void app_destroy_student_subjects(t_hash *materias)
{
  hash_for_each_value(materias, free);
  hash_destroy(materias);
}

static void app_manage_student_subject(bool add)
{
  char *student_code = get_stdin_code_for("el codigo del estudiante");
  Student student = {0};
  t_hash *materias = NULL;
  if (!app_load_student_subjects(student_code, &student, &materias)) {
    free(student_code);
    return;
  }

  if (add) {
    char *subject_code = get_stdin_code_for("el codigo de la materia que se agregara");
    if (hash_get(materias, subject_code) != NULL) {
      print_input_exception("El estudiante ya tiene una materia con ese codigo.");
    } else {
      char *subject_name = get_x_string("el nombre de la materia",
                                        MIN_NAME_LENGTH, MAX_NAME_LENGTH,
                                        true, NAME_REGEX_EXTEND);
      double grade = 0.0;
      do {
        grade = get_input_double("la nota inicial (entre 0 y 5)");
        if (!isfinite(grade) || grade < MIN_GRADE || grade > MAX_GRADE)
          print_input_exception("La nota debe ser un valor finito entre 0 y 5.");
      } while (!isfinite(grade) || grade < MIN_GRADE || grade > MAX_GRADE);

      Materia *materia = calloc(1, sizeof(*materia));
      if (materia == NULL) {
        print_input_exception("No hay memoria para crear la materia.");
      } else {
        strcpy(materia->code, subject_code);
        strcpy(materia->name, subject_name);
        materia->grade = (float)grade;
        printf("\nCambio propuesto para %s %s (codigo %s):\n",
               student.name, student.last_name, student.code);
        printf("  Agregar materia %s: %s con nota inicial %.2f\n",
               materia->code, materia->name, materia->grade);
        if (get_yes_or_not("confirmar el alta de esta materia")) {
          if (hash_insert(materias, materia->code, materia) != 0) {
            print_input_exception("No se pudo agregar la materia en memoria.");
            free(materia);
          } else if (!db_save_materias(&student, materias)) {
            if (hash_remove(materias, materia->code) == 0) {
              free(materia);
            } else {
              print_input_exception("No se pudo revertir la materia en memoria.");
            }
            print_input_exception("No se guardo la materia; se cancelo el cambio.");
          } else {
            printf("Materia agregada correctamente.\n");
          }
        } else {
          free(materia);
          printf("No se realizaron cambios.\n");
        }
      }
      free(subject_name);
    }
    free(subject_code);
  } else {
    char *subject_code = get_stdin_code_for("el codigo de la materia que se quitara");
    Materia *materia = hash_get(materias, subject_code);
    if (materia == NULL) {
      print_input_exception("No existe esa materia para el estudiante.");
    } else {
      printf("\nCambio propuesto para %s %s (codigo %s):\n",
             student.name, student.last_name, student.code);
      printf("  Quitar materia %s: %s (nota actual %.2f)\n",
             materia->code, materia->name, materia->grade);
      if (get_yes_or_not("confirmar la eliminacion de esta materia")) {
        if (hash_remove(materias, subject_code) != 0) {
          print_input_exception("No se pudo quitar la materia de memoria.");
        } else if (!db_save_materias(&student, materias)) {
          if (hash_insert(materias, materia->code, materia) != 0) {
            print_input_exception("No se pudo restaurar la materia en memoria.");
            free(materia);
          }
          print_input_exception("No se guardo la eliminacion; se cancelo el cambio.");
        } else {
          free(materia);
          printf("Materia eliminada correctamente.\n");
        }
      } else {
        printf("No se realizaron cambios.\n");
      }
    }
    free(subject_code);
  }

  app_destroy_student_subjects(materias);
  free(student_code);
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
    printf("7. Ver informacion completa de todos los usuarios\n");
    printf("8. Ver informacion de un usuario por codigo\n");
    printf("9. Agregar materia a un estudiante\n");
    printf("10. Quitar materia a un estudiante\n");
    printf("11. Ver mi informacion\n");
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
      case 7:
        app_view_all_user_information(session);
        break;
      case 8:
        app_view_user_by_code(session);
        break;
      case 9:
        app_manage_student_subject(true);
        break;
      case 10:
        app_manage_student_subject(false);
        break;
      case 11:
        app_print_session_profile(session);
        break;
      case 0:
        break;
      default:
        print_input_exception("Opcion invalida.");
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
    print_input_exception("La ruta del perfil administrador es demasiado larga.");
    return false;
  }

  struct stat info;
  if (stat(path, &info) == 0) {
    if (!S_ISREG(info.st_mode)) {
      print_input_exception("La ruta del perfil administrador no es un archivo regular.");
      return false;
    }
    return true;
  }
  if (errno != ENOENT) {
    print_input_exception("No se pudo consultar el perfil inicial '%s': %s",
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
    print_input_exception("No se pudieron recuperar las cuentas.");
    free_users_list();
    return EXIT_FAILURE;
  }

  // Si no existe el usuario inicial con código "1", se crea uno con contraseña "pass1234." y rol de administrador
  User *root = user_find_by_code("1");
  if (root == NULL) {
    root = calloc(1, sizeof(*root));
    if (root == NULL) {
      print_input_exception("No hay memoria para inicializar el administrador demo.");
      free_users_list();
      return EXIT_FAILURE;
    }
    if (user_set(root, "1", "pass1234.", ADMINISTRATOR) == NULL) {
      free(root);
      free_users_list();
      return EXIT_FAILURE;
    }
  }


  if (root->rol != ADMINISTRATOR) {
    print_input_exception("El usuario inicial '1' no tiene rol de administrador.");
    free_users_list();
    return EXIT_FAILURE;
  }

  if (!app_ensure_demo_administrator_profile(root)) {
    print_input_exception("No se pudo inicializar el perfil del administrador demo.");
    free_users_list();
    return EXIT_FAILURE;
  }

  if (!db_save_users()) {
    print_input_exception("No se pudieron guardar las cuentas.");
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
    print_input_exception("No se pudieron cargar los datos de la sesion.");
    free_users_list();
    return EXIT_FAILURE;
  }
  bool menu_ok = app_run_role_menu(&session);
  bool session_closed = session_close(&session);

  if (!db_save_users()) {
    print_input_exception("No se pudieron guardar las cuentas al cerrar la sesion.");
    free_users_list();
    return EXIT_FAILURE;
  }
  if (!menu_ok) {
    print_input_exception("El menu del usuario no pudo terminar correctamente.");
    free_users_list();
    return EXIT_FAILURE;
  }
  if (!session_closed) {
    print_input_exception("No se pudo liberar correctamente la sesion.");
    free_users_list();
    return EXIT_FAILURE;
  }

  free_users_list();
  return EXIT_SUCCESS;
}