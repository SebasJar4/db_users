#ifndef USER_h
#define USER_h

#include "structs.h"
#include "hash.h"

#include<stdbool.h>

extern t_hash *users_list;

/* Inicializa la tabla global si todavia no existe. */
void users_init(void);

/* Libera los usuarios, nodos y memoria de la tabla global. */
void free_users_list(void);

/* Indica si code no aparece actualmente en la tabla global. */
bool is_unique_code( const char * code );

/* Pide datos por consola, crea el usuario y lo inserta en la tabla global. */
User * user_create ();

/* Crea un arreglo de punteros prestados a los usuarios; caller libera el arreglo.
 * Escribe la cantidad de elementos en count.
 */
User ** users_listed (size_t *count);

/* Valida, inicializa e inserta user en la tabla global. Devuelve user o NULL.
 * La tabla conserva el puntero hasta que se elimina el usuario o se libera la tabla.
 */
User * user_set ( User * user , const char * code , const char * password , Rol rol ); // lo ingresa al hash_map y valida datos


/* Devuelven campos internos de user; los punteros no deben liberarse.
 * user_get_password devuelve la contraseña en texto plano.
 */
char * user_get_code ( User * user );
char * user_get_password ( User * user );
Rol * user_get_rol ( User * user );

/* Busca code y devuelve un puntero prestado a la tabla, o NULL si no existe. */
User *user_find_by_code(const char *code);


/* Imprime los datos de user, incluida la contraseña; evitar en salidas visibles. */
bool user_print_user ( User * user );


#endif