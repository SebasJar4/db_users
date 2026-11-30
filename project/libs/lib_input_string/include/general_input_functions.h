#ifndef GENERAL_INPUT_FUNCTIONS_h
#define GENERAL_INPUT_FUNCTIONS_h

#include <stdbool.h>
#include <stdarg.h>
#include <assert.h>
#include <stdlib.h>

/* Consume el resto de la linea actual de stdin. */
void limpieza_stdin( void );

/* Espera a que el usuario presione Enter. */
void press_enter_to_continue( void );

/* Imprime una excepcion con formato y espera confirmacion con Enter. */
void print_input_exception( const char * format , ...);

#endif