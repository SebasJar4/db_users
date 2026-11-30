#define _POSIX_C_SOURCE 200809L

#include "save_info.h"
#include "recover_info.h"

#include "input_string.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DB_ROOT "db"
#define DB_ADMIN_DIRECTORY DB_ROOT "/0"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_administrator_magic[8] = {'D', 'G', 'A', 'A', 'D', 'M', '1', '\0'};

/* Crea un directorio con permisos privados o valida uno ya existente. */
static bool db_administrator_ensure_directory(const char *path)
{
  struct stat info;

  if (mkdir(path, 0700) == 0)
    return true;
  if (errno != EEXIST)
    return false;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Construye los nombres de archivo sin aceptar codigos fuera del formato. */
static bool db_administrator_paths(const char *code, char *file, size_t file_size,
                                   char *temporary, size_t temporary_size)
{
  if (code == NULL || strnlen(code, MAX_CODE_LENGTH + 1) > MAX_CODE_LENGTH ||
      !validate_data(CODE_REGEX_EXTEND, code))
    return false;

  int file_length = snprintf(file, file_size, "%s/%s.bin", DB_ADMIN_DIRECTORY, code);
  int temporary_length = snprintf(temporary, temporary_size, "%s/%s.bin.tmp",
                                  DB_ADMIN_DIRECTORY, code);
  return file_length >= 0 && (size_t)file_length < file_size &&
         temporary_length >= 0 && (size_t)temporary_length < temporary_size;
}

/* Comprueba codigo, nombre y apellido antes de persistir o devolver el registro. */
static bool db_administrator_is_valid(const Administrator *administrator,
                                      const char *code)
{
  if (administrator == NULL || code == NULL ||
      memchr(administrator->code, '\0', sizeof(administrator->code)) == NULL ||
      memchr(administrator->name, '\0', sizeof(administrator->name)) == NULL ||
      memchr(administrator->last_name, '\0', sizeof(administrator->last_name)) == NULL ||
      strcmp(administrator->code, code) != 0)
    return false;

  size_t name_length = strlen(administrator->name);
  size_t last_name_length = strlen(administrator->last_name);
  return validate_data(CODE_REGEX_EXTEND, administrator->code) &&
         name_length >= MIN_NAME_LENGTH && name_length <= MAX_NAME_LENGTH &&
         validate_data(NAME_REGEX_EXTEND, administrator->name) &&
         last_name_length >= MIN_LAST_NAME_LENGTH &&
         last_name_length <= MAX_LAST_NAME_LENGTH &&
         validate_data(LAST_NAME_REGEX_EXTEND, administrator->last_name);
}

/* Escribe campos fijos sin incluir el padding de Administrator. */
static bool db_write_administrator(FILE *file, const Administrator *administrator)
{
  char code[MAX_CODE_LENGTH + 1] = {0};
  char name[MAX_NAME_LENGTH + 1] = {0};
  char last_name[MAX_LAST_NAME_LENGTH + 1] = {0};

  memcpy(code, administrator->code, strlen(administrator->code) + 1);
  memcpy(name, administrator->name, strlen(administrator->name) + 1);
  memcpy(last_name, administrator->last_name, strlen(administrator->last_name) + 1);
  return fwrite(code, sizeof(code), 1, file) == 1 &&
         fwrite(name, sizeof(name), 1, file) == 1 &&
         fwrite(last_name, sizeof(last_name), 1, file) == 1;
}

bool db_save_administrator(const Administrator *administrator)
{
  char file_path[sizeof(DB_ADMIN_DIRECTORY) + MAX_CODE_LENGTH + sizeof(".bin") + 1];
  char temporary_path[sizeof(DB_ADMIN_DIRECTORY) + MAX_CODE_LENGTH + sizeof(".bin.tmp") + 1];

  if (administrator == NULL ||
      !db_administrator_is_valid(administrator, administrator->code) ||
      !db_administrator_paths(administrator->code, file_path, sizeof(file_path),
                              temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede guardar un perfil de administrador invalido.\n");
    return false;
  }
  if (!db_administrator_ensure_directory(DB_ROOT) ||
      !db_administrator_ensure_directory(DB_ADMIN_DIRECTORY)) {
    fprintf(stderr, "No se pudo crear el directorio de administradores: %s\n",
            strerror(errno));
    return false;
  }

  FILE *file = fopen(temporary_path, "wb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir '%s': %s\n", temporary_path, strerror(errno));
    return false;
  }

  uint32_t version = DB_FORMAT_VERSION;
  bool ok = chmod(temporary_path, 0600) == 0 &&
            fwrite(db_administrator_magic, sizeof(db_administrator_magic), 1, file) == 1 &&
            fwrite(&version, sizeof(version), 1, file) == 1 &&
            db_write_administrator(file, administrator);
  if (ok && fflush(file) != 0)
    ok = false;
  if (ok && fsync(fileno(file)) != 0)
    ok = false;
  if (fclose(file) != 0)
    ok = false;
  if (!ok) {
    fprintf(stderr, "Error al escribir el perfil de administrador '%s'.\n", temporary_path);
    unlink(temporary_path);
    return false;
  }
  if (rename(temporary_path, file_path) != 0) {
    fprintf(stderr, "No se pudo reemplazar '%s': %s\n", file_path, strerror(errno));
    unlink(temporary_path);
    return false;
  }
  return true;
}

bool db_recover_administrator(const char *code, Administrator *administrator)
{
  char file_path[sizeof(DB_ADMIN_DIRECTORY) + MAX_CODE_LENGTH + sizeof(".bin") + 1];
  char temporary_path[sizeof(DB_ADMIN_DIRECTORY) + MAX_CODE_LENGTH + sizeof(".bin.tmp") + 1];

  if (administrator == NULL ||
      !db_administrator_paths(code, file_path, sizeof(file_path),
                              temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede recuperar un administrador con codigo invalido.\n");
    return false;
  }

  FILE *file = fopen(file_path, "rb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir el perfil '%s': %s\n", file_path, strerror(errno));
    return false;
  }

  unsigned char magic[sizeof(db_administrator_magic)];
  uint32_t version;
  Administrator recovered = {0};
  bool ok = fread(magic, sizeof(magic), 1, file) == 1 &&
            fread(&version, sizeof(version), 1, file) == 1 &&
            fread(recovered.code, sizeof(recovered.code), 1, file) == 1 &&
            fread(recovered.name, sizeof(recovered.name), 1, file) == 1 &&
            fread(recovered.last_name, sizeof(recovered.last_name), 1, file) == 1;
  int trailing = ok ? fgetc(file) : EOF;
  if (ok && (memcmp(magic, db_administrator_magic, sizeof(magic)) != 0 ||
             version != DB_FORMAT_VERSION || trailing != EOF || ferror(file)))
    ok = false;
  if (fclose(file) != 0)
    ok = false;

  if (!ok || !db_administrator_is_valid(&recovered, code)) {
    fprintf(stderr, "El perfil '%s' tiene un formato o contenido invalido.\n", file_path);
    return false;
  }

  *administrator = recovered;
  return true;
}
