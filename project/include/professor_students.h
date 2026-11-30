#ifndef PROFESSOR_STUDENTS_H
#define PROFESSOR_STUDENTS_H

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Agrega a la lista en memoria un estudiante con perfil persistido y guarda el cambio. */
bool db_professor_assign_student(const Professor *professor, t_hash *students,
                                 const char *student_code);

/* Elimina la asignacion de memoria y archivo; no borra el perfil del estudiante. */
bool db_professor_unassign_student(const Professor *professor, t_hash *students,
                                   const char *student_code);

/* Libera los perfiles Student y destruye el hash, que debe ser propiedad del caller. */
bool db_professor_students_destroy(t_hash *students);

#endif
