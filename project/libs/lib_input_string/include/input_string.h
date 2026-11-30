#ifndef INPUT_STRING_lib
#define INPUT_STRING_lib

#include<stdbool.h>
#include<stdlib.h>
/* Lee una linea y copia hasta size_arr - 1 caracteres, terminando en '\0'. */
bool fill_array_of_stin ( char * arr , const size_t size_arr );

/* Lee hasta salto de linea o EOF y devuelve una cadena asignada dinamicamente.
 * Quien llama debe liberar el resultado.
 */
char * get_str_stdin ();

/* Comprueba str con una expresion regular extendida POSIX. */
bool validate_data ( const char * extended_exp , const char * str );

/* Pide una cadena que cumpla longitud y, opcionalmente, una expresion regular.
 * Repite la solicitud hasta recibir una entrada valida; caller debe liberar el resultado.
 */
char * get_x_string ( char * name_of_get , size_t min_characters , size_t max_characters , bool need_regex, char * regex_validate_string  );

#endif