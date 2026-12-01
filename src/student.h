#ifndef STUDENT_H
#define STUDENT_H

#include  "../include/models.h"
/* Student Management Functions */

bool add_student(Database *db, Student student);

Student *find_student(Database *db, const char *id);

bool update_student(Database *db, const char *id, Student updated);

bool set_student_status(Database *db, const char *id, StudentStatus status);

bool delete_student(Database *db, const char *id);

void list_students(const Database *db);

#endif /* STUDENT_H */
