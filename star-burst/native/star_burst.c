#include "../../singularity-vector/native/vector_plugin.h"
#include <foundation/runtime.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern int32_t star_burst_draw(const fdn_string *document);

static char *given;

/* Keeps the document or the problem that a run made. */
void star_burst_give(const fdn_string *value)
{
    free(given);
    given = strndup(value->data ? value->data : "", value->length);
}

void star_burst_release(void *memory) { free(memory); }

int32_t star_burst_run(const void *window, void *problem)
{
    const vector_plugin_host *host = window;
    char **error = problem;
    char *json = host->document_json();
    fdn_string document = fdn_string_static(json ? json : "", json ? strlen(json) : 0);
    int32_t drawn = star_burst_draw(&document);
    free(json);
    char *text = given;
    given = NULL;
    if (drawn < 0) {
        *error = text;
        return 0;
    }
    if (drawn > 0) {
        host->set_document_json(text);
        host->message("Star Burst added");
    }
    free(text);
    return 1;
}
