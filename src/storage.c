#include "storage.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DB_FORMAT_HEADER "CS3005_DB_V1"
#define LINE_BUF_SIZE    1024

static void trim_crlf(char *line) {
    if (!line) {
        return;
    }
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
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

static bool is_blank_str(const char *s) {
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

static void init_temp_db(Database *temp_db) {
    memset(temp_db, 0, sizeof(Database));
    temp_db->index_valid = false;
    temp_db->has_unsaved_changes = false;
}

static bool append_student_raw(Database *db, const Student *s) {
    if (!db || !s) {
        return false;
    }
    if (db->student_count >= db->student_capacity) {
        size_t new_cap = (db->student_capacity == 0) ? INITIAL_CAPACITY : db->student_capacity * 2;
        Student *grown = (Student *)realloc(db->students, new_cap * sizeof(Student));
        if (!grown) {
            return false;
        }
        memset(grown + db->student_capacity, 0, (new_cap - db->student_capacity) * sizeof(Student));
        db->students = grown;
        db->student_capacity = new_cap;
    }
    db->students[db->student_count++] = *s;
    return true;
}

static bool append_course_raw(Database *db, const Course *c) {
    if (!db || !c) {
        return false;
    }
    if (db->course_count >= db->course_capacity) {
        size_t new_cap = (db->course_capacity == 0) ? INITIAL_CAPACITY : db->course_capacity * 2;
        Course *grown = (Course *)realloc(db->courses, new_cap * sizeof(Course));
        if (!grown) {
            return false;
        }
        memset(grown + db->course_capacity, 0, (new_cap - db->course_capacity) * sizeof(Course));
        db->courses = grown;
        db->course_capacity = new_cap;
    }
    db->courses[db->course_count++] = *c;
    return true;
}

static bool append_enrollment_raw(Database *db, const Enrollment *e) {
    if (!db || !e) {
        return false;
    }
    if (db->enrollment_count >= db->enrollment_capacity) {
        size_t new_cap = (db->enrollment_capacity == 0) ? INITIAL_CAPACITY : db->enrollment_capacity * 2;
        Enrollment *grown = (Enrollment *)realloc(db->enrollments, new_cap * sizeof(Enrollment));
        if (!grown) {
            return false;
        }
        memset(grown + db->enrollment_capacity, 0, (new_cap - db->enrollment_capacity) * sizeof(Enrollment));
        db->enrollments = grown;
        db->enrollment_capacity = new_cap;
    }
    db->enrollments[db->enrollment_count++] = *e;
    return true;
}

static bool student_exists_in_db(const Database *db, const char *id) {
    if (!db || !id || !db->students) {
        return false;
    }
    for (size_t i = 0; i < db->student_count; i++) {
        if (strcmp(db->students[i].id, id) == 0) {
            return true;
        }
    }
    return false;
}

static bool course_exists_in_db(const Database *db, const char *code) {
    if (!db || !code || !db->courses) {
        return false;
    }
    for (size_t i = 0; i < db->course_count; i++) {
        if (strcmp(db->courses[i].code, code) == 0) {
            return true;
        }
    }
    return false;
}

static bool is_valid_email_basic(const char *email) {
    if (is_blank_str(email)) {
        return false;
    }
    const char *at = strchr(email, '@');
    if (!at || at == email) {
        return false;
    }
    const char *dot = strchr(at + 1, '.');
    if (!dot || dot == at + 1 || dot[1] == '\0') {
        return false;
    }
    for (const char *p = email; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            return false;
        }
    }
    return true;
}

void free_database_resources(Database *db) {
    if (!db) {
        return;
    }
    free(db->students);
    free(db->courses);
    free(db->enrollments);
    free(db->student_id_index);

    db->students = NULL;
    db->courses = NULL;
    db->enrollments = NULL;
    db->student_id_index = NULL;

    db->student_count = 0;
    db->student_capacity = 0;
    db->course_count = 0;
    db->course_capacity = 0;
    db->enrollment_count = 0;
    db->enrollment_capacity = 0;
    db->index_capacity = 0;
    db->index_valid = false;
}

bool check_unsaved_changes_warning(const Database *db) {
    if (!db) {
        return false;
    }
    if (db->has_unsaved_changes) {
        printf("Warning: You have unsaved changes in memory. Save before exiting or reloading to avoid data loss.\n");
        return true;
    }
    return false;
}

bool save_database(const Database *db, const char *filepath) {
    if (!db || !filepath || filepath[0] == '\0') {
        return false;
    }

    char tmp_path[512];
    char bak_path[512];
    int n1 = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", filepath);
    int n2 = snprintf(bak_path, sizeof(bak_path), "%s.bak", filepath);
    if (n1 < 0 || (size_t)n1 >= sizeof(tmp_path) || n2 < 0 || (size_t)n2 >= sizeof(bak_path)) {
        return false;
    }

    FILE *fp = fopen(tmp_path, "w");
    if (!fp) {
        perror("Failed to open temporary save file");
        return false;
    }

    if (fprintf(fp, "%s\n", DB_FORMAT_HEADER) < 0 ||
        fprintf(fp, "COUNTS %zu %zu %zu\n", db->student_count, db->course_count, db->enrollment_count) < 0) {
        fclose(fp);
        remove(tmp_path);
        return false;
    }

    for (size_t i = 0; i < db->student_count; i++) {
        const Student *s = &db->students[i];
        if (fprintf(fp, "STUDENT|%s|%s|%s|%d|%s|%d\n",
                    s->id, s->full_name, s->department, s->year_of_study, s->email, (int)s->status) < 0) {
            fclose(fp);
            remove(tmp_path);
            return false;
        }
    }

    for (size_t i = 0; i < db->course_count; i++) {
        const Course *c = &db->courses[i];
        if (fprintf(fp, "COURSE|%s|%s|%d|%d|%.6f|%.6f|%.6f\n",
                    c->code, c->name, c->credits, c->capacity,
                    c->weight_assignment, c->weight_midterm, c->weight_final) < 0) {
            fclose(fp);
            remove(tmp_path);
            return false;
        }
    }

    for (size_t i = 0; i < db->enrollment_count; i++) {
        const Enrollment *e = &db->enrollments[i];
        if (fprintf(fp, "ENROLLMENT|%s|%s|%s|%d|%.4f|%.4f|%.4f|%.4f|%d|%.4f\n",
                    e->student_id, e->course_code, e->semester, (int)e->status,
                    e->assignment_score, e->midterm_score, e->final_score, e->weighted_total,
                    (int)e->grade_status, e->grade_points) < 0) {
            fclose(fp);
            remove(tmp_path);
            return false;
        }
    }

    if (fflush(fp) != 0 || ferror(fp) != 0) {
        fclose(fp);
        remove(tmp_path);
        return false;
    }

    if (fclose(fp) != 0) {
        remove(tmp_path);
        return false;
    }

    /* Keep previous valid target as backup before replacing */
    FILE *existing = fopen(filepath, "r");
    if (existing) {
        fclose(existing);
        remove(bak_path);
        if (rename(filepath, bak_path) != 0) {
            /* Even if backup rename fails on some filesystems, try replacing target safely */
        }
    }

    if (rename(tmp_path, filepath) != 0) {
        perror("Failed to replace target database file");
        /* Restore backup if target was moved */
        FILE *bak_check = fopen(bak_path, "r");
        if (bak_check) {
            fclose(bak_check);
            rename(bak_path, filepath);
        }
        remove(tmp_path);
        return false;
    }

    ((Database *)db)->has_unsaved_changes = false;
    return true;
}

bool load_database(Database *db, const char *filepath, bool *out_loaded_from_existing) {
    if (out_loaded_from_existing) {
        *out_loaded_from_existing = false;
    }
    if (!db || !filepath || filepath[0] == '\0') {
        return false;
    }

    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        /* First run with no database file yet: initialize empty database cleanly */
        free_database_resources(db);
        db->index_valid = true;
        db->has_unsaved_changes = false;
        if (out_loaded_from_existing) {
            *out_loaded_from_existing = false;
        }
        return true;
    }

    if (out_loaded_from_existing) {
        *out_loaded_from_existing = true;
    }

    Database staging;
    init_temp_db(&staging);

    char line[LINE_BUF_SIZE];
    size_t line_no = 0;
    size_t expected_students = 0;
    size_t expected_courses = 0;
    size_t expected_enrollments = 0;
    bool has_header = false;
    bool has_counts = false;
    bool parse_ok = true;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;
        trim_crlf(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        if (!has_header) {
            if (strcmp(line, DB_FORMAT_HEADER) != 0) {
                fprintf(stderr, "Load error at line %zu: invalid file header '%s'.\n", line_no, line);
                parse_ok = false;
                break;
            }
            has_header = true;
            continue;
        }

        if (!has_counts) {
            if (sscanf(line, "COUNTS %zu %zu %zu",
                       &expected_students, &expected_courses, &expected_enrollments) != 3) {
                fprintf(stderr, "Load error at line %zu: invalid COUNTS header.\n", line_no);
                parse_ok = false;
                break;
            }
            has_counts = true;
            continue;
        }

        if (strncmp(line, "STUDENT|", 8) == 0) {
            Student s;
            memset(&s, 0, sizeof(s));
            int status_int = 0;
            char *p = line + 8;
            char *f1 = p;
            char *sep1 = strchr(f1, '|');
            if (!sep1) { fprintf(stderr, "Line %zu: malformed STUDENT record.\n", line_no); parse_ok = false; break; }
            *sep1 = '\0';

            char *f2 = sep1 + 1;
            char *sep2 = strchr(f2, '|');
            if (!sep2) { fprintf(stderr, "Line %zu: malformed STUDENT record.\n", line_no); parse_ok = false; break; }
            *sep2 = '\0';

            char *f3 = sep2 + 1;
            char *sep3 = strchr(f3, '|');
            if (!sep3) { fprintf(stderr, "Line %zu: malformed STUDENT record.\n", line_no); parse_ok = false; break; }
            *sep3 = '\0';

            char *f4 = sep3 + 1;
            char *sep4 = strchr(f4, '|');
            if (!sep4) { fprintf(stderr, "Line %zu: malformed STUDENT record.\n", line_no); parse_ok = false; break; }
            *sep4 = '\0';

            char *f5 = sep4 + 1;
            char *sep5 = strchr(f5, '|');
            if (!sep5) { fprintf(stderr, "Line %zu: malformed STUDENT record.\n", line_no); parse_ok = false; break; }
            *sep5 = '\0';

            char *f6 = sep5 + 1;
            if (is_blank_str(f1) || is_blank_str(f2) || is_blank_str(f3) || !is_valid_email_basic(f5)) {
                fprintf(stderr, "Line %zu: invalid STUDENT field values.\n", line_no);
                parse_ok = false;
                break;
            }
            if (sscanf(f4, "%d", &status_int) != 1 || sscanf(f6, "%d", &status_int) != 1) {
                fprintf(stderr, "Line %zu: invalid numeric field in STUDENT.\n", line_no);
                parse_ok = false;
                break;
            }
            int year_val = 0;
            if (sscanf(f4, "%d", &year_val) != 1 || year_val < 1 || year_val > 8) {
                fprintf(stderr, "Line %zu: invalid year of study in STUDENT.\n", line_no);
                parse_ok = false;
                break;
            }
            int st_val = 0;
            if (sscanf(f6, "%d", &st_val) != 1 || (st_val != STUDENT_ACTIVE && st_val != STUDENT_INACTIVE)) {
                fprintf(stderr, "Line %zu: invalid status in STUDENT.\n", line_no);
                parse_ok = false;
                break;
            }
            if (student_exists_in_db(&staging, f1)) {
                fprintf(stderr, "Line %zu: duplicate student ID '%s'.\n", line_no, f1);
                parse_ok = false;
                break;
            }

            copy_str_safe(s.id, sizeof(s.id), f1);
            copy_str_safe(s.full_name, sizeof(s.full_name), f2);
            copy_str_safe(s.department, sizeof(s.department), f3);
            s.year_of_study = year_val;
            copy_str_safe(s.email, sizeof(s.email), f5);
            s.status = (StudentStatus)st_val;

            if (!append_student_raw(&staging, &s)) {
                fprintf(stderr, "Line %zu: out of memory loading STUDENT.\n", line_no);
                parse_ok = false;
                break;
            }
        } else if (strncmp(line, "COURSE|", 7) == 0) {
            Course c;
            memset(&c, 0, sizeof(c));
            char *p = line + 7;
            char *f1 = p;
            char *sep1 = strchr(f1, '|');
            if (!sep1) { fprintf(stderr, "Line %zu: malformed COURSE record.\n", line_no); parse_ok = false; break; }
            *sep1 = '\0';

            char *f2 = sep1 + 1;
            char *sep2 = strchr(f2, '|');
            if (!sep2) { fprintf(stderr, "Line %zu: malformed COURSE record.\n", line_no); parse_ok = false; break; }
            *sep2 = '\0';

            char *f3 = sep2 + 1;
            char *sep3 = strchr(f3, '|');
            if (!sep3) { fprintf(stderr, "Line %zu: malformed COURSE record.\n", line_no); parse_ok = false; break; }
            *sep3 = '\0';

            char *f4 = sep3 + 1;
            char *sep4 = strchr(f4, '|');
            if (!sep4) { fprintf(stderr, "Line %zu: malformed COURSE record.\n", line_no); parse_ok = false; break; }
            *sep4 = '\0';

            char *f5 = sep4 + 1;
            char *sep5 = strchr(f5, '|');
            if (!sep5) { fprintf(stderr, "Line %zu: malformed COURSE record.\n", line_no); parse_ok = false; break; }
            *sep5 = '\0';

            char *f6 = sep5 + 1;
            char *sep6 = strchr(f6, '|');
            if (!sep6) { fprintf(stderr, "Line %zu: malformed COURSE record.\n", line_no); parse_ok = false; break; }
            *sep6 = '\0';

            char *f7 = sep6 + 1;
            int credits = 0, cap = 0;
            double wa = 0.0, wm = 0.0, wf = 0.0;
            if (is_blank_str(f1) || is_blank_str(f2) ||
                sscanf(f3, "%d", &credits) != 1 || credits <= 0 ||
                sscanf(f4, "%d", &cap) != 1 || cap <= 0 ||
                sscanf(f5, "%lf", &wa) != 1 ||
                sscanf(f6, "%lf", &wm) != 1 ||
                sscanf(f7, "%lf", &wf) != 1) {
                fprintf(stderr, "Line %zu: invalid COURSE fields.\n", line_no);
                parse_ok = false;
                break;
            }
            if (course_exists_in_db(&staging, f1)) {
                fprintf(stderr, "Line %zu: duplicate course code '%s'.\n", line_no, f1);
                parse_ok = false;
                break;
            }

            copy_str_safe(c.code, sizeof(c.code), f1);
            copy_str_safe(c.name, sizeof(c.name), f2);
            c.credits = credits;
            c.capacity = cap;
            c.weight_assignment = wa;
            c.weight_midterm = wm;
            c.weight_final = wf;

            if (!append_course_raw(&staging, &c)) {
                fprintf(stderr, "Line %zu: out of memory loading COURSE.\n", line_no);
                parse_ok = false;
                break;
            }
        } else if (strncmp(line, "ENROLLMENT|", 11) == 0) {
            Enrollment e;
            memset(&e, 0, sizeof(e));
            char sid[MAX_ID_LEN];
            char ccode[MAX_COURSE_CODE_LEN];
            char sem[MAX_SEMESTER_LEN];
            int st = 0, gstat = 0;
            double sa = 0.0, sm = 0.0, sf = 0.0, wt = 0.0, gp = 0.0;

            int scanned = sscanf(line + 11,
                                 "%31[^|]|%15[^|]|%23[^|]|%d|%lf|%lf|%lf|%lf|%d|%lf",
                                 sid, ccode, sem, &st, &sa, &sm, &sf, &wt, &gstat, &gp);
            if (scanned != 10 || is_blank_str(sid) || is_blank_str(ccode) || is_blank_str(sem)) {
                fprintf(stderr, "Line %zu: malformed ENROLLMENT record.\n", line_no);
                parse_ok = false;
                break;
            }
            /* Cross-reference check: student and course must exist */
            if (!student_exists_in_db(&staging, sid) || !course_exists_in_db(&staging, ccode)) {
                fprintf(stderr, "Line %zu: broken reference in ENROLLMENT (student='%s', course='%s').\n",
                        line_no, sid, ccode);
                parse_ok = false;
                break;
            }

            copy_str_safe(e.student_id, sizeof(e.student_id), sid);
            copy_str_safe(e.course_code, sizeof(e.course_code), ccode);
            copy_str_safe(e.semester, sizeof(e.semester), sem);
            e.status = (EnrollmentStatus)st;
            e.assignment_score = sa;
            e.midterm_score = sm;
            e.final_score = sf;
            e.weighted_total = wt;
            e.grade_status = (GradeStatus)gstat;
            e.grade_points = gp;

            if (!append_enrollment_raw(&staging, &e)) {
                fprintf(stderr, "Line %zu: out of memory loading ENROLLMENT.\n", line_no);
                parse_ok = false;
                break;
            }
        } else {
            fprintf(stderr, "Line %zu: unknown record type '%s'.\n", line_no, line);
            parse_ok = false;
            break;
        }
    }

    fclose(fp);

    if (!parse_ok || !has_header || !has_counts ||
        staging.student_count != expected_students ||
        staging.course_count != expected_courses ||
        staging.enrollment_count != expected_enrollments) {
        fprintf(stderr, "Database load failed or count mismatch; existing in-memory state preserved.\n");
        free_database_resources(&staging);
        return false;
    }

    free_database_resources(db);
    *db = staging;
    db->index_valid = false;
    db->has_unsaved_changes = false;
    return true;
}

