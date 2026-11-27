
#ifndef HASH_UTILS_H
# define HASH_UTILS_H

# include <stddef.h>

size_t  hash_function(const char *key, size_t capacity);
char    *hash_strdup(const char *str);
int     hash_strcmp(const char *s1, const char *s2);

#endif
