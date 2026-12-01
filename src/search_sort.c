#include "search_sort.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void to_lower_copy(const char *src, char *dst, size_t dst_size) {
    if (!dst || dst_size == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    for (; i + 1 < dst_size && src[i] != '\0'; i++) {
        dst[i] = (char)tolower((unsigned char)src[i]);
    }
    dst[i] = '\0';
}

static bool contains_case_insensitive(const char *haystack, const char *needle) {
    if (!haystack || !needle || needle[0] == '\0') {
        return false;
    }
    char h_low[MAX_NAME_LEN * 2];
    char n_low[MAX_NAME_LEN * 2];
    to_lower_copy(haystack, h_low, sizeof(h_low));
    to_lower_copy(needle, n_low, sizeof(n_low));
    return strstr(h_low, n_low) != NULL;
}

static const Course *find_course_const(const Database *db, const char *code) {
    if (!db || !code || !db->courses) {
        return NULL;
    }
    for (size_t i = 0; i < db->course_count; i++) {
        if (strcmp(db->courses[i].code, code) == 0) {
            return &db->courses[i];
        }
    }
    return NULL;
}

/* Computes cumulative GPA from graded, non-withdrawn enrollments.
 * Returns true if at least one graded credit exists. */
static bool compute_student_gpa_internal(const Database *db, const char *student_id, double *out_gpa) {
    if (!db || !student_id || !out_gpa || !db->enrollments) {
        return false;
    }

    double weighted_sum = 0.0;
    double total_credits = 0.0;

    for (size_t i = 0; i < db->enrollment_count; i++) {
        const Enrollment *e = &db->enrollments[i];
        if (strcmp(e->student_id, student_id) != 0) {
            continue;
        }
        if (e->status == ENROLL_WITHDRAWN || e->grade_status != GRADE_GRADED) {
            continue;
        }
        const Course *c = find_course_const(db, e->course_code);
        if (!c || c->credits <= 0) {
            continue;
        }
        weighted_sum += (double)c->credits * e->grade_points;
        total_credits += (double)c->credits;
    }

    if (total_credits <= 0.0) {
        return false;
    }

    *out_gpa = weighted_sum / total_credits;
    return true;
}

static int compare_students(const Database *db, const Student *a, const Student *b,
                            SortField field, SortOrder order, size_t *comparisons) {
    int cmp = 0;
    if (comparisons) {
        (*comparisons)++;
    }

    if (field == SORT_BY_ID) {
        cmp = strcmp(a->id, b->id);
    } else if (field == SORT_BY_NAME) {
        cmp = strcmp(a->full_name, b->full_name);
        if (cmp == 0) {
            cmp = strcmp(a->id, b->id);
        }
    } else {
        /* SORT_BY_GPA: students without graded credits sort after those with GPA */
        double gpa_a = 0.0;
        double gpa_b = 0.0;
        bool has_a = compute_student_gpa_internal(db, a->id, &gpa_a);
        bool has_b = compute_student_gpa_internal(db, b->id, &gpa_b);

        if (has_a && has_b) {
            if (gpa_a < gpa_b) {
                cmp = -1;
            } else if (gpa_a > gpa_b) {
                cmp = 1;
            } else {
                cmp = strcmp(a->id, b->id);
            }
        } else if (has_a && !has_b) {
            cmp = -1;
        } else if (!has_a && has_b) {
            cmp = 1;
        } else {
            cmp = strcmp(a->id, b->id);
        }
    }

    return (order == SORT_ASC) ? cmp : -cmp;
}

int linear_search_student_by_id(const Database *db, const char *id, size_t *comparisons) {
    if (comparisons) {
        *comparisons = 0;
    }
    if (!db || !id || id[0] == '\0' || !db->students) {
        return -1;
    }

    for (size_t i = 0; i < db->student_count; i++) {
        if (comparisons) {
            (*comparisons)++;
        }
        if (strcmp(db->students[i].id, id) == 0) {
            return (int)i;
        }
    }
    return -1;
}

bool rebuild_student_id_index(Database *db, size_t *comparisons) {
    if (comparisons) {
        *comparisons = 0;
    }
    if (!db) {
        return false;
    }

    if (db->student_count == 0) {
        db->index_valid = true;
        return true;
    }

    if (db->student_id_index == NULL || db->index_capacity < db->student_count) {
        size_t new_cap = db->student_count;
        if (new_cap < INITIAL_CAPACITY) {
            new_cap = INITIAL_CAPACITY;
        }
        size_t *new_idx = (size_t *)realloc(db->student_id_index, new_cap * sizeof(size_t));
        if (!new_idx) {
            return false;
        }
        db->student_id_index = new_idx;
        db->index_capacity = new_cap;
    }

    for (size_t i = 0; i < db->student_count; i++) {
        db->student_id_index[i] = i;
    }

    /* Insertion sort over index array by student ID */
    for (size_t i = 1; i < db->student_count; i++) {
        size_t key_idx = db->student_id_index[i];
        const char *key_id = db->students[key_idx].id;
        size_t j = i;
        while (j > 0) {
            if (comparisons) {
                (*comparisons)++;
            }
            size_t prev_idx = db->student_id_index[j - 1];
            if (strcmp(db->students[prev_idx].id, key_id) <= 0) {
                break;
            }
            db->student_id_index[j] = prev_idx;
            j--;
        }
        db->student_id_index[j] = key_idx;
    }

    db->index_valid = true;
    return true;
}

