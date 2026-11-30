#ifndef STUDENT_h
#define STUDENT_h

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Muestra el perfil propio del estudiante autenticado. */
bool student_print_profile(const Student *student);

/* Muestra las materias y notas ya cargadas en memoria para el estudiante. */
bool student_list_grades(t_hash *materias);

/* Ejecuta el menu de solo lectura con perfil y materias ya recuperados. */
bool student_run_menu(const Student *student, t_hash *materias);

#endif