#ifndef VECTOR_PLUGIN_H
#define VECTOR_PLUGIN_H

#include <stddef.h>

/* What a plugin can ask of the window it runs in. Texts are UTF-8. The caller frees what a function returns. */
typedef struct {
    char *(*document_json)(void);
    void (*set_document_json)(const char *json);
    /* One identifier per line. */
    char *(*selection_ids)(void);
    void (*run_action)(const char *name);
    /* One identifier per line. */
    void (*select_ids)(const char *ids);
    void (*message)(const char *text);
} vector_plugin_host;

/*
 * A command exports vector_command_id, vector_command_title and vector_command_run.
 * An exporter exports vector_exporter_id, vector_exporter_title, vector_exporter_suffix and vector_exporter_export.
 * Both export vector_plugin_release, which frees the memory they gave out.
 * Run and export return 0 on failure, with the problem in error.
 */
typedef const char *vector_plugin_text(void);
typedef int vector_plugin_run(const vector_plugin_host *host, char **error);
typedef int vector_plugin_export(const char *document_json, char **data, size_t *size, char **error);
typedef void vector_plugin_free(char *memory);

#endif
