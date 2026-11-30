#include "professor.h"

#include "get_stdin_user.h"
#include "general_input_functions.h"
#include "basic_inputs.h"
#include "recover_info.h"
#include "save_info.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Libera las materias recuperadas y su tabla hash. */
static bool professor_destroy_materias(t_hash *materias)
{
  if (materias == NULL)
    return true;

  hash_for_each_value(materias, free);
  hash_destroy(materias);
  return true;
}

/* Recupera una vez las notas del alumno y devuelve el hash listo para consultar. */
static t_hash *professor_load_materias(const Student *student)
{
  t_hash *materias = hash_new(16);
  if (materias == NULL) {
    print_input_exception("No se pudo reservar la tabla de materias.");
    return NULL;
  }
  if (!db_recover_materias(student, materias)) {
    hash_destroy(materias);
    print_input_exception("No se pudieron cargar las materias del estudiante.");
    return NULL;
  }
  return materias;
}

bool professor_print_profile(const Professor *professor)
{
  if (professor == NULL) {
    print_input_exception("No se puede mostrar un perfil de profesor nulo.");
    return false;
  }
  printf("Perfil del profesor:\n");
  printf(" - Codigo: %s\n", professor->code);
  printf(" - Nombre: %s %s\n", professor->name, professor->last_name);
  return true;
}

bool professor_list_students(t_hash *students)
{
  if (students == NULL) {
    print_input_exception("La lista de estudiantes asignados no esta disponible.");
    return false;
  }
  size_t count = hash_size(students);
  if (count == 0) {
    printf("No tienes estudiantes asignados.\n");
    return true;
  }

  char **codes = hash_get_keys(students);
  if (codes == NULL) {
    print_input_exception("No se pudieron obtener los estudiantes asignados.");
    return false;
  }
  printf("Estudiantes asignados:\n");
  for (size_t i = 0; i < count; i++) {
    Student *student = hash_get(students, codes[i]);
    if (student == NULL) {
      print_input_exception("No se encontro el perfil del estudiante '%s'.", codes[i]);
      for (size_t j = i; j < count; j++)
        free(codes[j]);
      for (size_t j = 0; j < i; j++)
        free(codes[j]);
      free(codes);
      return false;
    }
    printf(" - %s %s (codigo %s)\n",
           student->name, student->last_name, student->code);
    free(codes[i]);
  }
  free(codes);
  return true;
}

bool professor_list_student_grades(t_hash *students, const char *student_code)
{
  if (students == NULL || student_code == NULL) {
    print_input_exception("La consulta de notas no tiene datos suficientes.");
    return false;
  }
  Student *student = hash_get(students, student_code);
  if (student == NULL) {
    print_input_exception("El estudiante '%s' no esta asignado a este profesor.", student_code);
    return false;
  }

  t_hash *materias = professor_load_materias(student);
  if (materias == NULL)
    return false;
  size_t count = hash_size(materias);
  if (count == 0) {
    printf("El estudiante aun no tiene materias registradas.\n");
    return professor_destroy_materias(materias);
  }

  char **codes = hash_get_keys(materias);
  if (codes == NULL) {
    print_input_exception("No se pudieron enumerar las materias del estudiante.");
    if (!professor_destroy_materias(materias))
      print_input_exception("La tabla de materias no se pudo liberar.");
    return false;
  }
  printf("Materias y notas de %s %s:\n", student->name, student->last_name);
  for (size_t i = 0; i < count; i++) {
    Materia *materia = hash_get(materias, codes[i]);
    if (materia == NULL) {
      print_input_exception("No se encontro la materia '%s'.", codes[i]);
      for (size_t j = i; j < count; j++)
        free(codes[j]);
      for (size_t j = 0; j < i; j++)
        free(codes[j]);
      free(codes);
      if (!professor_destroy_materias(materias))
        print_input_exception("La tabla de materias no se pudo liberar.");
      return false;
    }
    printf(" - %s: %s, nota %.2f\n", materia->code, materia->name, materia->grade);
    free(codes[i]);
  }
  free(codes);
  return professor_destroy_materias(materias);
}

