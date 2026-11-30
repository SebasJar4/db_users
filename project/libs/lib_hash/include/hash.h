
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

  /* Crea una tabla con capacity buckets; capacity debe ser mayor que cero. */
  t_hash  *hash_new(size_t capacity); // crea un nuevo hash segun la capacity

  /* Inserta key/value; una clave repetida reemplaza su valor. No libera valores.
   * Devuelve 0 si tuvo exito y -1 si hubo error.
   */
  int     hash_insert(t_hash *self, const char *key, void *value);

  /* Busca key y devuelve el valor prestado, o NULL si no existe. */
  void    *hash_get(t_hash *self, const char *key);

  /* Llama callback una vez por valor; callback no debe modificar la tabla. */
  void    hash_for_each_value(t_hash *self, void (*callback)(void *value));

  /* Elimina el nodo y su clave, pero no libera el valor. 0 indica exito. */
  int     hash_remove(t_hash *self, const char *key);

  /* Devuelven cantidad y capacidad; para self NULL devuelven cero. */
  size_t  hash_size(t_hash *self);
  size_t  hash_capacity(t_hash *self);

  /* Devuelve un arreglo terminado en NULL con copias de las claves.
   * Quien llama libera cada clave y luego el arreglo.
   */
  char    **hash_get_keys(t_hash *self);

  /* Elimina nodos y claves, pero conserva la tabla y no libera los valores. */
  void    hash_clear(t_hash *self);

  /* Libera la tabla, sus nodos y claves; no libera los valores almacenados. */
  void    hash_destroy(t_hash *self);

#endif
