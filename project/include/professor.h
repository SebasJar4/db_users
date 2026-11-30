#ifndef PROFESSOR_H
#define PROFESSOR_H

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Muestra el perfil del profesor autenticado. */
bool professor_print_profile(const Professor *professor);

/* Muestra los perfiles que ya estan cargados en el hash de asignaciones. */
bool professor_list_students(t_hash *students);

/* Lee y muestra las materias de un estudiante asignado al profesor. */
bool professor_list_student_grades(t_hash *students, const char *student_code);

/* Cambia la nota de una materia existente y persiste el cambio de inmediato. */
bool professor_update_student_grade(t_hash *students, const char *student_code,
                                    const char *subject_code, float grade);

/* Ejecuta el menu docente con la lista de asignaciones ya cargada en memoria. */
bool professor_run_menu(const Professor *professor, t_hash *students);

#endif