bool professor_update_student_grade(t_hash *students, const char *student_code,
                                    const char *subject_code, float grade)
{
  if (students == NULL || student_code == NULL || subject_code == NULL ||
      !isfinite(grade) || grade < MIN_GRADE || grade > MAX_GRADE) {
    print_input_exception("La nota debe ser un valor finito entre %.0f y %.0f.",
                          (double)MIN_GRADE, (double)MAX_GRADE);
    return false;
  }
  Student *student = hash_get(students, student_code);
  if (student == NULL) {
    print_input_exception("El estudiante '%s' no esta asignado a este profesor.", student_code);
    return false;
  }

  t_hash *materias = professor_load_materias(student);
  if (materias == NULL)
    return false;
  Materia *materia = hash_get(materias, subject_code);
  if (materia == NULL) {
    print_input_exception("No existe la materia '%s' para el estudiante.", subject_code);
    if (!professor_destroy_materias(materias))
      print_input_exception("La tabla de materias no se pudo liberar.");
    return false;
  }

  float previous_grade = materia->grade;
  materia->grade = grade;
  bool ok = db_save_materias(student, materias);
  if (!ok) {
    materia->grade = previous_grade;
    print_input_exception("No se pudo guardar la nueva nota.");
  }
  if (!professor_destroy_materias(materias)) {
    ok = false;
    print_input_exception("No se pudo liberar la tabla de materias.");
  }
  return ok;
}

bool professor_run_menu(const Professor *professor, t_hash *students)
{
  if (professor == NULL || students == NULL) {
    print_input_exception("No se puede iniciar el menu sin perfil y asignaciones.");
    return false;
  }

  int option;
  do {
    printf("\nSesion de profesor: %s %s\n", professor->name, professor->last_name);
    printf("1. Consultar estudiantes asignados\n");
    printf("2. Consultar materias y notas de un estudiante\n");
    printf("3. Actualizar nota de una materia existente\n");
    printf("4. Consultar mi informacion\n");
    printf("0. Cerrar sesion y salir\n");
    option = get_input_int("una opcion");

    if (option == 1) {
      professor_list_students(students);
    } else if (option == 2) {
      char *student_code = get_stdin_code_for(
        "el codigo del estudiante asignado cuyas notas desea consultar");
      professor_list_student_grades(students, student_code);
      free(student_code);
    } else if (option == 3) {
      char *student_code = get_stdin_code_for("el codigo del estudiante asignado");
      char *subject_code = get_stdin_code_for(
        "el codigo de la materia cuya nota desea cambiar");
      double grade = get_input_double("la nueva nota");
      Student *student = hash_get(students, student_code);
      if (student == NULL) {
        print_input_exception("El estudiante no esta asignado a este profesor.");
      } else if (!isfinite(grade) || grade < MIN_GRADE || grade > MAX_GRADE) {
        print_input_exception("La nota debe ser un valor finito entre 0 y 5.");
      } else {
        t_hash *materias = professor_load_materias(student);
        if (materias != NULL) {
          Materia *materia = hash_get(materias, subject_code);
          if (materia == NULL) {
            print_input_exception("No existe la materia '%s' para el estudiante.", subject_code);
          } else {
            printf("\nCambio propuesto para %s %s (codigo %s):\n",
                   student->name, student->last_name, student->code);
            printf("  Nota de %s (%s): %.2f -> %.2f\n",
                   materia->name, materia->code, materia->grade, grade);
            if (!get_yes_or_not("confirmar el cambio de nota")) {
              printf("No se realizaron cambios.\n");
            } else if (professor_update_student_grade(students, student_code,
                                                      subject_code, (float)grade)) {
              printf("La nota se actualizo correctamente.\n");
            }
          }
          professor_destroy_materias(materias);
        }
      }
      free(subject_code);
      free(student_code);
    } else if (option == 4) {
      professor_print_profile(professor);
    } else if (option != 0) {
      print_input_exception("Opcion invalida.");
    }
  } while (option != 0);

  return true;
}
