
#include "hash_utils.h"
#include <stdlib.h>

size_t hash_function(const char *key, size_t capacity)
{
    size_t hash;

    hash = 5381;
    while (*key)
        hash = ((hash << 5) + hash) + (unsigned char)*key++;
    return (hash % capacity);
}

char *hash_strdup(const char *str)
{
    size_t  i;
    char    *copy;

    i = 0;
    while (str[i])
        i++;
    copy = malloc(i + 1);
    if (!copy)
        return NULL;
    i = 0;
    while (str[i])
    {
        copy[i] = str[i];
        i++;
    }
    copy[i] = '\0';
    return copy;
}

int hash_strcmp(const char *s1, const char *s2)
{
    while (*s1 && *s1 == *s2)
    {
        s1++;
        s2++;
    }
    return ((unsigned char)*s1 - (unsigned char)*s2);
}
