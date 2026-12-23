#define _GNU_SOURCE
#include "vector_plugin.h"
#include <dlfcn.h>
#include <foundation/runtime.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    vector_plugin_text *text[5];
    vector_plugin_run *run;
    vector_plugin_export *make;
    vector_plugin_free *release;
} plugin;

enum request { DOCUMENT_JSON, SET_DOCUMENT_JSON, SELECTION_IDS, RUN_ACTION, SELECT_IDS, MESSAGE };

extern void vector_host_call(int32_t request, const fdn_string *value);

static char *answer;

static void give(fdn_string *result, const char *value, size_t length)
{
    fdn_string source = fdn_string_static(value ? value : "", value ? length : 0);
    *result = foundation_runtime_string_copy(&source);
}

static char *plain(const fdn_string *value)
{
    char *text = strndup(value->data ? value->data : "", value->length);
    if (!text)
        abort();
    return text;
}

/* Keeps what the program answered to a request of the running plugin. */
void vector_host_answer(const fdn_string *value)
{
    free(answer);
    answer = plain(value);
}

static char *ask(enum request request, const char *value)
{
    fdn_string text = fdn_string_static(value ? value : "", value ? strlen(value) : 0);
    vector_host_call(request, &text);
    char *given = answer;
    answer = NULL;
    return given;
}

static void tell(enum request request, const char *value)
{
    free(ask(request, value));
}

static char *document_json(void) { return ask(DOCUMENT_JSON, NULL); }
static void set_document_json(const char *json) { tell(SET_DOCUMENT_JSON, json); }
static char *selection_ids(void) { return ask(SELECTION_IDS, NULL); }
static void run_action(const char *name) { tell(RUN_ACTION, name); }
static void select_ids(const char *ids) { tell(SELECT_IDS, ids); }
static void message(const char *text) { tell(MESSAGE, text); }

/* Loads the library of a plugin and gives 0 when it cannot be used. It stays loaded with the program. */
uint64_t vector_plugin_load(const fdn_string *path)
{
    static const char *const names[] = { "vector_command_id", "vector_command_title", "vector_exporter_id",
                                         "vector_exporter_title", "vector_exporter_suffix" };
    char *file = plain(path);
    void *library = dlopen(file, RTLD_NOW | RTLD_LOCAL);
    free(file);
    if (!library)
        return 0;
    plugin *p = calloc(1, sizeof *p);
    if (!p)
        abort();
    for (int i = 0; i < 5; i++)
        *(void **)&p->text[i] = dlsym(library, names[i]);
    *(void **)&p->run = dlsym(library, "vector_command_run");
    *(void **)&p->make = dlsym(library, "vector_exporter_export");
    *(void **)&p->release = dlsym(library, "vector_plugin_release");
    if (!p->release || (!p->run && !p->make)) {
        free(p);
        dlclose(library);
        return 0;
    }
    return (uint64_t)(uintptr_t)p;
}

int32_t vector_plugin_offers(uint64_t handle, int32_t kind)
{
    plugin *p = (plugin *)(uintptr_t)handle;
    if (kind == 0)
        return p->run && p->text[0] && p->text[1];
    return p->make && p->text[2] && p->text[3] && p->text[4];
}

void vector_plugin_describe(uint64_t handle, int32_t which, fdn_string *result)
{
    const char *value = ((plugin *)(uintptr_t)handle)->text[which]();
    give(result, value, value ? strlen(value) : 0);
}

int32_t vector_plugin_command(uint64_t handle, fdn_string *problem)
{
    static const vector_plugin_host host = { document_json, set_document_json, selection_ids,
                                             run_action,    select_ids,        message };
    plugin *p = (plugin *)(uintptr_t)handle;
    char *error = NULL;
    int32_t done = p->run(&host, &error);
    give(problem, error, error ? strlen(error) : 0);
    p->release(error);
    return done;
}

int32_t vector_plugin_exporter(uint64_t handle, const fdn_string *document, fdn_string *result, fdn_string *problem)
{
    plugin *p = (plugin *)(uintptr_t)handle;
    char *text = plain(document);
    char *data = NULL;
    char *error = NULL;
    size_t size = 0;
    int32_t done = p->make(text, &data, &size, &error);
    free(text);
    give(result, data, size);
    give(problem, error, error ? strlen(error) : 0);
    p->release(data);
    p->release(error);
    return done;
}
