#ifndef SAVE_INFO_H
#define SAVE_INFO_H

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Guarda todos los usuarios de la tabla global en db/users.bin. */
bool db_save_users(void);

/* Interfaz prevista para persistir una ficha de estudiante (aun sin implementar). */
bool db_save_student( Student * student );

/* Persiste todas las materias de student en db/2/<codigo>/subject.bin. */
bool db_save_materias(const Student *student, t_hash *materias);

#endif