#ifndef GET_STDIN_STUDENT_h
#define GET_STDIN_STUDENT_h

#include"structs.h"

/* Piden un texto validado y devuelven memoria que debe liberar quien llama. */
char * get_stdin_name ();
char * get_stdin_last_name ();
char * get_stdin_carrer ();

/* Pide un semestre dentro de los limites definidos y lo devuelve como size_t. */
size_t get_stdin_semester ();

#endif