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
#define DB_STUDENT_DIRECTORY DB_ROOT "/2"
#define DB_STUDENT_FILE "user.bin"
#define DB_STUDENT_TEMP "user.bin.tmp"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_student_magic[8] = {'D', 'G', 'A', 'S', 'T', 'U', '1', '\0'};

/* Crea un directorio con permisos privados o valida uno ya existente. */
static bool db_student_ensure_directory(const char *path)
{
  struct stat info;

  if (mkdir(path, 0700) == 0)
    return true;
  if (errno != EEXIST)
    return false;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Construye las rutas despues de validar el codigo usado como nombre de carpeta. */
static bool db_student_profile_paths(const char *code, char *directory,
                                     size_t directory_size, char *file,
                                     size_t file_size, char *temporary,
                                     size_t temporary_size)
{
  if (code == NULL || strnlen(code, MAX_CODE_LENGTH + 1) > MAX_CODE_LENGTH ||
      !validate_data(CODE_REGEX_EXTEND, code))
    return false;

  int directory_length = snprintf(directory, directory_size, "%s/%s",
                                  DB_STUDENT_DIRECTORY, code);
  int file_length = snprintf(file, file_size, "%s/%s", directory, DB_STUDENT_FILE);
  int temporary_length = snprintf(temporary, temporary_size, "%s/%s",
                                  directory, DB_STUDENT_TEMP);
  return directory_length >= 0 && (size_t)directory_length < directory_size &&
         file_length >= 0 && (size_t)file_length < file_size &&
         temporary_length >= 0 && (size_t)temporary_length < temporary_size;
}

/* Valida todos los campos del perfil antes de escribirlos o aceptarlos. */
static bool db_student_profile_is_valid(const Student *student, const char *code)
{
  if (student == NULL || code == NULL ||
      memchr(student->code, '\0', sizeof(student->code)) == NULL ||
      memchr(student->name, '\0', sizeof(student->name)) == NULL ||
      memchr(student->last_name, '\0', sizeof(student->last_name)) == NULL ||
      memchr(student->carrer, '\0', sizeof(student->carrer)) == NULL ||
      strcmp(student->code, code) != 0 ||
      student->semester < MIN_SEMESTER || student->semester > MAX_SEMESTER)
    return false;

  size_t name_length = strlen(student->name);
  size_t last_name_length = strlen(student->last_name);
  size_t career_length = strlen(student->carrer);
  return validate_data(CODE_REGEX_EXTEND, student->code) &&
         name_length >= MIN_NAME_LENGTH && name_length <= MAX_NAME_LENGTH &&
         validate_data(NAME_REGEX_EXTEND, student->name) &&
         last_name_length >= MIN_LAST_NAME_LENGTH &&
         last_name_length <= MAX_LAST_NAME_LENGTH &&
         validate_data(LAST_NAME_REGEX_EXTEND, student->last_name) &&
         career_length >= MIN_CARRER_LENGTH && career_length <= MAX_CARRER_LENGTH &&
         validate_data(CARRER_REGEX_EXTEND, student->carrer);
}

/* Serializa una ficha con campos de ancho fijo y sin padding de estructura. */
static bool db_write_student_profile(FILE *file, const Student *student)
{
  char code[MAX_CODE_LENGTH + 1] = {0};
  char name[MAX_NAME_LENGTH + 1] = {0};
  char last_name[MAX_LAST_NAME_LENGTH + 1] = {0};
  char career[MAX_CARRER_LENGTH + 1] = {0};
  uint64_t semester = (uint64_t)student->semester;

  memcpy(code, student->code, strlen(student->code) + 1);
  memcpy(name, student->name, strlen(student->name) + 1);
  memcpy(last_name, student->last_name, strlen(student->last_name) + 1);
  memcpy(career, student->carrer, strlen(student->carrer) + 1);

  return fwrite(code, sizeof(code), 1, file) == 1 &&
         fwrite(name, sizeof(name), 1, file) == 1 &&
         fwrite(last_name, sizeof(last_name), 1, file) == 1 &&
         fwrite(career, sizeof(career), 1, file) == 1 &&
         fwrite(&semester, sizeof(semester), 1, file) == 1;
}

bool db_save_student(const Student *student)
{
  char directory[sizeof(DB_STUDENT_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_STUDENT_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_STUDENT_TEMP)];

  if (student == NULL ||
      !db_student_profile_is_valid(student, student->code) ||
      !db_student_profile_paths(student->code, directory, sizeof(directory),
                                file_path, sizeof(file_path),
                                temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede guardar un perfil de estudiante invalido.\n");
    return false;
  }
  if (!db_student_ensure_directory(DB_ROOT) ||
      !db_student_ensure_directory(DB_STUDENT_DIRECTORY) ||
      !db_student_ensure_directory(directory)) {
    fprintf(stderr, "No se pudo crear el directorio del estudiante: %s\n", strerror(errno));
    return false;
  }

  FILE *file = fopen(temporary_path, "wb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir '%s': %s\n", temporary_path, strerror(errno));
    return false;
  }

  uint32_t version = DB_FORMAT_VERSION;
  bool ok = chmod(temporary_path, 0600) == 0 &&
            fwrite(db_student_magic, sizeof(db_student_magic), 1, file) == 1 &&
            fwrite(&version, sizeof(version), 1, file) == 1 &&
            db_write_student_profile(file, student);
  if (ok && fflush(file) != 0)
    ok = false;
  if (ok && fsync(fileno(file)) != 0)
    ok = false;
  if (fclose(file) != 0)
    ok = false;
  if (!ok) {
    fprintf(stderr, "Error al escribir el perfil de estudiante '%s'.\n", temporary_path);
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

bool db_recover_student(const char *code, Student *student)
{
  char directory[sizeof(DB_STUDENT_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_STUDENT_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_STUDENT_TEMP)];

  if (student == NULL ||
      !db_student_profile_paths(code, directory, sizeof(directory),
                                file_path, sizeof(file_path),
                                temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede recuperar un perfil con codigo invalido.\n");
    return false;
  }

  FILE *file = fopen(file_path, "rb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir el perfil '%s': %s\n", file_path, strerror(errno));
    return false;
  }

  unsigned char magic[sizeof(db_student_magic)];
  uint32_t version;
  Student recovered = {0};
  uint64_t semester = 0;
  bool ok = fread(magic, sizeof(magic), 1, file) == 1 &&
            fread(&version, sizeof(version), 1, file) == 1 &&
            fread(recovered.code, sizeof(recovered.code), 1, file) == 1 &&
            fread(recovered.name, sizeof(recovered.name), 1, file) == 1 &&
            fread(recovered.last_name, sizeof(recovered.last_name), 1, file) == 1 &&
            fread(recovered.carrer, sizeof(recovered.carrer), 1, file) == 1 &&
            fread(&semester, sizeof(semester), 1, file) == 1;
  int trailing = ok ? fgetc(file) : EOF;
  if (ok && (memcmp(magic, db_student_magic, sizeof(magic)) != 0 ||
             version != DB_FORMAT_VERSION || trailing != EOF ||
             ferror(file) || semester > SIZE_MAX))
    ok = false;
  if (fclose(file) != 0)
    ok = false;

  recovered.semester = (size_t)semester;
  if (!ok || !db_student_profile_is_valid(&recovered, code)) {
    fprintf(stderr, "El perfil '%s' tiene un formato o contenido invalido.\n", file_path);
    return false;
  }

  *student = recovered;
  return true;
}
