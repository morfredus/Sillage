/* SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial */
/* A host in C: one handle, one function, JSON in and out. */
#include <stdio.h>

#include "sillage.h"

static void ask(sillage_engine* engine, const char* request) {
    char* answer = sillage_call(engine, request);
    if (answer != NULL) puts(answer);
    sillage_free_string(answer);
}

int main(void) {
    sillage_engine* engine = sillage_create(NULL);
    if (engine == NULL) return 1;
    ask(engine, "{\"v\":1,\"op\":\"load\",\"dataset\":{\"count\":2,\"dictionaries\":{\"camera\":[\"Cam A\"]},"
                "\"columns\":{\"camera\":[0,0],\"iso\":[100,800]}}}");
    ask(engine, "{\"v\":1,\"op\":\"histogram\",\"dim\":\"iso\"}");
    sillage_destroy(engine);
    return 0;
}
