#include "student.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STUDENTS_PER_PAGE 10

/* Checks whether a string is NULL, empty, or contains only whitespace */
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

/* Safe string copy preserving UTF-8 / non-ASCII bytes and preventing overflow */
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

/* Documented simple email validation rule:
 * - No whitespace characters
 * - Exactly one '@' character (not at start or end)
 * - At least one '.' after '@' (not immediately after '@' or at the end) */
static bool is_valid_email(const char *email) {
    if (!email || email[0] == '\0') {
        return false;
    }
    size_t len = strlen(email);
    if (len >= MAX_EMAIL_LEN) {
        return false;
    }

    const char *at = strchr(email, '@');
    if (!at || at == email) {
        return false;
    }
    if (strchr(at + 1, '@') != NULL) {
        return false;
    }

    const char *dot = strrchr(at + 1, '.');
    if (!dot || dot == at + 1 || dot[1] == '\0') {
        return false;
    }

    for (size_t i = 0; i < len; i++) {
        if (isspace((unsigned char)email[i])) {
            return false;
        }
    }
    return true;
}

/* Student ID validation: non-empty, within bounds, no whitespace */
static bool is_valid_student_id(const char *id) {
    if (is_blank_or_null(id)) {
        return false;
    }
    size_t len = strlen(id);
    if (len >= MAX_ID_LEN) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        if (isspace((unsigned char)id[i])) {
            return false;
        }
    }
    return true;
}

/* Validates all student fields against project rules */
static bool is_valid_student_data(const Student *s) {
    if (!s) {
        return false;
    }
    if (!is_valid_student_id(s->id)) {
        return false;
    }
    if (is_blank_or_null(s->full_name) || strlen(s->full_name) >= MAX_NAME_LEN) {
        return false;
    }
    if (is_blank_or_null(s->department) || strlen(s->department) >= MAX_DEPT_LEN) {
        return false;
    }
    if (s->year_of_study < MIN_STUDY_YEAR || s->year_of_study > MAX_STUDY_YEAR) {
        return false;
    }
    if (!is_valid_email(s->email)) {
        return false;
    }
    if (s->status != STUDENT_ACTIVE && s->status != STUDENT_INACTIVE) {
        return false;
    }
    return true;
}

/* Ensures dynamic student array capacity and doubles when full */
static bool ensure_student_capacity(Database *db) {
    if (!db) {
        return false;
    }
    if (db->students == NULL) {
        size_t initial = (db->student_capacity > 0) ? db->student_capacity : INITIAL_CAPACITY;
        Student *arr = (Student *)calloc(initial, sizeof(Student));
        if (!arr) {
            return false;
        }
        db->students = arr;
        db->student_capacity = initial;
        db->student_count = 0;
        return true;
    }

    if (db->student_count < db->student_capacity) {
        return true;
    }

    size_t new_cap = db->student_capacity * 2;
    Student *grown = (Student *)realloc(db->students, new_cap * sizeof(Student));
    if (!grown) {
        return false;
    }
    memset(grown + db->student_capacity, 0, (new_cap - db->student_capacity) * sizeof(Student));
    db->students = grown;
    db->student_capacity = new_cap;
    return true;
}

/* Checks whether the student has any enrollment records */
static bool has_student_enrollments(const Database *db, const char *id) {
    if (!db || !id || !db->enrollments) {
        return false;
    }
    for (size_t i = 0; i < db->enrollment_count; i++) {
        if (strcmp(db->enrollments[i].student_id, id) == 0) {
            return true;
        }
    }
    return false;
}

/* Prints the full record of a single student */
static void print_student_record(const Student *s) {
    if (!s) {
        printf("Student record not found.\n");
        return;
    }
    printf("\n--- Student Full Record ---\n");
    printf("Student ID : %s\n", s->id);
    printf("Full Name  : %s\n", s->full_name);
    printf("Department : %s\n", s->department);
    printf("Year       : %d\n", s->year_of_study);
    printf("Email      : %s\n", s->email);
    printf("Status     : %s\n", (s->status == STUDENT_ACTIVE) ? "Active" : "Inactive");
    printf("---------------------------\n");
}

bool add_student(Database *db, Student student) {
    if (!db || !is_valid_student_data(&student)) {
        return false;
    }
    if (find_student(db, student.id) != NULL) {
        return false;
    }
    if (!ensure_student_capacity(db)) {
        return false;
    }

    Student rec;
    memset(&rec, 0, sizeof(rec));
    copy_str_safe(rec.id, sizeof(rec.id), student.id);
    copy_str_safe(rec.full_name, sizeof(rec.full_name), student.full_name);
    copy_str_safe(rec.department, sizeof(rec.department), student.department);
    rec.year_of_study = student.year_of_study;
    copy_str_safe(rec.email, sizeof(rec.email), student.email);
    rec.status = student.status;

    db->students[db->student_count] = rec;
    db->student_count++;
    db->index_valid = false;
    db->has_unsaved_changes = true;
    return true;
}

