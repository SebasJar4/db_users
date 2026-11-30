#ifndef INPUT_STRING_lib
#define INPUT_STRING_lib

#include<stdbool.h>
#include<stdlib.h>
/**
 * Esta funcion recive un array tipo char * str y el tamaño del array que se llenara, se ingresaran datos hasta que se llene...
 */

bool fill_array_of_stin ( char * arr , const size_t size_arr ); /* Esta funcion rellena el array segun el tamaño del stdin, usa en el fondo get_str_stdin y su retorno es true para todo salio bien y false para hubo un error */ 


char * get_str_stdin (); // Esta funcion toma el input del stdin hasta el primer '\n' que encuentre, devuelve un char* generado en la funcion, tiene que hacerle free

bool validate_data ( const char * extended_exp , const char * str ); /* Se le pasa el puntero de la expresion extendida del standar poxi y se le pasa el string a validar*/

char * get_x_string ( char * name_of_get , size_t min_characters , size_t max_characters , bool need_regex, char * regex_validate_string  ); /* Esta funcion devolvera un char * array de longitud max_characters + 1... Esto se debe a que el por lo general los strings tienen al final un caracter de endline '\0' y se lo agregaremos en la funcion para que el strlen que ust pase como usuario sean los caracteres que desea usar....

Parametros:

El name_of_get es el nombre de lo que va a pedir y se imprimira en pantalla "Ingrese <name_of_get> > ", el min_characters junto con el max_characters sera el filtro para decir si la cadena de txt es valida, el need_regex me dira si quiere o no validar con regex y de eso depende si salta una advertencia de que el regex_validate_string esta vacio, si dice que no la necesita lo puede dejar vacio. El regex_validate_string sirve para validar si pone true en need_regex por expresion regular extendida con POXI estandar... */ 

#endif