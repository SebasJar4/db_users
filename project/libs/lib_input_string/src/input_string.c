#include<stdio.h>
#include<stdbool.h>
#include<assert.h>
#include<stdlib.h>
#include<string.h>
#include<regex.h>

#include"input_string.h"
#include"general_input_functions.h"

bool valid_characters_for_ignorin_initial_spaces ( int c ) {
  char invalid_char[] = { ' ' , '\t' , '\0' };
  for ( size_t i = 0 ; i < (sizeof( invalid_char ) / sizeof( invalid_char[0] )) ; i ++ ) 
    if ( c == invalid_char[ i ] ) return false;  
  return true;
}

char * get_str_stdin () {
  // creamos un array que crecera dinamicamente
  size_t capacity = 30;
  char *str = malloc( capacity * sizeof( char ) ); // recervamos memoria en el heap
  
  if ( str == NULL ) { // si no se pudo error...
    print_input_exception("!Error: el programa no logro recervar el malloc... ");
    exit( EXIT_FAILURE );
  }


  // Leer caracteres uno a uno hasta encontrar '\n' o EOF
  size_t index = 0;
  while (true) {
    int current = getc(stdin); // Usamos int para detectar EOF correctamente

    if ( current == EOF || current == '\n') {
      break; // Salimos al presionar Enter o si ocurre un fin de archivo
    }

    if ( (index + 1) >= capacity ) { // si excede la capadidad incrementamos mas el array

      capacity *= 1.5;
   
      char *tmp = realloc( str , capacity * sizeof( char ) ); // pedimos el incremento
      if ( tmp == NULL ) { // si no error
        print_input_exception( "!!Error, el programa no pudo incrementar el tama;o del array" );
        free( str );
        exit( EXIT_FAILURE );
      }
      // si si, lo guardamos en el str (la variable temporal muere aca)...
      str = tmp;
    }
    
    // le metemos el valor a el array...
    str[index] = (char)current;
    index++; // incrementamos el index que guardara el array
  }

  // le ponemos el delimitador
  str[ index ] = '\0';
  return str; // retornamos el puntero ( no desaparecera ya que esta en el heap y no en el stack)
}


bool fill_array_of_stin ( char * arr , const size_t size_arr ) {

  assert( ( arr != NULL ) && ( size_arr > 0 ) );

  char *tmp = get_str_stdin();

  size_t index = 0;
  for ( size_t i = 0 ; i < strlen( tmp ) ; i ++ ) {
    arr[ index++ ] = tmp[ i ];
    if ( index >= size_arr ) break;
  }

  arr[ index ] = '\0';

  return true;
}

bool validate_data ( char * exp , char * str ) {
  // Validate input_strings
  assert( exp != NULL && "Puntero de la expresion regular invalido" );
  assert( str != NULL && "Puntero del string a validad invalido" );
  
  // Creamos regex obj
  regex_t regex;
  int res = regcomp( &regex, exp , REG_EXTENDED ); // Creamos compilador regex

  // Revisamos si se compilo bien el compilador regex 
  if ( res != 0 ) {
    print_input_exception( "Error al compilar la regex error respose: '%d'.\n" , res );
    exit( 1 );
  }
  // revisamos si regex cumple la condicion de exp...
  bool rta = ( regexec( &regex , str , 0 , NULL , 0 ) == 0 );
  regfree( &regex ); // liberamos el regex ya que hace un malloc interno...

  return rta;
}

char * get_x_string ( char * name_of_get , size_t min_characters , size_t max_characters , bool need_regex, char * regex_validate_string  ) {
  // Validacion de parametros de entrada (esta es pa vos programador)
  assert( name_of_get != NULL && "parametro invalido" );
  assert( min_characters <= max_characters && "parametro invalido, los min_characters obligarios no pueden ser mas grandes a los max_characters");
  assert( ( !need_regex || (regex_validate_string != NULL) ) && "parametro invalido" );
  /* el assert salta cuando le doy un 0
  ** a = regex nulo |  b = lo necesito   a&&b
  **        1       |         1           0   // necesito que salte el assert     
  **        1       |         0           1   // No necesito que salte         
  **        0       |         1           1   // No necesito que salte
  **        0       |         0           1   // No necesito que salte
  */

  char * tmp;
  size_t size;

  // infinitamente pedira al usuario hasta obtener un str valido segun los parametros de entrada
  while ( true ) {
    printf( "Ingrese el %s > " , name_of_get );
    tmp = get_str_stdin();

    // validar nombre
    if ( tmp == NULL ) {
      print_input_exception( "!!Error, la entrada es invalida" );
      free( tmp );
      continue;
    }

      // validamos logitud de la cadena
    size = strlen( tmp );
    if ( size < min_characters || size > max_characters ) {
      print_input_exception( "!!Error, el '%s' tiene que tener minimo %zu y maximo %zu caracteres, tiene %zu" , name_of_get , min_characters , max_characters, size );
      free( tmp );
      continue;
    } 
    
    // validamos por regex 
      // (primero se valida si necesitamos lo regex, si no, no seguira con la cadena de ands, por ende, si es null el regex_validate_string, nunca entrara a la funcion)
    if ( need_regex && !validate_data( regex_validate_string , tmp ) ) {
      print_input_exception( "!!Error, el %s es invalido... debe pasar esta expresion regular %s" , name_of_get , regex_validate_string );
      free ( tmp );
      continue;
    }
    
    // si todo salio bien segun los parametros, entonces salimos del while
    break;
  }

  // creamos una variable que si vamos a pasarle al usuario con los max_characters que el puso al inicio... 
  char * name = malloc( (max_characters + 1) * sizeof(char) );

  if ( !name ) {
    print_input_exception( "!!Error: Error de memoria, no se logro asignar" );
    free( tmp );
    exit( EXIT_FAILURE );
  }

  bool end = false;
  for ( size_t i = 0 ; i < max_characters ; i ++ ) {
    
    end = tmp[ i ] == '\0'; // validamos si ya se acabo la cadena tmp

    if ( end ) name[ i ] = '\0'; // si se acabo rellenamos el resto de i con \0
    else name[ i ] = tmp[ i ]; // de lo contrario seguimos rellenando con los caracteres de tmp
  }

  name[ max_characters + 1 ] = '\0';

  free ( tmp );

  return name;
}