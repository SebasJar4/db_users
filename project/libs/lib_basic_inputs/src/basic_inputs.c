#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>


#include "basic_inputs.h"
#include "general_input_functions.h"

int get_input_int ( char * complete_str_message ) {
  
  assert( complete_str_message != NULL || strlen( complete_str_message ) > 0 ); // Evalue the string input

  int input;
  while ( true ) {
    // input
    printf( "@Ingrese %s > " , complete_str_message );
    int out_scan = scanf( "%d" , &input );
    // limpieza_stdin();
    if ( out_scan == 1 ) { break; } // entrada correcta
    // Mensaje de error
    limpieza_stdin();
    print_input_exception("El valor de entrada es invalido");
  }

  return input;
}

double get_input_double ( char * complete_str_message ) {

  assert( complete_str_message != NULL || strlen( complete_str_message ) > 0);
  double input;
  while ( 1 ) {
    // input
    printf( "@Ingrese %s > " , complete_str_message );
    int out_scan = scanf( "%lf" , &input );
    limpieza_stdin();
    if ( out_scan == 1 ) { break; } // entrada correcta
    // Mensaje de error
    print_input_exception("El valor de entrada es invalido");
  }

  return input;
}

bool get_yes_or_not( char *complete_str_message ) {
  
  assert( complete_str_message != NULL || strlen( complete_str_message ) > 0 );

  int input;
  char mss[100] = "(1 para si y 0 para no). ¿Desea ";
  strcat( mss , complete_str_message );

  while ( 1 ) {
    input = get_input_int( mss );
    if ( input >= 0 && input <= 1 ) { break; }
    print_input_exception("El numero debe ser 1 o 0!!");
  }

  return input;
}
