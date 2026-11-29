#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#include "structs.h"
#include "get_stdin_student.h"
#include "input_string.h"
#include "basic_inputs.h"
#include "general_input_functions.h"


/* Gets */


char * get_stdin_name(void) {
  assert(MIN_NAME_LENGTH > 0 && MIN_NAME_LENGTH <= MAX_NAME_LENGTH && "Limites de nombre invalidos");
  assert(NAME_REGEX_EXTEND != NULL && "Regex de nombre nula");
  return get_x_string("el nombre", MIN_NAME_LENGTH, MAX_NAME_LENGTH, true, NAME_REGEX_EXTEND);
}

char * get_stdin_last_name(void) {
  assert(MIN_LAST_NAME_LENGTH > 0 && MIN_LAST_NAME_LENGTH <= MAX_LAST_NAME_LENGTH && "Limites de apellido invalidos");
  assert(LAST_NAME_REGEX_EXTEND != NULL && "Regex de apellido nula");
  return get_x_string("el apellido", MIN_LAST_NAME_LENGTH, MAX_LAST_NAME_LENGTH, true, LAST_NAME_REGEX_EXTEND);
}

char * get_stdin_carrer(void) {
  assert(MIN_CARRER_LENGTH > 0 && MIN_CARRER_LENGTH <= MAX_CARRER_LENGTH && "Limites de carrera invalidos");
  assert(CARRER_REGEX_EXTEND != NULL && "Regex de carrera nula");
  return get_x_string("la carrera", MIN_CARRER_LENGTH, MAX_CARRER_LENGTH, true, CARRER_REGEX_EXTEND);
}

size_t get_stdin_semester(void) {
  assert(MIN_SEMESTER >= 1 && MIN_SEMESTER <= MAX_SEMESTER && "Limites de semestre invalidos");
  int semester = 0;

  while (true) {
    semester = get_input_int("el semestre");

    if (semester >= (int)MIN_SEMESTER && semester <= (int)MAX_SEMESTER) {
      break;
    }

    limpieza_stdin();
    print_input_exception(
      "El semestre tiene que estar entre %zu y %zu, el semestre ingresado fue de %d",
      (size_t)MIN_SEMESTER,
      (size_t)MAX_SEMESTER,
      semester
    );
  }

  return (size_t)semester;
}
