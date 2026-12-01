#ifndef COURSE_H
#define COURSE_H

#include "../include/models.h"

/* Course Catalog Management Functions */
bool add_course(Database *db, Course course);
Course *find_course(Database *db, const char *code);
bool update_course(Database *db, const char *code, Course updated);
bool delete_course(Database *db, const char *code);
void list_courses(const Database *db);

#endif /* COURSE_H */
