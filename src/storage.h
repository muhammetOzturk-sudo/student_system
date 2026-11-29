#ifndef STORAGE_H
#define STORAGE_H

#include "../include/models.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    size_t total_lines;
    size_t imported_count;
    size_t rejected_count;
    size_t duplicate_id_count;
    size_t malformed_line_count;
} CsvImportSummary;

/* Full database persistence & recovery */
bool save_database(const Database *db, const char *filepath);
bool load_database(Database *db, const char *filepath, bool *out_loaded_from_existing);
bool check_unsaved_changes_warning(const Database *db);
void free_database_resources(Database *db);

/* Bulk CSV student import */
bool import_students_from_csv(Database *db, const char *csv_filepath, CsvImportSummary *out_summary);

#endif /* STORAGE_H */
