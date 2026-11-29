#include<stdlib.h>
#include<assert.h>
#include "utils.h"

/* Helper interno para liberar punteros previos de forma segura */
void replace_string_field(char **field, char *new_value) {
  assert(field != NULL && "Puntero a campo de cadena nulo");
  assert(new_value != NULL && "Nuevo valor de cadena nulo");
  free(*field);
  *field = new_value;
}
