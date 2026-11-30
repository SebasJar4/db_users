#include "student.h"

#include "basic_inputs.h"
#include "general_input_functions.h"

#include <stdio.h>
#include <stdlib.h>

bool student_print_profile(const Student *student)
{
  if (student == NULL) {
    print_input_exception("No se puede mostrar un perfil de estudiante nulo.");
    return false;
  }

  printf("Perfil del estudiante:\n");
  printf(" - Codigo: %s\n", student->code);
  printf(" - Nombre: %s %s\n", student->name, student->last_name);
  printf(" - Carrera: %s\n", student->carrer);
  printf(" - Semestre: %zu\n", student->semester);
  return true;
}

bool student_list_grades(t_hash *materias)
{
  if (materias == NULL) {
    print_input_exception("No se cargaron las materias del estudiante.");
    return false;
  }
  size_t count = hash_size(materias);
  if (count == 0) {
    printf("No tienes materias registradas.\n");
    return true;
  }

  char **codes = hash_get_keys(materias);
  if (codes == NULL) {
    print_input_exception("No se pudieron obtener las materias del estudiante.");
    return false;
  }
  printf("Tus materias y notas:\n");
  for (size_t i = 0; i < count; i++) {
    Materia *materia = hash_get(materias, codes[i]);
    if (materia == NULL) {
      print_input_exception("No se encontro la materia '%s'.", codes[i]);
      for (size_t j = i; j < count; j++)
        free(codes[j]);
      for (size_t j = 0; j < i; j++)
        free(codes[j]);
      free(codes);
      return false;
    }
    printf(" - %s: %s, nota %.2f\n", materia->code, materia->name, materia->grade);
    free(codes[i]);
  }
  free(codes);
  return true;
}

bool student_run_menu(const Student *student, t_hash *materias)
{
  if (student == NULL || materias == NULL) {
    print_input_exception("No se puede iniciar el menu sin perfil y materias cargados.");
    return false;
  }
  if (!student_print_profile(student))
    return false;

  int option;
  do {
    printf("\nSesion de estudiante: %s %s\n", student->name, student->last_name);
    printf("1. Consultar mi informacion\n");
    printf("2. Consultar mis notas\n");
    printf("0. Cerrar sesion y salir\n");
    option = get_input_int("una opcion");

    if (option == 1) {
      student_print_profile(student);
    } else if (option == 2) {
      student_list_grades(materias);
    } else if (option != 0) {
      print_input_exception("Opcion invalida.");
    }
  } while (option != 0);

  return true;
}
