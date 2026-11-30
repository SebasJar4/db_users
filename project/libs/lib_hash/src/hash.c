
#include "hash.h"
#include "hash_utils.h"

/* Asigna un nodo y una copia de su clave; el valor sigue siendo propiedad del caller. */
static t_node *node_new(const char *key, void *value)
{
    t_node *node;

    node = malloc(sizeof(t_node));
    if (!node)
        return NULL;

    node->key = hash_strdup(key);
    if (!node->key)
    {
        free(node);
        return NULL;
    }

    node->value = value;
    node->next = NULL;
    node->back = NULL;

    return node;
}

/* Busca key en una cubeta y devuelve el nodo existente o NULL. */
static t_node *node_find(t_bucket *bucket, const char *key)
{
    t_node *current;

    current = bucket->first;
    while (current)
    {
        if (hash_strcmp(current->key, key) == 0)
            return current;
        current = current->next;
    }
    return NULL;
}

/* Initialization */

t_hash *hash_new(size_t capacity)
{
    t_hash *self;

    if (capacity == 0)
        return NULL;

    self = malloc(sizeof(t_hash));
    if (!self)
        return NULL;

    self->buckets = calloc(capacity, sizeof(t_bucket));
    if (!self->buckets)
    {
        free(self);
        return NULL;
    }

    self->capacity = capacity;
    self->size = 0;

    return self;
}

/* Insert */

int hash_insert(t_hash *self, const char *key, void *value)
{
    size_t      index;
    t_node      *node;
    t_bucket    *bucket;

    if (!self || !key)
        return -1;

    index = hash_function(key, self->capacity);
    bucket = &self->buckets[index];

    node = node_find(bucket, key);
    if (node)
    {
        node->value = value;
        return 0;
    }

    node = node_new(key, value);
    if (!node)
        return -1;

    node->next = bucket->first;
    if (bucket->first)
        bucket->first->back = node;

    bucket->first = node;
    bucket->size++;
    self->size++;

    return 0;
}

/* Get */

void *hash_get(t_hash *self, const char *key)
{
    size_t      index;
    t_node      *node;

    if (!self || !key)
        return NULL;

    index = hash_function(key, self->capacity);
    node = node_find(&self->buckets[index], key);

    if (!node)
        return NULL;

    return node->value;
}

/* Recorre los valores sin asignar un arreglo temporal de claves. */
void hash_for_each_value(t_hash *self, void (*callback)(void *value))
{
    if (!self || !callback)
        return;

    for (size_t i = 0; i < self->capacity; i++)
    {
        t_node *current = self->buckets[i].first;
        while (current)
        {
            callback(current->value);
            current = current->next;
        }
    }
}

/* Remove */
int hash_remove(t_hash *self, const char *key)
{
    size_t      index;
    t_node      *node;
    t_bucket    *bucket;

    if (!self || !key)
        return -1;

    index = hash_function(key, self->capacity);
    bucket = &self->buckets[index];

    node = node_find(bucket, key);
    if (!node)
        return -1;

    if (node->back)
        node->back->next = node->next;
    else
        bucket->first = node->next;

    if (node->next)
        node->next->back = node->back;

    free(node->key);
    free(node);

    bucket->size--;
    self->size--;

    return 0;
}

/* Information */

size_t hash_size(t_hash *self)
{
    return (self ? self->size : 0);
}

size_t hash_capacity(t_hash *self)
{
    return (self ? self->capacity : 0);
}

/* Return an array containing all keys */

char **hash_get_keys(t_hash *self)
{
    char        **keys;
    size_t      i;
    size_t      j;
    t_node      *current;

    if (!self)
        return NULL;

    keys = malloc(sizeof(char *) * (self->size + 1));
    if (!keys)
        return NULL;

    j = 0;
    i = 0;
    while (i < self->capacity)
    {
        current = self->buckets[i].first;
        while (current)
        {
            keys[j] = hash_strdup(current->key);
            if (!keys[j])
            {
                while (j > 0)
                    free(keys[--j]);
                free(keys);
                return NULL;
            }
            j++;
            current = current->next;
        }
        i++;
    }
    keys[j] = NULL;
    return keys;
}

/* Clear */

void hash_clear(t_hash *self)
{
    size_t      i;
    t_node      *current;
    t_node      *next;

    if (!self)
        return;

    i = 0;
    while (i < self->capacity)
    {
        current = self->buckets[i].first;
        while (current)
        {
            next = current->next;
            free(current->key);
            free(current);
            current = next;
        }
        self->buckets[i].first = NULL;
        self->buckets[i].size = 0;
        i++;
    }
    self->size = 0;
}

/* Destroy */

void hash_destroy(t_hash *self)
{
    if (!self)
        return;

    hash_clear(self);
    free(self->buckets);
    free(self);
}
