#ifndef BRIDGE_H
#define BRIDGE_H

#include "d_search.h"
#include "document.h"
#include "index.h"
#include "stopwords.h"

/*
 * Adapter between part C and part D. D never sees this file: it only knows
 * the three callbacks, and anything else could supply them instead.
 */
typedef struct {
    const DocumentCollection *docs;
    const InvertedIndex      *index;
    const StopwordList       *stopwords;  /* optional; NULL disables filtering */
} Bridge;

/* Run one query through D's callback interface. */
DStatus bridge_search(Bridge *bridge,
                      const char *raw_query,
                      size_t top_n,
                      DSearchResults *results);

/* Callback 3 in public form, so main can hand it to d_print_results. */
const char *bridge_document_name(void *context, int document_id);

#endif
