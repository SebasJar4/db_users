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
#define DB_PROFESSOR_DIRECTORY DB_ROOT "/1"
#define DB_PROFESSOR_FILE "user.bin"
#define DB_PROFESSOR_TEMP "user.bin.tmp"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_professor_magic[8] = {'D', 'G', 'A', 'P', 'R', 'F', '1', '\0'};

/* Crea un directorio con permisos privados o valida uno ya existente. */
static bool db_professor_ensure_directory(const char *path)
{
  struct stat info;

  if (mkdir(path, 0700) == 0)
    return true;
  if (errno != EEXIST)
    return false;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Construye rutas de perfil usando solamente un codigo valido. */
static bool db_professor_profile_paths(const char *code, char *directory,
                                       size_t directory_size, char *file,
                                       size_t file_size, char *temporary,
                                       size_t temporary_size)
{
  if (code == NULL || strnlen(code, MAX_CODE_LENGTH + 1) > MAX_CODE_LENGTH ||
      !validate_data(CODE_REGEX_EXTEND, code))
    return false;

  int directory_length = snprintf(directory, directory_size, "%s/%s",
                                  DB_PROFESSOR_DIRECTORY, code);
  int file_length = snprintf(file, file_size, "%s/%s", directory, DB_PROFESSOR_FILE);
  int temporary_length = snprintf(temporary, temporary_size, "%s/%s",
                                  directory, DB_PROFESSOR_TEMP);
  return directory_length >= 0 && (size_t)directory_length < directory_size &&
         file_length >= 0 && (size_t)file_length < file_size &&
         temporary_length >= 0 && (size_t)temporary_length < temporary_size;
}

/* Valida codigo, nombre y apellido antes de persistir o devolver el registro. */
static bool db_professor_profile_is_valid(const Professor *professor, const char *code)
{
  if (professor == NULL || code == NULL ||
      memchr(professor->code, '\0', sizeof(professor->code)) == NULL ||
      memchr(professor->name, '\0', sizeof(professor->name)) == NULL ||
      memchr(professor->last_name, '\0', sizeof(professor->last_name)) == NULL ||
      strcmp(professor->code, code) != 0)
    return false;

  size_t name_length = strlen(professor->name);
  size_t last_name_length = strlen(professor->last_name);
  return validate_data(CODE_REGEX_EXTEND, professor->code) &&
         name_length >= MIN_NAME_LENGTH && name_length <= MAX_NAME_LENGTH &&
         validate_data(NAME_REGEX_EXTEND, professor->name) &&
         last_name_length >= MIN_LAST_NAME_LENGTH &&
         last_name_length <= MAX_LAST_NAME_LENGTH &&
         validate_data(LAST_NAME_REGEX_EXTEND, professor->last_name);
}

/* Escribe campos de tamaño fijo sin incluir padding de la estructura. */
static bool db_write_professor_profile(FILE *file, const Professor *professor)
{
  char code[MAX_CODE_LENGTH + 1] = {0};
  char name[MAX_NAME_LENGTH + 1] = {0};
  char last_name[MAX_LAST_NAME_LENGTH + 1] = {0};

  memcpy(code, professor->code, strlen(professor->code) + 1);
  memcpy(name, professor->name, strlen(professor->name) + 1);
  memcpy(last_name, professor->last_name, strlen(professor->last_name) + 1);
  return fwrite(code, sizeof(code), 1, file) == 1 &&
         fwrite(name, sizeof(name), 1, file) == 1 &&
         fwrite(last_name, sizeof(last_name), 1, file) == 1;
}

bool db_save_professor(const Professor *professor)
{
  char directory[sizeof(DB_PROFESSOR_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_PROFESSOR_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_PROFESSOR_TEMP)];

  if (professor == NULL ||
      !db_professor_profile_is_valid(professor, professor->code) ||
      !db_professor_profile_paths(professor->code, directory, sizeof(directory),
                                  file_path, sizeof(file_path),
                                  temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede guardar un perfil de profesor invalido.\n");
    return false;
  }
  if (!db_professor_ensure_directory(DB_ROOT) ||
      !db_professor_ensure_directory(DB_PROFESSOR_DIRECTORY) ||
      !db_professor_ensure_directory(directory)) {
    fprintf(stderr, "No se pudo crear el directorio del profesor: %s\n", strerror(errno));
    return false;
  }

  FILE *file = fopen(temporary_path, "wb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir '%s': %s\n", temporary_path, strerror(errno));
    return false;
  }

  uint32_t version = DB_FORMAT_VERSION;
  bool ok = chmod(temporary_path, 0600) == 0 &&
            fwrite(db_professor_magic, sizeof(db_professor_magic), 1, file) == 1 &&
            fwrite(&version, sizeof(version), 1, file) == 1 &&
            db_write_professor_profile(file, professor);
  if (ok && fflush(file) != 0)
    ok = false;
  if (ok && fsync(fileno(file)) != 0)
    ok = false;
  if (fclose(file) != 0)
    ok = false;
  if (!ok) {
    fprintf(stderr, "Error al escribir el perfil de profesor '%s'.\n", temporary_path);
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

bool db_recover_professor(const char *code, Professor *professor)
{
  char directory[sizeof(DB_PROFESSOR_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_PROFESSOR_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_PROFESSOR_TEMP)];

  if (professor == NULL ||
      !db_professor_profile_paths(code, directory, sizeof(directory),
                                  file_path, sizeof(file_path),
                                  temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede recuperar un profesor con codigo invalido.\n");
    return false;
  }

  FILE *file = fopen(file_path, "rb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir el perfil '%s': %s\n", file_path, strerror(errno));
    return false;
  }

  unsigned char magic[sizeof(db_professor_magic)];
  uint32_t version;
  Professor recovered = {0};
  bool ok = fread(magic, sizeof(magic), 1, file) == 1 &&
            fread(&version, sizeof(version), 1, file) == 1 &&
            fread(recovered.code, sizeof(recovered.code), 1, file) == 1 &&
            fread(recovered.name, sizeof(recovered.name), 1, file) == 1 &&
            fread(recovered.last_name, sizeof(recovered.last_name), 1, file) == 1;
  int trailing = ok ? fgetc(file) : EOF;
  if (ok && (memcmp(magic, db_professor_magic, sizeof(magic)) != 0 ||
             version != DB_FORMAT_VERSION || trailing != EOF || ferror(file)))
    ok = false;
  if (fclose(file) != 0)
    ok = false;

  if (!ok || !db_professor_profile_is_valid(&recovered, code)) {
    fprintf(stderr, "El perfil '%s' tiene un formato o contenido invalido.\n", file_path);
    return false;
  }

  *professor = recovered;
  return true;
}
