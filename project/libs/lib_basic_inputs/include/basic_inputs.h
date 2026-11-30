#ifndef BASIC_INPUT_FUNCTIONS
#define BASIC_INPUT_FUNCTIONS

#include <stdbool.h>
#include <stdarg.h>
#include <assert.h>
#include <stdlib.h>

/* Solicita un entero por consola y repite hasta que scanf pueda leerlo. */
int get_input_int ( char * complete_str_message );

/* Solicita una respuesta numerica 0/1 y la devuelve como bool. */
bool get_yes_or_not( char * complete_str_message );

/* Solicita un double por consola y repite hasta que scanf pueda leerlo. */
double get_input_double ( char * complete_str_message );

#endif
