
#ifndef HASH_H
# define HASH_H

  # include <stdlib.h>
  # include <stddef.h>

  typedef struct s_node
  {
      struct s_node  *next;
      struct s_node  *back;
      char           *key;
      void           *value;
  }   t_node;

  typedef struct s_bucket
  {
      size_t  size;
      t_node  *first;
  }   t_bucket;

  typedef struct s_hash
  {
      size_t      capacity;
      size_t      size;
      t_bucket    *buckets;
  }   t_hash;

  /* Initialization */
  t_hash  *hash_new(size_t capacity); // crea un nuevo hash segun la capacity

  /* Operations */
  int     hash_insert(t_hash *self, const char *key, void *value);
  void    *hash_get(t_hash *self, const char *key);
  int     hash_remove(t_hash *self, const char *key);

  /* Information */
  size_t  hash_size(t_hash *self);
  size_t  hash_capacity(t_hash *self);
  char    **hash_get_keys(t_hash *self);

  /* Memory management */
  void    hash_clear(t_hash *self);
  void    hash_destroy(t_hash *self);

#endif
