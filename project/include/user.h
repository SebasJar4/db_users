#ifndef USER_h
#define USER_h

#include "structs.h"
#include "hash.h"

#include<stdbool.h>

extern t_hash *users_list;


void users_init(void);
bool is_unique_code( char * code );
User * user_create ();
User ** users_listed (size_t *count);

char * user_get_code ( User * user );
char * user_get_password ( User * user );
char * user_get_rol ( User * user );
User *user_find_by_code(char *code);


#endif