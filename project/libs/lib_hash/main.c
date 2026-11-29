// ejemplo de hash

#include "hash.h"
#include <stdio.h>

int main(void)
{
    t_hash  *users;
    int     john;
    int     alice;
    int     *result;
    char    **keys;
    size_t  i;

    john = 25;
    alice = 30;

    users = hash_new(128);
    if (!users)
        return (1);

    hash_insert(users, "john", &john);
    hash_insert(users, "alice", &alice);

    result = hash_get(users, "john");
    if (result)
        printf("John: %d\n", *result);

    printf("Total elements: %zu\n", hash_size(users));

    keys = hash_get_keys(users);
    if (keys)
    {
        i = 0;
        while (keys[i])
        {
            printf("Key: %s\n", keys[i]);
            free(keys[i]);
            i++;
        }
        free(keys);
    }

    hash_remove(users, "alice");

    hash_destroy(users);
    return (0);
}
