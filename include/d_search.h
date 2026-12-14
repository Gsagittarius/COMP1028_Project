#ifndef SEARCH_H
#define SEARCH_H

#include <stddef.h>
#include <stdio.h>

/*
 * This header knows nothing about the index, the tokenizer or the document
 * collection. Any data source can drive the search by supplying callbacks.
 */

/* Limits used by the query structure and by the deduplication step. */
#define D_MAX_QUERY_TERMS   32
#define D_MAX_TERM_LENGTH   128

typedef enum {
    D_STATUS_OK = 0,
    D_STATUS_INVALID_ARGUMENT,
    D_STATUS_TOKENIZER_ERROR,
    D_STATUS_MEMORY_ERROR,
    D_STATUS_IO_ERROR,
    D_STATUS_LIMIT_EXCEEDED
} DStatus;

/* The posting view of this module. A data source converts to this shape. */
typedef struct DPosting {
    int    document_id;
    int    term_frequency;
    struct DPosting *next;
} DPosting;

/* A normalized query: a flat array of terms plus how many are used. */
typedef struct {
    char   terms[D_MAX_QUERY_TERMS][D_MAX_TERM_LENGTH];
    size_t count;
} DQuery;

typedef struct {
    int    document_id;
    double score;
    size_t matched_term_count;
} DSearchResult;

typedef struct {
    DSearchResult *items;
    size_t         count;
    size_t         capacity;
} DSearchResults;

/* 1. raw query string -> DQuery. Return 0 on failure. */
typedef int (*DTokenizerFn)(void *context, const char *raw_query, DQuery *query);

/* 2. term -> posting chain. Return NULL when the term is not indexed. */
typedef const DPosting *(*DIndexLookupFn)(void *context, const char *term);

/* 3. document id -> file name, used only when printing / saving. */
typedef const char *(*DDocumentNameFn)(void *context, int document_id);

/* Search one query, results sorted, cut to top_n (0 = keep all). */
DStatus d_search_run(const char *raw_query,
                     size_t top_n,
                     DTokenizerFn tokenizer,
                     void *tokenizer_context,
                     DIndexLookupFn lookup,
                     void *index_context,
                     DSearchResults *results);

void d_free_search_results(DSearchResults *results);
const char *d_status_string(DStatus status);

void d_print_results(FILE *output,
                     const DSearchResults *results,
                     DDocumentNameFn get_document_name,
                     void *document_context);

DStatus d_save_results_csv(const char *filename,
                           const DSearchResults *results,
                           DDocumentNameFn get_document_name,
                           void *document_context);

#endif
