#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>


void limpieza_stdin( void ) {
  int c;
  int count = 0;
  while( ( c = getchar() ) != '\n' && c != EOF && count++ <= 1000 );
}

void press_enter_to_continue( void ) {
  printf("\n>> Presiona enter para continuar <<");
  while( getchar() != '\n' ); 
  printf("\n");
} 

void print_input_exception(const char *format, ...) {
    assert(format != NULL && strlen(format) > 0);

    va_list args;
    va_start(args, format);

    printf("\n!!Error: ");
    vprintf(format, args);

    va_end(args);
    press_enter_to_continue();
}
