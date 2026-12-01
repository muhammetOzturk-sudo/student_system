#ifndef UTILS_H
#define UTILS_H

#include "models.h"

void db_init(Database *db);
void db_free(Database *db);
bool db_ensure_student_capacity(Database *db);
bool db_ensure_course_capacity(Database *db);
bool db_ensure_enrollment_capacity(Database *db);
bool db_ensure_index_capacity(Database *db, size_t needed);

bool read_line(const char *prompt, char *buffer, size_t size);
bool read_int(const char *prompt, int *out_value);
bool read_double(const char *prompt, double *out_value);

void trim_whitespace(char *str);
bool is_nonempty(const char *str);
bool is_valid_email(const char *email);
bool contains_pipe(const char *str);

void score_to_letter_grade(double score, char out_letter[MAX_GRADE_LEN], double *out_points);

#endif /* UTILS_H */
