#include "utils.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void db_init(Database *db) {
    if (!db) return;
    memset(db, 0, sizeof(*db));
    db->max_credits_per_semester = DEFAULT_MAX_CREDITS;
    db->index_valid = false;
    db->has_unsaved_changes = false;
}

void db_free(Database *db) {
    if (!db) return;
    free(db->students);
    free(db->courses);
    free(db->enrollments);
    free(db->student_id_index);
    memset(db, 0, sizeof(*db));
}

bool db_ensure_student_capacity(Database *db) {
    if (!db) return false;
    if (db->student_count < db->student_capacity) return true;

    size_t new_cap = (db->student_capacity == 0) ? INITIAL_CAPACITY : db->student_capacity * 2;
    Student *tmp = realloc(db->students, new_cap * sizeof(*tmp));
    if (!tmp) return false;

    db->students = tmp;
    db->student_capacity = new_cap;
    return true;
}

bool db_ensure_course_capacity(Database *db) {
    if (!db) return false;
    if (db->course_count < db->course_capacity) return true;

    size_t new_cap = (db->course_capacity == 0) ? INITIAL_CAPACITY : db->course_capacity * 2;
    Course *tmp = realloc(db->courses, new_cap * sizeof(*tmp));
    if (!tmp) return false;

    db->courses = tmp;
    db->course_capacity = new_cap;
    return true;
}

bool db_ensure_enrollment_capacity(Database *db) {
    if (!db) return false;
    if (db->enrollment_count < db->enrollment_capacity) return true;

    size_t new_cap = (db->enrollment_capacity == 0) ? INITIAL_CAPACITY : db->enrollment_capacity * 2;
    Enrollment *tmp = realloc(db->enrollments, new_cap * sizeof(*tmp));
    if (!tmp) return false;

    db->enrollments = tmp;
    db->enrollment_capacity = new_cap;
    return true;
}

bool db_ensure_index_capacity(Database *db, size_t needed) {
    if (!db) return false;
    if (needed <= db->index_capacity) return true;

    size_t new_cap = (db->index_capacity == 0) ? INITIAL_CAPACITY : db->index_capacity;
    while (new_cap < needed) {
        new_cap *= 2;
    }

    size_t *tmp = realloc(db->student_id_index, new_cap * sizeof(*tmp));
    if (!tmp) return false;

    db->student_id_index = tmp;
    db->index_capacity = new_cap;
    return true;
}

void trim_whitespace(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
    char *start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }
}

bool is_nonempty(const char *str) {
    if (!str) return false;
    while (*str) {
        if (!isspace((unsigned char)*str)) return true;
        str++;
    }
    return false;
}

bool contains_pipe(const char *str) {
    return (str != NULL) && (strchr(str, '|') != NULL);
}

bool is_valid_email(const char *email) {
    if (!email || !is_nonempty(email) || contains_pipe(email)) return false;

    const char *at = strchr(email, '@');
    if (!at || at == email) return false;
    if (strchr(at + 1, '@') != NULL) return false;

    for (const char *p = email; *p; p++) {
        if (isspace((unsigned char)*p)) return false;
    }

    const char *dot = strchr(at + 1, '.');
    if (!dot || dot == at + 1 || *(dot + 1) == '\0') return false;
    if (email[strlen(email) - 1] == '.') return false;

    return true;
}

bool read_line(const char *prompt, char *buffer, size_t size) {
    if (!buffer || size == 0) return false;
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }

    if (!fgets(buffer, (int)size, stdin)) {
        return false;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    trim_whitespace(buffer);
    return true;
}

bool read_int(const char *prompt, int *out_value) {
    char buf[64];
    if (!out_value || !read_line(prompt, buf, sizeof(buf)) || buf[0] == '\0') {
        return false;
    }

    errno = 0;
    char *end = NULL;
    long val = strtol(buf, &end, 10);
    if (errno != 0 || end == buf || *end != '\0' || val < INT_MIN || val > INT_MAX) {
        return false;
    }

    *out_value = (int)val;
    return true;
}

bool read_double(const char *prompt, double *out_value) {
    char buf[64];
    if (!out_value || !read_line(prompt, buf, sizeof(buf)) || buf[0] == '\0') {
        return false;
    }

    errno = 0;
    char *end = NULL;
    double val = strtod(buf, &end);
    if (errno != 0 || end == buf || *end != '\0') {
        return false;
    }

    *out_value = val;
    return true;
}

void score_to_letter_grade(double score, char out_letter[MAX_GRADE_LEN], double *out_points) {
    const char *letter = "FF";
    double pts = 0.0;

    if (score >= 90.0)      { letter = "AA"; pts = 4.0; }
    else if (score >= 85.0) { letter = "BA"; pts = 3.5; }
    else if (score >= 80.0) { letter = "BB"; pts = 3.0; }
    else if (score >= 75.0) { letter = "CB"; pts = 2.5; }
    else if (score >= 70.0) { letter = "CC"; pts = 2.0; }
    else if (score >= 65.0) { letter = "DC"; pts = 1.5; }
    else if (score >= 60.0) { letter = "DD"; pts = 1.0; }
    else if (score >= 50.0) { letter = "FD"; pts = 0.5; }

    if (out_letter) {
        strncpy(out_letter, letter, MAX_GRADE_LEN - 1);
        out_letter[MAX_GRADE_LEN - 1] = '\0';
    }
    if (out_points) {
        *out_points = pts;
    }
}
