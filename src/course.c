#include "course.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEIGHT_SUM_TARGET 100.0
#define WEIGHT_EPSILON    1e-6

static double abs_double(double val) {
    return (val < 0.0) ? -val : val;
}

static bool is_blank_or_null(const char *s) {
    if (!s || s[0] == '\0') {
        return true;
    }
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (!isspace((unsigned char)s[i])) {
            return false;
        }
    }
    return true;
}

static void copy_str_safe(char *dst, size_t dst_size, const char *src) {
    if (!dst || dst_size == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

static bool is_valid_course_code(const char *code) {
    if (is_blank_or_null(code)) {
        return false;
    }
    size_t len = strlen(code);
    if (len >= MAX_COURSE_CODE_LEN) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        if (isspace((unsigned char)code[i])) {
            return false;
        }
    }
    return true;
}

static bool is_valid_weights(double w_assign, double w_midterm, double w_final) {
    if (w_assign < 0.0 || w_assign > 100.0 ||
        w_midterm < 0.0 || w_midterm > 100.0 ||
        w_final < 0.0 || w_final > 100.0) {
        return false;
    }
    double sum = w_assign + w_midterm + w_final;
    return abs_double(sum - WEIGHT_SUM_TARGET) <= WEIGHT_EPSILON;
}

static bool is_valid_course_data(const Course *c) {
    if (!c) {
        return false;
    }
    if (!is_valid_course_code(c->code)) {
        return false;
    }
    if (is_blank_or_null(c->name) || strlen(c->name) >= MAX_COURSE_NAME_LEN) {
        return false;
    }
    if (c->credits <= 0) {
        return false;
    }
    if (c->capacity <= 0) {
        return false;
    }
    if (!is_valid_weights(c->weight_assignment, c->weight_midterm, c->weight_final)) {
        return false;
    }
    return true;
}

static bool ensure_course_capacity(Database *db) {
    if (!db) {
        return false;
    }
    if (db->courses == NULL) {
        size_t initial = (db->course_capacity > 0) ? db->course_capacity : INITIAL_CAPACITY;
        Course *arr = (Course *)calloc(initial, sizeof(Course));
        if (!arr) {
            return false;
        }
        db->courses = arr;
        db->course_capacity = initial;
        db->course_count = 0;
        return true;
    }

    if (db->course_count < db->course_capacity) {
        return true;
    }

    size_t new_cap = db->course_capacity * 2;
    Course *grown = (Course *)realloc(db->courses, new_cap * sizeof(Course));
    if (!grown) {
        return false;
    }
    memset(grown + db->course_capacity, 0, (new_cap - db->course_capacity) * sizeof(Course));
    db->courses = grown;
    db->course_capacity = new_cap;
    return true;
}

static bool has_course_enrollments(const Database *db, const char *code) {
    if (!db || !code || !db->enrollments) {
        return false;
    }
    for (size_t i = 0; i < db->enrollment_count; i++) {
        if (strcmp(db->enrollments[i].course_code, code) == 0) {
            return true;
        }
    }
    return false;
}

static int count_active_course_enrollments(const Database *db, const char *code) {
    if (!db || !code || !db->enrollments) {
        return 0;
    }
    int count = 0;
    for (size_t i = 0; i < db->enrollment_count; i++) {
        const Enrollment *e = &db->enrollments[i];
        if (strcmp(e->course_code, code) == 0 && e->status != ENROLL_WITHDRAWN) {
            count++;
        }
    }
    return count;
}

bool add_course(Database *db, Course course) {
    if (!db || !is_valid_course_data(&course)) {
        return false;
    }
    if (find_course(db, course.code) != NULL) {
        return false;
    }
    if (!ensure_course_capacity(db)) {
        return false;
    }

    Course rec;
    memset(&rec, 0, sizeof(rec));
    copy_str_safe(rec.code, sizeof(rec.code), course.code);
    copy_str_safe(rec.name, sizeof(rec.name), course.name);
    rec.credits = course.credits;
    rec.capacity = course.capacity;
    rec.weight_assignment = course.weight_assignment;
    rec.weight_midterm = course.weight_midterm;
    rec.weight_final = course.weight_final;

    db->courses[db->course_count] = rec;
    db->course_count++;
    db->has_unsaved_changes = true;
    return true;
}

Course *find_course(Database *db, const char *code) {
    if (!db || !code || code[0] == '\0' || !db->courses) {
        return NULL;
    }
    for (size_t i = 0; i < db->course_count; i++) {
        if (strcmp(db->courses[i].code, code) == 0) {
            return &db->courses[i];
        }
    }
    return NULL;
}

bool update_course(Database *db, const char *code, Course updated) {
    if (!db || !code || code[0] == '\0') {
        return false;
    }
    Course *target = find_course(db, code);
    if (!target) {
        return false;
    }

    /* Course code cannot be changed after creation */
    copy_str_safe(updated.code, sizeof(updated.code), target->code);

    if (!is_valid_course_data(&updated)) {
        return false;
    }

    int active_count = count_active_course_enrollments(db, code);
    if (updated.capacity < active_count) {
        return false;
    }

    copy_str_safe(target->name, sizeof(target->name), updated.name);
    target->credits = updated.credits;
    target->capacity = updated.capacity;
    target->weight_assignment = updated.weight_assignment;
    target->weight_midterm = updated.weight_midterm;
    target->weight_final = updated.weight_final;

    db->has_unsaved_changes = true;
    return true;
}

bool delete_course(Database *db, const char *code) {
    if (!db || !code || code[0] == '\0' || !db->courses) {
        return false;
    }
    if (has_course_enrollments(db, code)) {
        return false;
    }

    size_t idx = db->course_count;
    for (size_t i = 0; i < db->course_count; i++) {
        if (strcmp(db->courses[i].code, code) == 0) {
            idx = i;
            break;
        }
    }
    if (idx == db->course_count) {
        return false;
    }

    if (idx + 1 < db->course_count) {
        memmove(&db->courses[idx],
                &db->courses[idx + 1],
                (db->course_count - idx - 1) * sizeof(Course));
    }
    db->course_count--;
    memset(&db->courses[db->course_count], 0, sizeof(Course));

    db->has_unsaved_changes = true;
    return true;
}

void list_courses(const Database *db) {
    if (!db || !db->courses || db->course_count == 0) {
        printf("No courses found in catalog.\n");
        return;
    }

    printf("\n%-12s | %-28s | %-7s | %-8s | %-18s\n",
           "Code", "Course Name", "Credits", "Capacity", "Weights (A/M/F)");
    printf("-------------+------------------------------+---------+----------+--------------------\n");

    for (size_t i = 0; i < db->course_count; i++) {
        const Course *c = &db->courses[i];
        char weights_buf[24];
        snprintf(weights_buf, sizeof(weights_buf), "%.0f/%.0f/%.0f",
                 c->weight_assignment, c->weight_midterm, c->weight_final);
        printf("%-12s | %-28s | %-7d | %-8d | %-18s\n",
               c->code,
               c->name,
               c->credits,
               c->capacity,
               weights_buf);
    }
    printf("\nTotal courses: %zu\n", db->course_count);
}
