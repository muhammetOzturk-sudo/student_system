#ifndef MODELS_H
#define MODELS_H

#include <stddef.h>
#include <stdbool.h>

/* Alan uzunluk sınırları */
#define MAX_ID_LEN          20
#define MAX_NAME_LEN        100
#define MAX_DEPT_LEN        64
#define MAX_EMAIL_LEN       100
#define MAX_COURSE_CODE_LEN 20
#define MAX_COURSE_NAME_LEN 100
#define MAX_SEMESTER_LEN    20
#define MAX_GRADE_LEN       4

/* Girilmemiş not -1 şeklinde kaydedilecek*/
#define MARK_MISSING        (-1.0)

/* Sistem sabitleri */
#define DEFAULT_MAX_CREDITS 30
#define MIN_STUDY_YEAR      1
#define MAX_STUDY_YEAR      6
#define INITIAL_CAPACITY    16

typedef enum {
    STUDENT_INACTIVE = 0,
    STUDENT_ACTIVE   = 1
} StudentStatus;

typedef enum {
    ENROLL_ENROLLED  = 0,  /* Aktif kayıtlı */
    ENROLL_WITHDRAWN = 1,  /* Dersten çekildi */
    ENROLL_COMPLETED = 2   /* Tüm notlar girildi */
} EnrollmentStatus;

typedef enum {
    GRADE_INCOMPLETE = 0,  /* Eksik not var (I) */
    GRADE_GRADED     = 1,  /* Harf notu verildi */
    GRADE_WITHDRAWN  = 2   /* Çekildi (W) */
} GradeStatus;

/* 1. Öğrenci */
typedef struct {
    char id[MAX_ID_LEN];
    char full_name[MAX_NAME_LEN];
    char department[MAX_DEPT_LEN];
    int year_of_study;
    char email[MAX_EMAIL_LEN];
    StudentStatus status;
} Student;

/* 2. Ders */
typedef struct {
    char code[MAX_COURSE_CODE_LEN];
    char name[MAX_COURSE_NAME_LEN];
    int credits;
    int capacity;
    double weight_assignment;
    double weight_midterm;
    double weight_final;
} Course;

/* 3. Ders Kaydı (Öğrenci ve Ders arasındaki ilişki) */
typedef struct {
    char student_id[MAX_ID_LEN];
    char course_code[MAX_COURSE_CODE_LEN];
    char semester[MAX_SEMESTER_LEN];
    EnrollmentStatus status;

    double mark_assignment;  /* 0-100 veya MARK_MISSING (-1.0) */
    double mark_midterm;     /* 0-100 veya MARK_MISSING (-1.0) */
    double mark_final;       /* 0-100 veya MARK_MISSING (-1.0) */

    double final_score;
    char letter_grade[MAX_GRADE_LEN];
    double grade_points;
    GradeStatus grade_status;
} Enrollment;

/* Ana Veritabanı Structure */
typedef struct {
    Student *students;
    size_t student_count;
    size_t student_capacity;

    Course *courses;
    size_t course_count;
    size_t course_capacity;

    Enrollment *enrollments;
    size_t enrollment_count;
    size_t enrollment_capacity;

    /* Binary Search için ID'ye göre sıralı indeks */
    size_t *student_id_index;
    size_t index_capacity;
    bool index_valid;

    int max_credits_per_semester;
    bool has_unsaved_changes;
} Database;

#endif /* MODELS_H */
