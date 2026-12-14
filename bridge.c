#include "bridge.h"

#include <string.h>

#include "tokenizer.h"

/*
 * C's Posting and D's DPosting are deliberately different types (different
 * field names), so a lookup has to copy the chain. A fixed pool keeps that
 * allocation-free, and cleaning up is just resetting one counter.
 */
#define BRIDGE_POOL_SIZE 8192

static DPosting bridge_pool[BRIDGE_POOL_SIZE];
static size_t   bridge_pool_used;

static DPosting *pool_alloc(void)
{
    if (bridge_pool_used >= BRIDGE_POOL_SIZE) {
        return NULL;
    }
    return &bridge_pool[bridge_pool_used++];
}

/* Callback 1: tokenizer_next hands out one word, DQuery wants them all. */
static int bridge_tokenize(void *context, const char *raw_query, DQuery *query)
{
    const Bridge *bridge = (const Bridge *)context;
    char   word[MAX_WORD_LENGTH];
    int    position = 0;
    size_t length;

    if (raw_query == NULL || query == NULL) {
        return 0;
    }

    query->count = 0;

    while (query->count < D_MAX_QUERY_TERMS &&
           tokenizer_next(raw_query, &position, word, MAX_WORD_LENGTH)) {
        if (bridge != NULL && bridge->stopwords != NULL &&
            stopwords_contains(bridge->stopwords, word)) {
            continue;
        }
        length = strlen(word);
        if (length >= D_MAX_TERM_LENGTH) {
            length = D_MAX_TERM_LENGTH - 1;
        }
        memcpy(query->terms[query->count], word, length);
        query->terms[query->count][length] = '\0';
        query->count++;
    }

    return 1;
}

/* Callback 2: term -> posting chain, translated into D's field names. */
static const DPosting *bridge_lookup(void *context, const char *term)
{
    const Bridge  *bridge = (const Bridge *)context;
    const Term    *node;
    const Posting *posting;
    DPosting      *head = NULL;
    DPosting      *tail = NULL;

    if (bridge == NULL || term == NULL) {
        return NULL;
    }

    node = index_find_term(bridge->index, term);
    if (node == NULL) {
        return NULL;
    }

    for (posting = node->postings; posting != NULL; posting = posting->next) {
        DPosting *copy = pool_alloc();

        if (copy == NULL) {
            return NULL;   /* pool full: treat the term as missing */
        }
        copy->document_id    = posting->doc_id;
        copy->term_frequency = posting->term_frequency;
        copy->next           = NULL;

        if (tail == NULL) {
            head = copy;
        } else {
            tail->next = copy;
        }
        tail = copy;
    }

    return head;
}

/* Callback 3: document id -> file name. */
const char *bridge_document_name(void *context, int document_id)
{
    const Bridge *bridge = (const Bridge *)context;
    Document     *doc;

    if (bridge == NULL) {
        return "";
    }

    doc = get_document_by_id((DocumentCollection *)bridge->docs, document_id);
    return doc == NULL ? "" : doc->filename;
}

DStatus bridge_search(Bridge *bridge,
                      const char *raw_query,
                      size_t top_n,
                      DSearchResults *results)
{
    if (bridge == NULL || results == NULL) {
        return D_STATUS_INVALID_ARGUMENT;
    }

    /* Result items are plain values, so last query's copies are free to go. */
    bridge_pool_used = 0;

    return d_search_run(raw_query, top_n,
                        bridge_tokenize, bridge,
                        bridge_lookup, bridge,
                        results);
}
