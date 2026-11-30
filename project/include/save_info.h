#ifndef SAVE_INFO_H
#define SAVE_INFO_H

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Guarda todos los usuarios de la tabla global en db/users.bin. */
bool db_save_users(void);

/* Persiste el perfil del estudiante en db/2/<codigo>/user.bin. */
bool db_save_student(const Student *student);

/* Persiste todas las materias de student en db/2/<codigo>/subject.bin. */
bool db_save_materias(const Student *student, t_hash *materias);

/* Persiste el perfil del administrador en db/0/<codigo>.bin. */
bool db_save_administrator(const Administrator *administrator);

/* Persiste el perfil del profesor en db/1/<codigo>/user.bin. */
bool db_save_professor(const Professor *professor);

/* Persiste solo los codigos de estudiantes vinculados al profesor. */
bool db_save_professor_students(const Professor *professor, t_hash *students);

#endif