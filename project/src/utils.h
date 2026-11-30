#ifndef UTILS_h
#define UTILS_h

/* Libera la cadena actual de *field y transfiere new_value al campo.
 * El llamador deja de ser propietario de new_value tras la llamada.
 */
void replace_string_field(char **field, char *new_value);

#endif