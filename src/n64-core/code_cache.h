/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef N64_CODE_CACHE_H
#define N64_CODE_CACHE_H
#include <stddef.h>

/* Memory that code can be written to and run from, or NULL: then only the interpreter works. `how` says
 * where it is from, or why there is none. marker: a file for the test on HEN (rec_cache.h), or NULL. */
void *code_cache_open(size_t *bytes, const char *marker, char *how, size_t n);
void code_cache_close(void);

#endif
