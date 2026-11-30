#ifndef SAVE_INFO_H
#define SAVE_INFO_H

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Guarda todos los usuarios de la tabla global en db/users.bin. */
bool db_save_users(void);

/* Interfaz prevista para persistir una ficha de estudiante (aun sin implementar). */
bool db_save_student( Student * student );

/* Interfaz prevista para persistir las materias de un estudiante (aun sin implementar). */
bool db_save_materia( Student * student, hast_t * materias_list );

#endif