#ifndef USER_h
#define USER_h

#include "structs.h"
#include "hash.h"

#include<stdbool.h>

extern t_hash *users_list;


void users_init(void);
void free_users_list(void);

bool is_unique_code( const char * code );
User * user_create ();
User ** users_listed (size_t *count);

User * user_set ( User * user , const char * code , const char * password , Rol rol ); // lo ingresa al hash_map y valida datos



char * user_get_code ( User * user );
char * user_get_password ( User * user );
Rol * user_get_rol ( User * user );
User *user_find_by_code(const char *code);


bool user_print_user ( User * user );


#endif