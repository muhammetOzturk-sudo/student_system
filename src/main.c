#include "models.h"
#include "utils.h"

#include <stdio.h>

static void print_main_menu(const Database *db) {
    printf("\n=== Student Records & Academic Reporting System ===\n");
    printf("Students: %zu | Courses: %zu | Enrollments: %zu%s\n",
           db->student_count,
           db->course_count,
           db->enrollment_count,
           db->has_unsaved_changes ? " [UNSAVED]" : "");
    printf("1. Student Management (Person A)\n");
    printf("2. Course Catalog (Person A)\n");
    printf("3. Enrollment Management (Person B)\n");
    printf("4. Marks & Grading (Person B)\n");
    printf("5. Transcripts & Academic Reports (Person B)\n");
    printf("6. Search, Filter & Sort (Person A)\n");
    printf("7. Save / Load / CSV Import (Person A)\n");
    printf("0. Exit\n");
}

int main(void) {
    Database db;
    db_init(&db);

    int choice = -1;
    while (choice != 0) {
        print_main_menu(&db);
        if (!read_int("Select an option: ", &choice)) {
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
                printf("Module not connected yet.\n");
                break;
            case 0:
                if (db.has_unsaved_changes) {
                    char ans[16];
                    if (read_line("Unsaved changes exist. Exit anyway? (y/n): ", ans, sizeof(ans))) {
                        if (ans[0] != 'y' && ans[0] != 'Y') {
                            choice = -1;
                        }
                    }
                }
                break;
            default:
                printf("Unknown option.\n");
                break;
        }
    }

    db_free(&db);
    printf("Goodbye.\n");
    return 0;
}
