#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"
#include "tokenizer.h"

static char *copy_string(const char *source)
{
    size_t length;
    char *copy;

    length = strlen(source);
    copy = (char *)malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }

    strcpy(copy, source);
    return copy;
}
//find a term that can be updated
static Term *find_term_mutable(InvertedIndex *index, const char *word)
{
    Term *current = index->terms;

    while (current != NULL) {
        if (strcmp(current->word, word) == 0) {
            return current;
        }
        current = current->next;
    }

    return NULL;
}
//initialize an empty index
void index_init(InvertedIndex *index)
{
    if (index == NULL) {
        return;
    }

    index->terms = NULL;
    index->term_count = 0;
    index->posting_count = 0;
    index->total_terms = 0;
}
//free all memory used by the index
void index_free(InvertedIndex *index)
{
    Term *term;
    Term *next_term;

    if (index == NULL) {
        return;
    }

    term = index->terms;
    while (term != NULL) {
        Posting *posting = term->postings;
        Posting *next_posting;

        while (posting != NULL) {
            next_posting = posting->next;
            free(posting);
            posting = next_posting;
        }

        next_term = term->next;
        free(term->word);
        free(term);
        term = next_term;
    }

    index_init(index);
}
//add one word occurrence to the index
static int add_occurrence(InvertedIndex *index, const char *word, int doc_id)
{
    Term *term = find_term_mutable(index, word);
    Posting *posting;

    if (term != NULL) {
        posting = term->postings;
        while (posting != NULL) {
            if (posting->doc_id == doc_id) {
                posting->term_frequency++;
                index->total_terms++;
                return 1;
            }
            posting = posting->next;
        }

        posting = (Posting *)malloc(sizeof(Posting));
        if (posting == NULL) {
            return 0;
        }
        posting->doc_id = doc_id;
        posting->term_frequency = 1;
        posting->next = NULL;

        if (term->postings == NULL) {
            term->postings = posting;
        } else {
            Posting *last = term->postings;
            while (last->next != NULL) {
                last = last->next;
            }
            last->next = posting;
        }

        term->document_frequency++;
        index->posting_count++;
        index->total_terms++;
        return 1;
    }

    term = (Term *)malloc(sizeof(Term));
    if (term == NULL) {
        return 0;
    }

    term->word = copy_string(word);
    if (term->word == NULL) {
        free(term);
        return 0;
    }

    posting = (Posting *)malloc(sizeof(Posting));
    if (posting == NULL) {
        free(term->word);
        free(term);
        return 0;
    }

    posting->doc_id = doc_id;
    posting->term_frequency = 1;
    posting->next = NULL;

    term->document_frequency = 1;
    term->postings = posting;
    term->next = NULL;

    if (index->terms == NULL) {
        index->terms = term;
    } else {
        Term *last = index->terms;
        while (last->next != NULL) {
            last = last->next;
        }
        last->next = term;
    }

    index->term_count++;
    index->posting_count++;
    index->total_terms++;
    return 1;
}
//build the index from all documents
int index_build(InvertedIndex *index, const DocumentCollection *collection)
{
    int document_number;

    if (index == NULL || collection == NULL) {
        return 0;
    }
    if (collection->count > 0 && collection->docs == NULL) {
        return 0;
    }

    index_free(index);

    for (document_number = 0; document_number < collection->count;
         document_number++) {
        const Document *document = &collection->docs[document_number];
        int position = 0;
        char word[MAX_WORD_LENGTH];

        if (document->text == NULL) {
            continue;
        }

        while (tokenizer_next(document->text, &position, word,
                              MAX_WORD_LENGTH)) {
            if (!add_occurrence(index, word, document->doc_id)) {
                index_free(index);
                return 0;
            }
        }
    }

    return 1;
}
//find a word in the index
const Term *index_find_term(const InvertedIndex *index, const char *word)
{
    const Term *current;

    if (index == NULL || word == NULL) {
        return NULL;
    }

    current = index->terms;
    while (current != NULL) {
        if (strcmp(current->word, word) == 0) {
            return current;
        }
        current = current->next;
    }

    return NULL;
}
//print index statistics
void index_print_stats(const InvertedIndex *index)
{
    if (index == NULL) {
        printf("Index is not available.\n");
        return;
    }

    printf("--- Index Statistics ---\n");
    printf("Unique terms: %d\n", index->term_count);
    printf("Posting entries: %d\n", index->posting_count);
    printf("Total term occurrences: %ld\n", index->total_terms);
}