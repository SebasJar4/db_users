#ifndef GET_USTDIN_USER_h
#define GET_USTDIN_USER_h

#include "structs.h"

/* Pide el codigo con un contexto explicativo; quien llama libera el resultado. */
char * get_stdin_code_for ( char * description );

/* Pide un codigo numerico validado; quien llama debe liberar el resultado. */
char * get_stdin_code ();

/* Pide una contraseña con los requisitos definidos; quien llama libera el resultado. */
char * get_stdin_password ();

/* Pide un rol dentro del rango ADMINISTRATOR..STUDENT. */
Rol get_stdin_rol ();

#endif