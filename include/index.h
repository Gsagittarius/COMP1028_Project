#ifndef INDEX_H
#define INDEX_H

#include "document.h"
//a posting stores one document that contains a term
typedef struct Posting {
    int doc_id;
    int term_frequency;
    struct Posting *next;
} Posting;
//a term stores one unique word and its posting list
typedef struct Term {
    char *word;
    int document_frequency;
    Posting *postings;
    struct Term *next;
} Term;
//the complete inverted index stored as a linked list of terms
typedef struct {
    Term *terms;
    int term_count;
    int posting_count;
    long total_terms;
} InvertedIndex;
//set the index fields to their initial empty values
void index_init(InvertedIndex *index);
//build the index by reading tokens from each document
int index_build(InvertedIndex *index, const DocumentCollection *collection);
//find a normalized word whether return NULL
const Term *index_find_term(const InvertedIndex *index, const char *word);
//print the main index counts
void index_print_stats(const InvertedIndex *index);
//free all memory used by the index
void index_free(InvertedIndex *index);

#endif