#include "session.h"

#include "professor_students.h"
#include "recover_info.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Libera los registros propios del rol si la carga de sesion falla. */
static void session_release_role_data(Session *session)
{
  if (session->user == NULL)
    return;

  if (session->user->rol == PROFESSOR) {
    if (session->role_data.students != NULL &&
        !db_professor_students_destroy(session->role_data.students))
      fprintf(stderr, "No se pudo liberar la lista de estudiantes de la sesion.\n");
  } else if (session->user->rol == STUDENT) {
    hash_for_each_value(session->role_data.materias, free);
    hash_destroy(session->role_data.materias);
  } else {
    hash_destroy(session->role_data.materias);
  }
  session->role_data.materias = NULL;
}

bool session_open(Session *session, User *authenticated_user)
{
  if (session == NULL || authenticated_user == NULL) {
    fprintf(stderr, "No se puede iniciar una sesion sin usuario autenticado.\n");
    return false;
  }
  memset(session, 0, sizeof(*session));
  session->user = authenticated_user;

  switch (authenticated_user->rol) {
    case ADMINISTRATOR:
      if (!db_recover_administrator(authenticated_user->code,
                                    &session->profile.administrator))
        goto failed;
      break;

    case PROFESSOR:
      if (!db_recover_professor(authenticated_user->code,
                                &session->profile.professor))
        goto failed;
      session->role_data.students = hash_new(100);
      if (session->role_data.students == NULL ||
          !db_recover_professor_students(&session->profile.professor,
                                         session->role_data.students))
        goto failed;
      break;

    case STUDENT:
      if (!db_recover_student(authenticated_user->code, &session->profile.student))
        goto failed;
      session->role_data.materias = hash_new(100);
      if (session->role_data.materias == NULL ||
          !db_recover_materias(&session->profile.student, session->role_data.materias))
        goto failed;
      break;

    default:
      fprintf(stderr, "El usuario autenticado tiene un rol invalido.\n");
      goto failed;
  }
  return true;

failed:
  session_release_role_data(session);
  memset(session, 0, sizeof(*session));
  return false;
}

bool session_close(Session *session)
{
  if (session == NULL)
    return false;
  session_release_role_data(session);
  memset(session, 0, sizeof(*session));
  return true;
}

const char *session_display_name(const Session *session)
{
  if (session == NULL || session->user == NULL)
    return NULL;

  switch (session->user->rol) {
    case ADMINISTRATOR:
      return session->profile.administrator.name;
    case PROFESSOR:
      return session->profile.professor.name;
    case STUDENT:
      return session->profile.student.name;
    default:
      return NULL;
  }
}
