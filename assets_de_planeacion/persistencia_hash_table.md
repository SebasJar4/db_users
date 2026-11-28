# Persistencia de Hash Table en C

  

Guía resumida para guardar y cargar una tabla hash con encadenamiento doble (`t_hash`, `t_bucket`, `t_node`) en un archivo binario sin almacenar punteros crudos de memoria.

  

## Estructuras

  

```c

typedef struct s_node

{

struct s_node *next;

struct s_node *back;

char *key;

void *value;

} t_node;

  

typedef struct s_bucket

{

size_t size;

t_node *first;

} t_bucket;

  

typedef struct s_hash

{

size_t capacity;

size_t size;

t_bucket *buckets;

} t_hash;del codigo fuente de carpetas del proyecto

  

Sera una estructura jerarquica donde habra un makefile maestro y el codigo propio del proyecto estaran en la "raiz", este tendra sus .c y .h "publicos", las librerias creadas se podran en lib, cual dara un .a maestro de las librerias compiladas estaticas, y el makefile maestro terminara de compilar la app y dejara en build.

  

~~~

./

│

├── Makefile

│

├── include/

│ └── app.h

│

├── src/

│ ├── main.c

│ └── app.c

│

├── build/

│

└── libs/

│

├── Makefile

│

├── build/

│ └── master.a

│

├── lib_x/

│ ├── Makefile

│ ├── include/

│ │ └── x.h

│ ├── src/

│ │ ├── x1.h

│ │ ├── x1.c

│ │ └── main.c

│ └── build/

│ ├── x.o

│ └── libx.a

│

├── lib_x2/

│ ├── Makefile

│ ├── include/

│ ├── src/

│ └── build/

│

└── lib_x3/

├── Makefile

├── include/

├── src/

└── build/

~~~

  

## Como guardar la tabla hash idea general

  

Guía resumida para guardar y cargar una tabla hash con encadenamiento doble (`t_hash`, `t_bucket`, `t_node`) en un archivo binario sin almacenar punteros crudos de memoria.

  

### Estructuras

  

```c

typedef struct s_node

{

struct s_node *next;

struct s_node *back;

char *key;

void *value;

} t_node;

  

typedef struct s_bucket

{

size_t size;

t_node *first;

} t_bucket;

  

typedef struct s_hash

{

size_t capacity;

size_t size;

t_bucket *buckets;

} t_hash;

```

  

### Formato en archivo (en orden)

1. Cabecera t_hash: capacity (size_t) y size (size_t).

2. Por cada bucket (0 a capacity - 1):

  

- bucket.size (size_t, cantidad de nodos).

- **Por cada nodo** (0 a bucket.size - 1, siguiendo next):

- Key: estructura fija (si char fijo[N]) o key_len (size_t) + bytes de key.

- Value (void *): datos fijos de tamaño value_size (o val_size + bytes si varía).

  

> Los punteros next, back, first y buckets no se guardan; se reconstruyen al cargar.

  

### **Guardar** (t_hash -> .bin)

  

~~~ c

int hash_guardar(const char *ruta, const t_hash *ht, size_t value_size)

{

FILE *f = fopen(ruta, "wb");

if (!f || !ht)

return (0);

  

fwrite(&ht->capacity, sizeof(size_t), 1, f);

fwrite(&ht->size, sizeof(size_t), 1, f);

  

for (size_t i = 0; i < ht->capacity; i++)

{

t_bucket *b = &ht->buckets[i];

fwrite(&b->size, sizeof(size_t), 1, f);

  

t_node *curr = b->first;

for (size_t j = 0; j < b->size && curr; j++)

{

size_t key_len = curr->key ? strlen(curr->key) : 0;

fwrite(&key_len, sizeof(size_t), 1, f);

if (key_len > 0)

fwrite(curr->key, 1, key_len, f);

  

if (value_size > 0 && curr->value)

fwrite(curr->value, value_size, 1, f);

  

curr = curr->next;

}

}

fclose(f);

return (1);

}

~~~

  

### Cargar (.bin -> t_hash )

~~~ c

t_hash *hash_cargar(const char *ruta, size_t value_size)

{

FILE *f = fopen(ruta, "rb");

if (!f)

return (NULL);

  

t_hash *ht = calloc(1, sizeof(t_hash));

fread(&ht->capacity, sizeof(size_t), 1, f);

fread(&ht->size, sizeof(size_t), 1, f);

ht->buckets = calloc(ht->capacity, sizeof(t_bucket));

  

for (size_t i = 0; i < ht->capacity; i++)

{

t_bucket *b = &ht->buckets[i];

fread(&b->size, sizeof(size_t), 1, f);

  

t_node *tail = NULL;

for (size_t j = 0; j < b->size; j++)

{

t_node *nodo = calloc(1, sizeof(t_node));

  

size_t key_len = 0;

fread(&key_len, sizeof(size_t), 1, f);

nodo->key = malloc(key_len + 1);

if (key_len > 0)

fread(nodo->key, 1, key_len, f);

nodo->key[key_len] = '\0';

  

if (value_size > 0)

{

nodo->value = malloc(value_size);

fread(nodo->value, value_size, 1, f);

}

  

nodo->back = tail;

if (!b->first)

b->first = nodo;

else

tail->next = nodo;

tail = nodo;

}

}

fclose(f);

return (ht);

}

~~~

  

### Checklist rápido

  

Mantén b->size siempre sincronizado con los nodos reales de cada bucket.

  

Si key es una estructura con char fijo[N], haz fwrite(&struct_key, sizeof(struct_key), 1, f) y fread directo sin key_len.

  

Si value tiene punteros internos, serializa esos punteros igual que key en vez de copiar el struct crudo.