int binary_search_student_by_id_indexed(Database *db, const char *id, size_t *comparisons) {
    if (comparisons) {
        *comparisons = 0;
    }
    if (!db || !id || id[0] == '\0' || !db->students || db->student_count == 0) {
        return -1;
    }

    if (!db->index_valid || !db->student_id_index) {
        size_t idx_cmp = 0;
        if (!rebuild_student_id_index(db, &idx_cmp)) {
            return -1;
        }
    }

    size_t low = 0;
    size_t high = db->student_count;

    while (low < high) {
        size_t mid = low + (high - low) / 2;
        size_t student_pos = db->student_id_index[mid];
        const char *mid_id = db->students[student_pos].id;

        if (comparisons) {
            (*comparisons)++;
        }
        int cmp = strcmp(mid_id, id);
        if (cmp == 0) {
            return (int)student_pos;
        } else if (cmp < 0) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }

    return -1;
}

size_t search_students_by_partial_name(const Database *db, const char *query,
                                       Student *out_results, size_t max_results) {
    if (!db || !query || query[0] == '\0' || !out_results || max_results == 0 || !db->students) {
        return 0;
    }

    size_t found = 0;
    for (size_t i = 0; i < db->student_count && found < max_results; i++) {
        if (contains_case_insensitive(db->students[i].full_name, query)) {
            out_results[found++] = db->students[i];
        }
    }
    return found;
}

size_t filter_students(const Database *db, const StudentFilter *filter,
                       Student *out_results, size_t max_results) {
    if (!db || !filter || !out_results || max_results == 0 || !db->students) {
        return 0;
    }
    if (filter->use_gpa_range && filter->min_gpa > filter->max_gpa) {
        return 0;
    }

    size_t matched = 0;
    for (size_t i = 0; i < db->student_count && matched < max_results; i++) {
        const Student *s = &db->students[i];

        if (filter->use_department && strcmp(s->department, filter->department) != 0) {
            continue;
        }
        if (filter->use_year && s->year_of_study != filter->year_of_study) {
            continue;
        }
        if (filter->use_status && s->status != filter->status) {
            continue;
        }
        if (filter->use_gpa_range) {
            double gpa = 0.0;
            if (!compute_student_gpa_internal(db, s->id, &gpa)) {
                continue;
            }
            if (gpa < filter->min_gpa || gpa > filter->max_gpa) {
                continue;
            }
        }

        out_results[matched++] = *s;
    }
    return matched;
}

bool insertion_sort_students(const Database *db, Student *arr, size_t count,
                             SortField field, SortOrder order, size_t *comparisons) {
    if (comparisons) {
        *comparisons = 0;
    }
    if (!arr && count > 0) {
        return false;
    }
    for (size_t i = 1; i < count; i++) {
        Student key = arr[i];
        size_t j = i;
        while (j > 0 && compare_students(db, &arr[j - 1], &key, field, order, comparisons) > 0) {
            arr[j] = arr[j - 1];
            j--;
        }
        arr[j] = key;
    }
    return true;
}

static bool merge_segments(const Database *db, Student *arr, Student *temp,
                           size_t left, size_t mid, size_t right,
                           SortField field, SortOrder order, size_t *comparisons) {
    size_t i = left;
    size_t j = mid;
    size_t k = left;

    while (i < mid && j < right) {
        if (compare_students(db, &arr[i], &arr[j], field, order, comparisons) <= 0) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }
    while (i < mid) {
        temp[k++] = arr[i++];
    }
    while (j < right) {
        temp[k++] = arr[j++];
    }
    for (size_t idx = left; idx < right; idx++) {
        arr[idx] = temp[idx];
    }
    return true;
}

static bool merge_sort_recursive(const Database *db, Student *arr, Student *temp,
                               size_t left, size_t right,
                               SortField field, SortOrder order, size_t *comparisons) {
    if (right - left <= 1) {
        return true;
    }
    size_t mid = left + (right - left) / 2;
    if (!merge_sort_recursive(db, arr, temp, left, mid, field, order, comparisons)) {
        return false;
    }
    if (!merge_sort_recursive(db, arr, temp, mid, right, field, order, comparisons)) {
        return false;
    }
    return merge_segments(db, arr, temp, left, mid, right, field, order, comparisons);
}

bool merge_sort_students(const Database *db, Student *arr, size_t count,
                         SortField field, SortOrder order, size_t *comparisons) {
    if (comparisons) {
        *comparisons = 0;
    }
    if (!arr && count > 0) {
        return false;
    }
    if (count <= 1) {
        return true;
    }

    Student *temp = (Student *)malloc(count * sizeof(Student));
    if (!temp) {
        return false;
    }

    bool ok = merge_sort_recursive(db, arr, temp, 0, count, field, order, comparisons);
    free(temp);
    return ok;
}