Student *find_student(Database *db, const char *id) {
    if (!db || !id || id[0] == '\0' || !db->students) {
        return NULL;
    }
    for (size_t i = 0; i < db->student_count; i++) {
        if (strcmp(db->students[i].id, id) == 0) {
            return &db->students[i];
        }
    }
    return NULL;
}

bool update_student(Database *db, const char *id, Student updated) {
    if (!db || !id || id[0] == '\0') {
        return false;
    }
    Student *target = find_student(db, id);
    if (!target) {
        return false;
    }

    /* Student ID cannot be modified after creation */
    copy_str_safe(updated.id, sizeof(updated.id), target->id);

    if (!is_valid_student_data(&updated)) {
        return false;
    }

    copy_str_safe(target->full_name, sizeof(target->full_name), updated.full_name);
    copy_str_safe(target->department, sizeof(target->department), updated.department);
    target->year_of_study = updated.year_of_study;
    copy_str_safe(target->email, sizeof(target->email), updated.email);
    target->status = updated.status;

    db->has_unsaved_changes = true;
    return true;
}

bool set_student_status(Database *db, const char *id, StudentStatus status) {
    if (!db || !id || id[0] == '\0') {
        return false;
    }
    if (status != STUDENT_ACTIVE && status != STUDENT_INACTIVE) {
        return false;
    }
    Student *target = find_student(db, id);
    if (!target) {
        return false;
    }
    if (target->status == status) {
        return true;
    }
    target->status = status;
    db->has_unsaved_changes = true;
    return true;
}

bool delete_student(Database *db, const char *id) {
    if (!db || !id || id[0] == '\0' || !db->students) {
        return false;
    }
    /* Prevent deleting a student who has enrollment history */
    if (has_student_enrollments(db, id)) {
        return false;
    }

    size_t idx = db->student_count;
    for (size_t i = 0; i < db->student_count; i++) {
        if (strcmp(db->students[i].id, id) == 0) {
            idx = i;
            break;
        }
    }
    if (idx == db->student_count) {
        return false;
    }

    if (idx + 1 < db->student_count) {
        memmove(&db->students[idx],
                &db->students[idx + 1],
                (db->student_count - idx - 1) * sizeof(Student));
    }
    db->student_count--;
    memset(&db->students[db->student_count], 0, sizeof(Student));

    db->index_valid = false;
    db->has_unsaved_changes = true;
    return true;
}

void list_students(const Database *db) {
    if (!db || !db->students || db->student_count == 0) {
        printf("No student records found.\n");
        return;
    }

    size_t total = db->student_count;
    size_t total_pages = (total + STUDENTS_PER_PAGE - 1) / STUDENTS_PER_PAGE;
    size_t current_page = 0;
    char input[64];

    while (current_page < total_pages) {
        size_t start = current_page * STUDENTS_PER_PAGE;
        size_t end = start + STUDENTS_PER_PAGE;
        if (end > total) {
            end = total;
        }

        printf("\n=== Student List (Page %zu / %zu | Total: %zu) ===\n",
               current_page + 1, total_pages, total);
        printf("%-14s | %-26s | %-20s | %-5s | %-26s | %-8s\n",
               "ID", "Full Name", "Department", "Year", "Email", "Status");
        printf("---------------+----------------------------+----------------------+-------+----------------------------+----------\n");

        for (size_t i = start; i < end; i++) {
            const Student *s = &db->students[i];
            const char *status_str = (s->status == STUDENT_ACTIVE) ? "Active" : "Inactive";
            printf("%-14s | %-26s | %-20s | %-5d | %-26s | %-8s\n",
                   s->id,
                   s->full_name,
                   s->department,
                   s->year_of_study,
                   s->email,
                   status_str);
        }

        printf("\n[n] Next page | [p] Previous page | [d <ID>] Full record | [q] Quit: ");
        if (!fgets(input, sizeof(input), stdin)) {
            break;
        }
        input[strcspn(input, "\r\n")] = '\0';

        if (input[0] == 'q' || input[0] == 'Q') {
            break;
        } else if (input[0] == 'n' || input[0] == 'N') {
            if (current_page + 1 < total_pages) {
                current_page++;
            } else {
                printf("Already on the last page.\n");
            }
        } else if (input[0] == 'p' || input[0] == 'P') {
            if (current_page > 0) {
                current_page--;
            } else {
                printf("Already on the first page.\n");
            }
        } else if ((input[0] == 'd' || input[0] == 'D') && input[1] == ' ') {
            const char *detail_id = input + 2;
            while (*detail_id == ' ') {
                detail_id++;
            }
            const Student *found = NULL;
            for (size_t i = 0; i < total; i++) {
                if (strcmp(db->students[i].id, detail_id) == 0) {
                    found = &db->students[i];
                    break;
                }
            }
            print_student_record(found);
        } else {
            printf("Invalid choice.\n");
        }
    }
}
