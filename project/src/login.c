#include "login.h"

#include "get_stdin_user.h"
#include "user.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOGIN_MAX_ATTEMPTS 3

User *auth_login_user(void)
{
  for (size_t attempt = 1; attempt <= LOGIN_MAX_ATTEMPTS; attempt++) {
    char *code = get_stdin_code();
    char *password = get_stdin_password();
    User *user = user_find_by_code(code);
    bool authenticated = user != NULL && strcmp(user->password, password) == 0;

    free(code);
    free(password);

    if (authenticated) {
      printf("Sesion iniciada correctamente.\n");
      return user;
    }

    fprintf(stderr, "Credenciales incorrectas (intento %zu de %d).\n",
            attempt, LOGIN_MAX_ATTEMPTS);
  }

  fprintf(stderr, "Se alcanzo el maximo de intentos de inicio de sesion.\n");
  return NULL;
}
