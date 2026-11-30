#ifndef RECOVER_INFO_H
#define RECOVER_INFO_H

#include <stdbool.h>
#include "structs.h"
#include "hash.h"

/* Recupera users.bin a una tabla vacia; si el archivo no existe, deja la tabla vacia.
 * Retorna false si el formato, los registros o una operacion de memoria fallan.
 */
bool db_recover_users(void);

/* Carga las materias de student en un hash ya creado y vacio.
 * Si no existe el archivo, el hash permanece vacio y retorna true.
 */
bool db_recover_materias(const Student *student, t_hash *materias);

/* Recupera el perfil asociado a code y lo copia en student solo si es valido. */
bool db_recover_student(const char *code, Student *student);

/* Recupera y valida el perfil administrativo asociado a code. */
bool db_recover_administrator(const char *code, Administrator *administrator);

/* Recupera y valida el perfil docente asociado a code. */
bool db_recover_professor(const char *code, Professor *professor);

/* Recupera perfiles de estudiantes asignados en un hash vacio; archivo ausente = lista vacia. */
bool db_recover_professor_students(const Professor *professor, t_hash *students);

#endif
