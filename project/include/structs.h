#ifndef BASIC_STRUCts__
#define BASIC_STRUCts__

#include<stdlib.h>
#include "hash.h"

typedef enum Rol {
  ADMINISTRATOR = 0,
  PROFESSOR, // por defecto es 1
  STUDENT // por defecto es 2
} Rol;

#define ROL_MIN 0
#define ROL_MAX 2


#define MAX_CODE_LENGTH 10
#define MIN_CODE_LENGTH 1
#define CODE_REGEX_EXTEND "^[[:digit:]]{1,10}$"

#define MAX_PASSWORD_LENGTH 20
#define MIN_PASSWORD_LENGTH 4

#define PASSWORD_REGEX_EXTEND_alpha "[[:alpha:]]"
#define PASSWORD_REGEX_EXTEND_digit "[[:digit:]]"
#define PASSWORD_REGEX_EXTEND_special_character "[-!@#$%&_.]"

#define MIN_NAME_LENGTH 3
#define MAX_NAME_LENGTH 30
#define NAME_REGEX_EXTEND "^[[:alpha:]]+( [[:alpha:]]+)*$"

#define MAX_LAST_NAME_LENGTH 20
#define MIN_LAST_NAME_LENGTH 3
#define LAST_NAME_REGEX_EXTEND "^[[:alpha:]]+( [[:alpha:]]+)*$"

#define MAX_CARRER_LENGTH 20
#define MIN_CARRER_LENGTH 3
#define CARRER_REGEX_EXTEND "^[[:alpha:]]+( [[:alpha:]]+)*$"

#define MIN_SEMESTER 1
#define MAX_SEMESTER 30

#define MIN_GRADE 0
#define MAX_GRADE 5


typedef struct User {
  char code[ MAX_CODE_LENGTH + 1 ];
  char password[ MAX_PASSWORD_LENGTH + 1 ];
  Rol rol;
} User;

typedef struct Student {
  char code[ MAX_CODE_LENGTH + 1 ];
  char name[ MAX_NAME_LENGTH + 1 ];
  char last_name [ MAX_LAST_NAME_LENGTH + 1 ];
  char carrer[ MAX_CARRER_LENGTH + 1 ];
  size_t semester;
} Student;

typedef struct Professor {
  char code[ MAX_CODE_LENGTH + 1 ];
  char name[ MAX_NAME_LENGTH + 1 ];
  char last_name [ MAX_LAST_NAME_LENGTH + 1 ];
} Professor;

typedef struct Administrator {
  char code[ MAX_CODE_LENGTH + 1 ];
  char name[ MAX_NAME_LENGTH + 1 ];
  char last_name [ MAX_LAST_NAME_LENGTH + 1 ];
} Administrator;

typedef struct Materia {
  char code[ MAX_CODE_LENGTH + 1 ];
  char name[ MAX_NAME_LENGTH + 1 ];
  float grade;
} Materia;

/* Contexto autenticado: user se presta de la tabla global y profile conserva
 * el nombre visible. role_data.materias contiene Materia* para estudiantes;
 * role_data.students contiene Student* para profesores.
 */
typedef struct Session {
  User *user;
  union {
    Administrator administrator;
    Professor professor;
    Student student;
  } profile;
  union {
    t_hash *materias;
    t_hash *students;
  } role_data;
} Session;

#endif