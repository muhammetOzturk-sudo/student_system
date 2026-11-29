#ifndef SEARCH_SORT_H
#define SEARCH_SORT_H

#include "../include/models.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    SORT_BY_ID = 0,
    SORT_BY_NAME,
    SORT_BY_GPA
} SortField;

typedef enum {
    SORT_ASC = 0,
    SORT_DESC
} SortOrder;

typedef struct {
    bool use_department;
    char department[MAX_DEPT_LEN];

    bool use_year;
    int year_of_study;

    bool use_status;
    StudentStatus status;

    bool use_gpa_range;
    double min_gpa;
    double max_gpa;
} StudentFilter;

/* Search algorithms (from scratch) */
int linear_search_student_by_id(const Database *db, const char *id, size_t *comparisons);
bool rebuild_student_id_index(Database *db, size_t *comparisons);
int binary_search_student_by_id_indexed(Database *db, const char *id, size_t *comparisons);

/* Name search and filtering (supports combined criteria) */
size_t search_students_by_partial_name(const Database *db, const char *query,
                                       Student *out_results, size_t max_results);
size_t filter_students(const Database *db, const StudentFilter *filter,
                       Student *out_results, size_t max_results);

/* Sorting algorithms (from scratch) */
bool insertion_sort_students(const Database *db, Student *arr, size_t count,
                             SortField field, SortOrder order, size_t *comparisons);
bool merge_sort_students(const Database *db, Student *arr, size_t count,
                         SortField field, SortOrder order, size_t *comparisons);

#endif /* SEARCH_SORT_H */
