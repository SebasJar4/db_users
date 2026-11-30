#define _POSIX_C_SOURCE 200809L

#include "save_info.h"
#include "recover_info.h"

#include "input_string.h"

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DB_ROOT "db"
#define DB_STUDENT_DIRECTORY DB_ROOT "/2"
#define DB_SUBJECT_FILE "subject.bin"
#define DB_SUBJECT_TEMP "subject.bin.tmp"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_subject_magic[8] = {'D', 'G', 'A', 'S', 'U', 'B', '1', '\0'};

/* Crea un directorio con permisos privados o valida uno ya existente. */
static bool db_materias_ensure_directory(const char *path)
{
  struct stat info;

  if (mkdir(path, 0700) == 0)
    return true;
  if (errno != EEXIST)
    return false;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Forma rutas por estudiante solo despues de validar el codigo numerico. */
static bool db_materias_paths(const Student *student, char *directory,
                              size_t directory_size, char *file, size_t file_size,
                              char *temporary, size_t temporary_size)
{
  if (student == NULL ||
      memchr(student->code, '\0', sizeof(student->code)) == NULL ||
      !validate_data(CODE_REGEX_EXTEND, student->code))
    return false;

  int directory_length = snprintf(directory, directory_size, "%s/%s",
                                  DB_STUDENT_DIRECTORY, student->code);
  int file_length = snprintf(file, file_size, "%s/%s", directory, DB_SUBJECT_FILE);
  int temporary_length = snprintf(temporary, temporary_size, "%s/%s",
                                  directory, DB_SUBJECT_TEMP);
  return directory_length >= 0 && (size_t)directory_length < directory_size &&
         file_length >= 0 && (size_t)file_length < file_size &&
         temporary_length >= 0 && (size_t)temporary_length < temporary_size;
}

/* Confirma que la clave y los campos de una materia sean validos para guardar. */
static bool db_materia_is_valid(const Materia *materia, const char *key)
{
  if (materia == NULL || key == NULL ||
      memchr(materia->code, '\0', sizeof(materia->code)) == NULL ||
      memchr(materia->name, '\0', sizeof(materia->name)) == NULL ||
      strcmp(materia->code, key) != 0 ||
      !(materia->grade >= MIN_GRADE && materia->grade <= MAX_GRADE) ||
      !isfinite(materia->grade))
    return false;

  return validate_data(CODE_REGEX_EXTEND, materia->code) &&
         validate_data(NAME_REGEX_EXTEND, materia->name) &&
         strlen(materia->name) >= MIN_NAME_LENGTH &&
         strlen(materia->name) <= MAX_NAME_LENGTH;
}

/* Escribe campos de tamaño fijo en lugar de volcar padding o punteros. */
static bool db_write_materia(FILE *file, const Materia *materia)
{
  char code[MAX_CODE_LENGTH + 1] = {0};
  char name[MAX_NAME_LENGTH + 1] = {0};

  memcpy(code, materia->code, strlen(materia->code) + 1);
  memcpy(name, materia->name, strlen(materia->name) + 1);
  return fwrite(code, sizeof(code), 1, file) == 1 &&
         fwrite(name, sizeof(name), 1, file) == 1 &&
         fwrite(&materia->grade, sizeof(materia->grade), 1, file) == 1;
}

/* Quita del hash los registros recuperados si una insercion falla a mitad. */
static void db_materias_rollback(t_hash *materias, Materia **records, size_t count)
{
  for (size_t i = 0; i < count; i++) {
    if (records[i] != NULL && hash_get(materias, records[i]->code) == records[i])
      hash_remove(materias, records[i]->code);
  }
}

bool db_save_materias(const Student *student, t_hash *materias)
{
  char directory[sizeof(DB_STUDENT_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_SUBJECT_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_SUBJECT_TEMP)];

  if (materias == NULL ||
      !db_materias_paths(student, directory, sizeof(directory),
                         file_path, sizeof(file_path),
                         temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede guardar una lista de materias o un estudiante invalido.\n");
    return false;
  }
  if (!db_materias_ensure_directory(DB_ROOT) ||
      !db_materias_ensure_directory(DB_STUDENT_DIRECTORY) ||
      !db_materias_ensure_directory(directory)) {
    fprintf(stderr, "No se pudo crear el directorio de materias del estudiante: %s\n",
            strerror(errno));
    return false;
  }

  size_t count = hash_size(materias);
  char **keys = hash_get_keys(materias);
  if (keys == NULL) {
    fprintf(stderr, "No se pudieron obtener las claves de materias.\n");
    return false;
  }

  FILE *file = fopen(temporary_path, "wb");
  if (file == NULL) {
    fprintf(stderr, "No se pudo abrir '%s': %s\n", temporary_path, strerror(errno));
    for (size_t i = 0; i < count; i++)
      free(keys[i]);
    free(keys);
    return false;
  }

  uint32_t version = DB_FORMAT_VERSION;
  uint64_t record_count = (uint64_t)count;
  bool ok = chmod(temporary_path, 0600) == 0 &&
            fwrite(db_subject_magic, sizeof(db_subject_magic), 1, file) == 1 &&
            fwrite(&version, sizeof(version), 1, file) == 1 &&
            fwrite(&record_count, sizeof(record_count), 1, file) == 1;

  for (size_t i = 0; ok && i < count; i++) {
    Materia *materia = hash_get(materias, keys[i]);
    if (!db_materia_is_valid(materia, keys[i]) || !db_write_materia(file, materia)) {
      fprintf(stderr, "La materia asociada a la clave '%s' no se pudo serializar.\n", keys[i]);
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
    fprintf(stderr, "Error al escribir el archivo de materias '%s'.\n", temporary_path);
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

bool db_recover_materias(const Student *student, t_hash *materias)
{
  char directory[sizeof(DB_STUDENT_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_SUBJECT_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_SUBJECT_TEMP)];

  if (materias == NULL || !db_materias_paths(student, directory, sizeof(directory),
                                              file_path, sizeof(file_path),
                                              temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede recuperar materias para un estudiante invalido.\n");
    return false;
  }
  if (hash_size(materias) != 0) {
    fprintf(stderr, "La recuperacion requiere un hash de materias vacio.\n");
    return false;
  }

  FILE *file = fopen(file_path, "rb");
  if (file == NULL) {
    if (errno == ENOENT)
      return true;
    fprintf(stderr, "No se pudo abrir '%s': %s\n", file_path, strerror(errno));
    return false;
  }

  unsigned char magic[sizeof(db_subject_magic)];
  uint32_t version;
  uint64_t record_count;
  bool ok = fread(magic, sizeof(magic), 1, file) == 1 &&
            fread(&version, sizeof(version), 1, file) == 1 &&
            fread(&record_count, sizeof(record_count), 1, file) == 1;

  const uint64_t header_size = sizeof(magic) + sizeof(version) + sizeof(record_count);
  const uint64_t record_size = sizeof(((Materia *)0)->code) +
                               sizeof(((Materia *)0)->name) +
                               sizeof(((Materia *)0)->grade);
  long file_size = -1;
  if (ok && (memcmp(magic, db_subject_magic, sizeof(magic)) != 0 ||
             version != DB_FORMAT_VERSION ||
             fseek(file, 0, SEEK_END) != 0 ||
             (file_size = ftell(file)) < 0 ||
             (uint64_t)file_size < header_size ||
             record_count > (UINT64_MAX - header_size) / record_size ||
             header_size + record_count * record_size != (uint64_t)file_size))
    ok = false;
  if (!ok || fseek(file, (long)header_size, SEEK_SET) != 0 ||
      record_count > SIZE_MAX / sizeof(Materia *)) {
    fprintf(stderr, "El archivo '%s' tiene una cabecera o tamano invalido.\n", file_path);
    fclose(file);
    return false;
  }

  size_t count = (size_t)record_count;
  Materia **records = count == 0 ? NULL : calloc(count, sizeof(*records));
  t_hash *seen = hash_new(count == 0 ? 1 : count);
  if ((count > 0 && records == NULL) || seen == NULL) {
    fprintf(stderr, "No hay memoria para recuperar las materias.\n");
    free(records);
    hash_destroy(seen);
    fclose(file);
    return false;
  }

  for (size_t i = 0; ok && i < count; i++) {
    records[i] = calloc(1, sizeof(*records[i]));
    if (records[i] == NULL ||
        fread(records[i]->code, sizeof(records[i]->code), 1, file) != 1 ||
        fread(records[i]->name, sizeof(records[i]->name), 1, file) != 1 ||
        fread(&records[i]->grade, sizeof(records[i]->grade), 1, file) != 1 ||
        !db_materia_is_valid(records[i], records[i]->code) ||
        hash_get(seen, records[i]->code) != NULL ||
        hash_insert(seen, records[i]->code, records[i]) != 0)
      ok = false;
  }

  if (fclose(file) != 0)
    ok = false;
  hash_destroy(seen);
  if (!ok) {
    fprintf(stderr, "El archivo '%s' contiene materias invalidas o incompletas.\n", file_path);
    for (size_t i = 0; i < count; i++)
      free(records[i]);
    free(records);
    return false;
  }

  for (size_t i = 0; i < count; i++) {
    if (hash_insert(materias, records[i]->code, records[i]) != 0) {
      fprintf(stderr, "No se pudo insertar la materia recuperada '%s'.\n", records[i]->code);
      db_materias_rollback(materias, records, count);
      for (size_t j = 0; j < count; j++)
        free(records[j]);
      free(records);
      return false;
    }
  }

  free(records);
  return true;
}