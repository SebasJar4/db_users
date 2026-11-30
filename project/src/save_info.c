#define _POSIX_C_SOURCE 200809L

#include "save_info.h"

#include "structs.h"
#include "user.h"
#include "hash.h"
#include "input_string.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DB_DIRECTORY "db"
#define DB_USERS_FILE DB_DIRECTORY "/users.bin"
#define DB_USERS_TEMP DB_DIRECTORY "/users.bin.tmp"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_magic[8] = {'D', 'G', 'A', 'U', 'S', 'R', '1', '\0'};

/* Crea un directorio con permisos privados o confirma que ya exista como directorio. */
static bool db_ensure_directory(const char *path)
{
  struct stat info;

  if (mkdir(path, 0700) == 0)
    return true;
  if (errno != EEXIST)
    return false;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Prepara el directorio de datos y las subcarpetas asociadas a roles. */
static bool db_ensure_layout(void)
{
  static const char *role_directories[] = {"db/0", "db/1", "db/2"};

  if (!db_ensure_directory(DB_DIRECTORY))
    return false;
  for (size_t i = 0; i < sizeof(role_directories) / sizeof(role_directories[0]); i++) {
    if (!db_ensure_directory(role_directories[i]))
      return false;
  }
  return true;
}

/* Verifica que los campos de user coincidan con key y sean seguros para serializar. */
static bool db_user_is_serializable(const User *user, const char *key)
{
  if (user == NULL || key == NULL ||
      memchr(user->code, '\0', sizeof(user->code)) == NULL ||
      memchr(user->password, '\0', sizeof(user->password)) == NULL ||
      strcmp(user->code, key) != 0 ||
      user->rol < ROL_MIN || user->rol > ROL_MAX)
    return false;

  size_t password_length = strlen(user->password);
  return validate_data(CODE_REGEX_EXTEND, user->code) &&
         password_length >= MIN_PASSWORD_LENGTH &&
         password_length <= MAX_PASSWORD_LENGTH &&
         validate_data(PASSWORD_REGEX_EXTEND_alpha, user->password) &&
         validate_data(PASSWORD_REGEX_EXTEND_digit, user->password) &&
         validate_data(PASSWORD_REGEX_EXTEND_special_character, user->password);
}

/* Escribe un registro de ancho fijo sin serializar punteros de la estructura. */
static bool db_write_user(FILE *file, const User *user)
{
  char code[MAX_CODE_LENGTH + 1] = {0};
  char password[MAX_PASSWORD_LENGTH + 1] = {0};
  uint32_t role = (uint32_t)user->rol;

  memcpy(code, user->code, strlen(user->code) + 1);
  memcpy(password, user->password, strlen(user->password) + 1);

  return fwrite(code, sizeof(code), 1, file) == 1 &&
         fwrite(password, sizeof(password), 1, file) == 1 &&
         fwrite(&role, sizeof(role), 1, file) == 1;
}

bool db_save_users(void)
{
  if (users_list == NULL) {
    fprintf(stderr, "No se puede guardar: la tabla de usuarios no esta inicializada.\n");
    return false;
  }
  if (!db_ensure_layout()) {
    fprintf(stderr, "No se pudo crear o acceder a la estructura de directorios '%s': %s\n",
            DB_DIRECTORY, strerror(errno));
    return false;
  }

  size_t count = hash_size(users_list);
  char **keys = hash_get_keys(users_list);
  if (keys == NULL) {
    fprintf(stderr, "No se pudieron obtener las claves de usuarios para guardar.\n");
    return false;
  }

  FILE *file = fopen(DB_USERS_TEMP, "wb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir '%s' para escritura: %s\n",
            DB_USERS_TEMP, strerror(errno));
    for (size_t i = 0; i < count; i++)
      free(keys[i]);
    free(keys);
    return false;
  }

  bool ok = chmod(DB_USERS_TEMP, 0600) == 0;
  uint32_t version = DB_FORMAT_VERSION;
  uint64_t record_count = (uint64_t)count;

  if (ok)
    ok = fwrite(db_magic, sizeof(db_magic), 1, file) == 1 &&
         fwrite(&version, sizeof(version), 1, file) == 1 &&
         fwrite(&record_count, sizeof(record_count), 1, file) == 1;

  for (size_t i = 0; ok && i < count; i++) {
    User *user = hash_get(users_list, keys[i]);
    if (!db_user_is_serializable(user, keys[i]) || !db_write_user(file, user)) {
      fprintf(stderr, "No se pudo serializar el usuario asociado a la clave '%s'.\n", keys[i]);
      ok = false;
    }
  }

  for (size_t i = 0; i < count; i++)
    free(keys[i]);
  free(keys);

  if (ok && fflush(file) != 0)
    ok = false;
  if (ok && fsync(fileno(file)) != 0)
    ok = false;
  if (fclose(file) != 0)
    ok = false;

  if (!ok) {
    fprintf(stderr, "Error al escribir el archivo de usuarios '%s'.\n", DB_USERS_TEMP);
    unlink(DB_USERS_TEMP);
    return false;
  }
  if (rename(DB_USERS_TEMP, DB_USERS_FILE) != 0) {
    fprintf(stderr, "No se pudo reemplazar '%s': %s\n", DB_USERS_FILE, strerror(errno));
    unlink(DB_USERS_TEMP);
    return false;
  }

  return true;
}
