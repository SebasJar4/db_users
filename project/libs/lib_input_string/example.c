#include<stdio.h>
#include<stdlib.h>
#include"input_string.h"

int main ( ) {
  const char * mss = get_x_string( "name" , 3 , 4 , false , NULL );

  printf( "%s" , mss );

  return EXIT_SUCCESS;
}