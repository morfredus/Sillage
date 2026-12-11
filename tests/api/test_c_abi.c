/* SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial */
/* A host written in C: the header must be valid C, and the engine must answer through it. */
#include <stdio.h>
#include <string.h>

#include "sillage.h"

int main(void) {
    int failures = 0;
    sillage_engine* e = sillage_create(NULL);
    if (e == NULL || sillage_abi_version() != 1) {
        fprintf(stderr, "create or abi version failed\n");
        return 1;
    }
    char* r = sillage_call(e, "{\"v\":1,\"id\":\"c\",\"op\":\"describe\"}");
    if (r == NULL || strstr(r, "\"ok\":true") == NULL || strstr(r, "\"id\":\"c\"") == NULL) {
        fprintf(stderr, "describe failed: %s\n", r ? r : "(null)");
        ++failures;
    }
    sillage_free_string(r);
    r = sillage_call(e, NULL);  /* a null request is an error response, not a crash */
    if (r == NULL || strstr(r, "\"ok\":false") == NULL) {
        fprintf(stderr, "null request not refused\n");
        ++failures;
    }
    sillage_free_string(r);
    sillage_destroy(e);
    return failures == 0 ? 0 : 1;
}
