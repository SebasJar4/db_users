#define _POSIX_C_SOURCE 200809L

#include "professor_students.h"

#include "recover_info.h"
#include "save_info.h"
#include "input_string.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DB_ROOT "db"
#define DB_PROFESSOR_DIRECTORY DB_ROOT "/1"
#define DB_ASSIGNMENT_FILE "students.bin"
#define DB_ASSIGNMENT_TEMP "students.bin.tmp"
#define DB_FORMAT_VERSION UINT32_C(1)

static const unsigned char db_assignment_magic[8] = {'D', 'G', 'A', 'P', 'S', 'T', '1', '\0'};

/* Crea un directorio con permisos privados o valida uno ya existente. */
static bool db_assignment_ensure_directory(const char *path)
{
  struct stat info;

  if (mkdir(path, 0700) == 0)
    return true;
  if (errno != EEXIST)
    return false;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Construye las rutas del archivo de asignaciones usando un codigo de profesor validado. */
static bool db_assignment_paths(const Professor *professor, char *directory,
                                size_t directory_size, char *file, size_t file_size,
                                char *temporary, size_t temporary_size)
{
  if (professor == NULL ||
      memchr(professor->code, '\0', sizeof(professor->code)) == NULL ||
      !validate_data(CODE_REGEX_EXTEND, professor->code))
    return false;

  int directory_length = snprintf(directory, directory_size, "%s/%s",
                                  DB_PROFESSOR_DIRECTORY, professor->code);
  int file_length = snprintf(file, file_size, "%s/%s", directory, DB_ASSIGNMENT_FILE);
  int temporary_length = snprintf(temporary, temporary_size, "%s/%s",
                                  directory, DB_ASSIGNMENT_TEMP);
  return directory_length >= 0 && (size_t)directory_length < directory_size &&
         file_length >= 0 && (size_t)file_length < file_size &&
         temporary_length >= 0 && (size_t)temporary_length < temporary_size;
}

/* Verifica que cada clave corresponda al perfil Student que guarda el hash. */
static bool db_assignment_entry_is_valid(const char *key, const Student *student)
{
  return key != NULL && student != NULL &&
         memchr(student->code, '\0', sizeof(student->code)) != NULL &&
         strcmp(key, student->code) == 0 &&
         validate_data(CODE_REGEX_EXTEND, key);
}

/* Elimina entradas insertadas parcialmente, sin liberar perfiles dos veces. */
static void db_assignment_rollback(t_hash *students, Student **records, size_t count)
{
  for (size_t i = 0; i < count; i++) {
    if (records[i] != NULL && hash_get(students, records[i]->code) == records[i])
      hash_remove(students, records[i]->code);
  }
}

/* Libera un lote temporal de perfiles leidos desde el archivo. */
static void db_assignment_release_records(Student **records, size_t count)
{
  if (records == NULL)
    return;
  for (size_t i = 0; i < count; i++)
    free(records[i]);
  free(records);
}

/* Prepara un hash temporal con todas las asignaciones menos la solicitada. */
static t_hash *db_assignment_snapshot_without(t_hash *students, const char *excluded_code)
{
  size_t count = hash_size(students);
  char **keys = hash_get_keys(students);
  t_hash *snapshot = hash_new(count == 0 ? 1 : count);
  if (keys == NULL || snapshot == NULL) {
    if (keys != NULL) {
      for (size_t i = 0; i < count; i++)
        free(keys[i]);
      free(keys);
    }
    hash_destroy(snapshot);
    return NULL;
  }

  bool ok = true;
  for (size_t i = 0; i < count; i++) {
    Student *student = hash_get(students, keys[i]);
    if (strcmp(keys[i], excluded_code) != 0 &&
        (!db_assignment_entry_is_valid(keys[i], student) ||
         hash_insert(snapshot, keys[i], student) != 0)) {
      ok = false;
      break;
    }
  }
  for (size_t i = 0; i < count; i++)
    free(keys[i]);
  free(keys);
  if (!ok) {
    hash_destroy(snapshot);
    return NULL;
  }
  return snapshot;
}

bool db_save_professor_students(const Professor *professor, t_hash *students)
{
  char directory[sizeof(DB_PROFESSOR_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_ASSIGNMENT_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_ASSIGNMENT_TEMP)];

  if (students == NULL ||
      !db_assignment_paths(professor, directory, sizeof(directory),
                           file_path, sizeof(file_path),
                           temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se puede guardar una lista de asignaciones invalida.\n");
    return false;
  }
  if (!db_assignment_ensure_directory(DB_ROOT) ||
      !db_assignment_ensure_directory(DB_PROFESSOR_DIRECTORY) ||
      !db_assignment_ensure_directory(directory)) {
    fprintf(stderr, "No se pudo crear el directorio de asignaciones: %s\n", strerror(errno));
    return false;
  }

  size_t count = hash_size(students);
  char **keys = hash_get_keys(students);
  if (keys == NULL) {
    fprintf(stderr, "No se pudieron obtener los codigos asignados al profesor.\n");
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
            fwrite(db_assignment_magic, sizeof(db_assignment_magic), 1, file) == 1 &&
            fwrite(&version, sizeof(version), 1, file) == 1 &&
            fwrite(&record_count, sizeof(record_count), 1, file) == 1;
  for (size_t i = 0; ok && i < count; i++) {
    Student *student = hash_get(students, keys[i]);
    char code[MAX_CODE_LENGTH + 1] = {0};
    if (!db_assignment_entry_is_valid(keys[i], student)) {
      fprintf(stderr, "El estudiante asignado '%s' no tiene un perfil valido.\n", keys[i]);
      ok = false;
    } else {
      memcpy(code, keys[i], strlen(keys[i]) + 1);
      ok = fwrite(code, sizeof(code), 1, file) == 1;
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
    fprintf(stderr, "Error al escribir las asignaciones '%s'.\n", temporary_path);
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

bool db_recover_professor_students(const Professor *professor, t_hash *students)
{
  char directory[sizeof(DB_PROFESSOR_DIRECTORY) + MAX_CODE_LENGTH + 1];
  char file_path[sizeof(directory) + sizeof(DB_ASSIGNMENT_FILE)];
  char temporary_path[sizeof(directory) + sizeof(DB_ASSIGNMENT_TEMP)];

  if (students == NULL ||
      !db_assignment_paths(professor, directory, sizeof(directory),
                           file_path, sizeof(file_path),
                           temporary_path, sizeof(temporary_path))) {
    fprintf(stderr, "No se pueden recuperar asignaciones con un profesor invalido.\n");
    return false;
  }
  if (hash_size(students) != 0) {
    fprintf(stderr, "La recuperacion requiere un hash de estudiantes vacio.\n");
    return false;
  }

  FILE *file = fopen(file_path, "rb");
  if (file == NULL) {
    if (errno == ENOENT)
      return true;
    fprintf(stderr, "No se pudo abrir '%s': %s\n", file_path, strerror(errno));
    return false;
  }

  unsigned char magic[sizeof(db_assignment_magic)];
  uint32_t version;
  uint64_t record_count;
  bool ok = fread(magic, sizeof(magic), 1, file) == 1 &&
            fread(&version, sizeof(version), 1, file) == 1 &&
            fread(&record_count, sizeof(record_count), 1, file) == 1;
  const uint64_t header_size = sizeof(magic) + sizeof(version) + sizeof(record_count);
  const uint64_t record_size = MAX_CODE_LENGTH + 1;
  long file_size = -1;
  if (ok && (memcmp(magic, db_assignment_magic, sizeof(magic)) != 0 ||
             version != DB_FORMAT_VERSION ||
             fseek(file, 0, SEEK_END) != 0 ||
             (file_size = ftell(file)) < 0 ||
             (uint64_t)file_size < header_size ||
             record_count > (UINT64_MAX - header_size) / record_size ||
             header_size + record_count * record_size != (uint64_t)file_size))
    ok = false;
  if (!ok || fseek(file, (long)header_size, SEEK_SET) != 0 ||
      record_count > SIZE_MAX / sizeof(Student *)) {
    fprintf(stderr, "El archivo '%s' tiene una cabecera o tamano invalido.\n", file_path);
    fclose(file);
    return false;
  }

  size_t count = (size_t)record_count;
  Student **records = count == 0 ? NULL : calloc(count, sizeof(*records));
  t_hash *seen = hash_new(count == 0 ? 1 : count);
  if ((count > 0 && records == NULL) || seen == NULL) {
    fprintf(stderr, "No hay memoria para recuperar las asignaciones.\n");
    free(records);
    hash_destroy(seen);
    fclose(file);
    return false;
  }

  for (size_t i = 0; ok && i < count; i++) {
    char code[MAX_CODE_LENGTH + 1] = {0};
    if (fread(code, sizeof(code), 1, file) != 1 ||
        memchr(code, '\0', sizeof(code)) == NULL ||
        !validate_data(CODE_REGEX_EXTEND, code) ||
        hash_get(seen, code) != NULL ||
        hash_insert(seen, code, &records[i]) != 0) {
      ok = false;
      break;
    }
    records[i] = calloc(1, sizeof(*records[i]));
    if (records[i] == NULL || !db_recover_student(code, records[i])) {
      ok = false;
      break;
    }
  }

  if (fclose(file) != 0)
    ok = false;
  hash_destroy(seen);
  if (!ok) {
    fprintf(stderr, "El archivo '%s' contiene asignaciones invalidas o incompletas.\n",
            file_path);
    db_assignment_release_records(records, count);
    return false;
  }

  for (size_t i = 0; i < count; i++) {
    if (hash_insert(students, records[i]->code, records[i]) != 0) {
      fprintf(stderr, "No se pudo cargar el estudiante asignado '%s'.\n", records[i]->code);
      db_assignment_rollback(students, records, count);
      db_assignment_release_records(records, count);
      return false;
    }
  }
  free(records);
  return true;
}

bool db_professor_assign_student(const Professor *professor, t_hash *students,
                                 const char *student_code)
{
  if (students == NULL || student_code == NULL ||
      hash_get(students, student_code) != NULL) {
    fprintf(stderr, "El estudiante ya esta asignado o la solicitud es invalida.\n");
    return false;
  }

  Student *student = calloc(1, sizeof(*student));
  if (student == NULL) {
    fprintf(stderr, "No hay memoria para cargar el estudiante asignado.\n");
    return false;
  }
  if (!db_recover_student(student_code, student)) {
    free(student);
    return false;
  }
  if (hash_insert(students, student->code, student) != 0) {
    fprintf(stderr, "No se pudo agregar el estudiante a la lista en memoria.\n");
    free(student);
    return false;
  }
  if (!db_save_professor_students(professor, students)) {
    hash_remove(students, student->code);
    free(student);
    return false;
  }
  return true;
}

bool db_professor_unassign_student(const Professor *professor, t_hash *students,
                                   const char *student_code)
{
  if (students == NULL || student_code == NULL) {
    fprintf(stderr, "La solicitud para quitar una asignacion es invalida.\n");
    return false;
  }
  Student *student = hash_get(students, student_code);
  if (student == NULL) {
    fprintf(stderr, "El estudiante '%s' no esta asignado a este profesor.\n", student_code);
    return false;
  }

  t_hash *snapshot = db_assignment_snapshot_without(students, student_code);
  if (snapshot == NULL) {
    fprintf(stderr, "No se pudo preparar la lista actualizada de estudiantes.\n");
    return false;
  }
  bool saved = db_save_professor_students(professor, snapshot);
  hash_destroy(snapshot);
  if (!saved)
    return false;

  if (hash_remove(students, student_code) != 0) {
    fprintf(stderr, "No se pudo quitar el estudiante de la lista en memoria.\n");
    if (!db_save_professor_students(professor, students))
      fprintf(stderr, "No se pudo restaurar el archivo de asignaciones.\n");
    return false;
  }
  free(student);
  return true;
}

bool db_professor_students_destroy(t_hash *students)
{
  if (students == NULL)
    return false;
  size_t count = hash_size(students);
  char **keys = hash_get_keys(students);
  if (keys == NULL) {
    fprintf(stderr, "No se pudieron enumerar los perfiles para liberar el hash.\n");
    return false;
  }
  for (size_t i = 0; i < count; i++) {
    free(hash_get(students, keys[i]));
    free(keys[i]);
  }
  free(keys);
  hash_destroy(students);
  return true;
}
