#include "recover_info.h"

#include "structs.h"
#include "user.h"
#include "hash.h"
#include "input_string.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DB_USERS_FILE "db/users.bin"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_magic[8] = {'D', 'G', 'A', 'U', 'S', 'R', '1', '\0'};

/* Valida los campos de un usuario recuperado antes de insertarlo en la tabla. */
static bool db_user_is_valid(const User *user)
{
  if (memchr(user->code, '\0', sizeof(user->code)) == NULL ||
      memchr(user->password, '\0', sizeof(user->password)) == NULL ||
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

/* Libera los registros temporales leidos, incluidos los que no llegaron a validarse. */
static void db_release_records(User **records, size_t count)
{
  if (records == NULL)
    return;

  for (size_t i = 0; i < count; i++)
    free(records[i]);
  free(records);
}

bool db_recover_users(void)
{
  users_init();
  if (users_list == NULL) {
    fprintf(stderr, "No se pudo inicializar la tabla de usuarios.\n");
    return false;
  }
  if (hash_size(users_list) != 0) {
    fprintf(stderr, "La recuperacion requiere una tabla de usuarios vacia.\n");
    return false;
  }

  FILE *file = fopen(DB_USERS_FILE, "rb");
  if (file == NULL) {
    if (errno == ENOENT)
      return true;
    fprintf(stderr, "No se pudo abrir '%s': %s\n", DB_USERS_FILE, strerror(errno));
    return false;
  }

  unsigned char magic[sizeof(db_magic)];
  uint32_t version;
  uint64_t record_count;
  bool ok = fread(magic, sizeof(magic), 1, file) == 1 &&
            fread(&version, sizeof(version), 1, file) == 1 &&
            fread(&record_count, sizeof(record_count), 1, file) == 1;

  const uint64_t header_size = sizeof(magic) + sizeof(version) + sizeof(record_count);
  const uint64_t record_size = sizeof(((User *)0)->code) +
                               sizeof(((User *)0)->password) + sizeof(uint32_t);
  long file_size = -1;

  if (ok && (memcmp(magic, db_magic, sizeof(magic)) != 0 ||
             version != DB_FORMAT_VERSION ||
             fseek(file, 0, SEEK_END) != 0 ||
             (file_size = ftell(file)) < 0 ||
             (uint64_t)file_size < header_size ||
             record_count > (UINT64_MAX - header_size) / record_size ||
             header_size + record_count * record_size != (uint64_t)file_size))
    ok = false;

  if (!ok || fseek(file, (long)header_size, SEEK_SET) != 0 ||
      record_count > SIZE_MAX / sizeof(User *)) {
    fprintf(stderr, "El archivo '%s' tiene una cabecera o tamano invalido.\n", DB_USERS_FILE);
    fclose(file);
    return false;
  }

  size_t count = (size_t)record_count;
  User **records = count == 0 ? NULL : calloc(count, sizeof(*records));
  if (count > 0 && records == NULL) {
    fprintf(stderr, "No hay memoria para recuperar los usuarios.\n");
    fclose(file);
    return false;
  }

  for (size_t i = 0; ok && i < count; i++) {
    records[i] = calloc(1, sizeof(*records[i]));
    uint32_t role;
    if (records[i] == NULL ||
        fread(records[i]->code, sizeof(records[i]->code), 1, file) != 1 ||
        fread(records[i]->password, sizeof(records[i]->password), 1, file) != 1 ||
        fread(&role, sizeof(role), 1, file) != 1 ||
        role > ROL_MAX) {
      ok = false;
      break;
    }
    records[i]->rol = (Rol)role;
    if (!db_user_is_valid(records[i]))
      ok = false;
  }

  if (fclose(file) != 0)
    ok = false;
  if (!ok) {
    fprintf(stderr, "El archivo '%s' contiene registros invalidos o incompletos.\n",
            DB_USERS_FILE);
    db_release_records(records, count);
    return false;
  }

  for (size_t i = 0; i < count; i++) {
    if (hash_get(users_list, records[i]->code) != NULL ||
        hash_insert(users_list, records[i]->code, records[i]) != 0) {
      fprintf(stderr, "No se pudo insertar el usuario recuperado '%s'.\n", records[i]->code);
      for (size_t j = 0; j < count; j++) {
        if (records[j] != NULL &&
            hash_get(users_list, records[j]->code) == records[j])
          hash_remove(users_list, records[j]->code);
      }
      db_release_records(records, count);
      return false;
    }
  }

  free(records);
  return true;
}
