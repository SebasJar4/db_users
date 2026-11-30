
#ifndef HASH_UTILS_H
# define HASH_UTILS_H

# include <stddef.h>

/* Calcula el bucket de key; capacity debe ser mayor que cero. */
size_t  hash_function(const char *key, size_t capacity);

/* Duplica str en memoria dinamica; quien llama libera la copia. */
char    *hash_strdup(const char *str);

/* Compara dos cadenas y devuelve cero si son iguales. */
int     hash_strcmp(const char *s1, const char *s2);

#endif
