#ifndef BASIC_STRUCts__
#define BASIC_STRUCts__

#include<stdlib.h>

typedef enum {
  Administrator = 0,
  Professor = 1,
  Studient = 2
} Rol;

#define SIZE_CODE 10
#define SIZE_PASSWORD 20
#define SIZE_NAME 20
#define SIZE_LAST_NAME 20
#define SIZE_CARRER 20

#define MIN_SEMESTER 0
#define MAX_SEMESTER 30

#define MIN_GRADE 0
#define MAX_GRADE 5

#define MIN_NAME_LENGTH 3
#define MAX_NAME_LENGTH 30

typedef struct User {
  char code[ SIZE_CODE + 1 ];
  char password[ SIZE_PASSWORD + 1 ];
  Rol rol;
} User;

typedef struct Student {
  char code[ SIZE_CODE + 1 ];
  char name[ SIZE_NAME + 1 ];
  char last_name [ SIZE_LAST_NAME + 1 ];
  char carrer[ SIZE_CARRER + 1 ];
  size_t semester;
} Student;

typedef struct Professor {
  char code[ SIZE_CODE + 1 ];
  char name[ SIZE_NAME + 1 ];
  char last_name [ SIZE_LAST_NAME + 1 ];
} Professor;

typedef struct Administrator {
  char code[ SIZE_CODE + 1 ];
  char name[ SIZE_NAME + 1 ];
  char last_name [ SIZE_LAST_NAME + 1 ];
} Administrator;

#endif