bool import_students_from_csv(Database *db, const char *csv_filepath, CsvImportSummary *out_summary) {
    CsvImportSummary summary;
    memset(&summary, 0, sizeof(summary));

    if (!db || !csv_filepath || csv_filepath[0] == '\0') {
        if (out_summary) {
            *out_summary = summary;
        }
        return false;
    }

    FILE *fp = fopen(csv_filepath, "r");
    if (!fp) {
        perror("Failed to open CSV file");
        if (out_summary) {
            *out_summary = summary;
        }
        return false;
    }

    char line[LINE_BUF_SIZE];
    bool first_non_empty = true;
    bool any_added = false;

    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_crlf(line);
        if (is_blank_str(line)) {
            continue;
        }
        summary.total_lines++;

        /* Skip optional CSV header row if present */
        if (first_non_empty) {
            first_non_empty = false;
            if (strncmp(line, "id,", 3) == 0 || strncmp(line, "ID,", 3) == 0) {
                summary.total_lines--;
                continue;
            }
        }

        /* Expected CSV format: id,full_name,department,year,email,status */
        char *f1 = line;
        char *c1 = strchr(f1, ',');
        char *f2 = c1 ? c1 + 1 : NULL;
        char *c2 = f2 ? strchr(f2, ',') : NULL;
        char *f3 = c2 ? c2 + 1 : NULL;
        char *c3 = f3 ? strchr(f3, ',') : NULL;
        char *f4 = c3 ? c3 + 1 : NULL;
        char *c4 = f4 ? strchr(f4, ',') : NULL;
        char *f5 = c4 ? c4 + 1 : NULL;
        char *c5 = f5 ? strchr(f5, ',') : NULL;
        char *f6 = c5 ? c5 + 1 : NULL;

        if (!c1 || !c2 || !c3 || !c4 || !c5 || strchr(f6, ',') != NULL) {
            fprintf(stderr, "CSV line %zu rejected: malformed columns.\n", summary.total_lines);
            summary.rejected_count++;
            summary.malformed_line_count++;
            continue;
        }

        *c1 = '\0';
        *c2 = '\0';
        *c3 = '\0';
        *c4 = '\0';
        *c5 = '\0';

        int year_val = 0;
        int status_val = 0;
        if (is_blank_str(f1) || is_blank_str(f2) || is_blank_str(f3) ||
            !is_valid_email_basic(f5) ||
            sscanf(f4, "%d", &year_val) != 1 || year_val < 1 || year_val > 8 ||
            sscanf(f6, "%d", &status_val) != 1 ||
            (status_val != STUDENT_ACTIVE && status_val != STUDENT_INACTIVE)) {
            fprintf(stderr, "CSV line %zu rejected: invalid field data.\n", summary.total_lines);
            summary.rejected_count++;
            summary.malformed_line_count++;
            continue;
        }

        if (student_exists_in_db(db, f1)) {
            fprintf(stderr, "CSV line %zu rejected: duplicate student ID '%s'.\n", summary.total_lines, f1);
            summary.rejected_count++;
            summary.duplicate_id_count++;
            continue;
        }

        Student s;
        memset(&s, 0, sizeof(s));
        copy_str_safe(s.id, sizeof(s.id), f1);
        copy_str_safe(s.full_name, sizeof(s.full_name), f2);
        copy_str_safe(s.department, sizeof(s.department), f3);
        s.year_of_study = year_val;
        copy_str_safe(s.email, sizeof(s.email), f5);
        s.status = (StudentStatus)status_val;

        if (!append_student_raw(db, &s)) {
            fprintf(stderr, "CSV line %zu rejected: memory allocation failure.\n", summary.total_lines);
            summary.rejected_count++;
            summary.malformed_line_count++;
            continue;
        }

        summary.imported_count++;
        any_added = true;
    }

    fclose(fp);

    if (any_added) {
        db->index_valid = false;
        db->has_unsaved_changes = true;
    }

    if (out_summary) {
        *out_summary = summary;
    }
    return true;
}
