#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>

#include"general_input_functions.h"

// void print_input_exception( char * error ) {
//   assert(error != NULL && strlen(error) > 0);
//   printf("\n!!Error: %s" , error );
//   limpieza_stdin();
//   press_enter_to_continue();
// }

void limpieza_stdin( void ) {
  int c;
  int count = 0;
  while( ( c = getchar() ) != '\n' && c != EOF && count++ <= 1000 );
}

void press_enter_to_continue( void ) {
  int character;
  printf("\n>> Presiona Enter para continuar <<");
  fflush(stdout);
  while ((character = getchar()) != '\n' && character != EOF) {
  }
  printf("\n");
} 

void print_input_exception(const char *format, ...) {
    assert(format != NULL && strlen(format) > 0);

    va_list args;
    va_start(args, format);

    printf("\n!! Excepcion: ");
    vprintf(format, args);

    va_end(args);
    press_enter_to_continue();
}
