#ifndef GENERAL_INPUT_FUNCTIONS_h
#define GENERAL_INPUT_FUNCTIONS_h

#include <stdbool.h>
#include <stdarg.h>
#include <assert.h>
#include <stdlib.h>

void limpieza_stdin( void );
void press_enter_to_continue( void );

void print_input_exception( const char * format , ...);

#endif