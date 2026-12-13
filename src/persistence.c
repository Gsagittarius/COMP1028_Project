#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "persistence.h"
#include "tokenizer.h"

static char *copy_string(const char *source)
{
    size_t length = strlen(source);
    char *copy = (char *)malloc(length + 1);

    if (copy == NULL) {
        return NULL;
    }

    strcpy(copy, source);
    return copy;
}

static Term *find_term(InvertedIndex *index, const char *word)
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
//save the index to a text file
int index_save(const InvertedIndex *index, const char *filename)
{
    FILE *file;
    const Term *term;
    int success = 1;

    if (index == NULL || filename == NULL) {
        return 0;
    }

    file = fopen(filename, "w");
    if (file == NULL) {
        return 0;
    }

    if (fprintf(file, "INDEX_TEXT_V1\n%d %d %ld\n",
                index->term_count, index->posting_count,
                index->total_terms) < 0) {
        success = 0;
    }

    term = index->terms;
    while (success && term != NULL) {
        const Posting *posting = term->postings;

        if (fprintf(file, "%s %d", term->word,
                    term->document_frequency) < 0) {
            success = 0;
            break;
        }

        while (posting != NULL) {
            if (fprintf(file, " %d %d", posting->doc_id,
                        posting->term_frequency) < 0) {
                success = 0;
                break;
            }
            posting = posting->next;
        }

        if (success && fputc('\n', file) == EOF) {
            success = 0;
        }
        term = term->next;
    }

    if (fclose(file) != 0) {
        success = 0;
    }

    return success;
}
//load an index from a text file
int index_load(InvertedIndex *index, const char *filename)
{
    FILE *file;
    InvertedIndex loaded;
    char version[16];
    int expected_terms;
    int expected_postings;
    long expected_total;
    int actual_terms = 0;
    int actual_postings = 0;
    long actual_total = 0;
    int term_number;
    int success = 1;
    char extra[2];

    if (index == NULL || filename == NULL) {
        return 0;
    }

    file = fopen(filename, "r");
    if (file == NULL) {
        return 0;
    }
//build the loaded index separately first
    index_init(&loaded);

    if (fscanf(file, "%15s", version) != 1 ||
        strcmp(version, "INDEX_TEXT_V1") != 0 ||
        fscanf(file, "%d %d %ld", &expected_terms,
               &expected_postings, &expected_total) != 3 ||
        expected_terms < 0 || expected_postings < 0 ||
        expected_total < 0) {
        success = 0;
    }

    for (term_number = 0; success && term_number < expected_terms;
         term_number++) {
        char word[MAX_WORD_LENGTH];
        int expected_df;
        int posting_number;
        Term *term;
        Posting *last_posting = NULL;

        if (fscanf(file, "%99s %d", word, &expected_df) != 2 ||
            expected_df <= 0 ||
            expected_df > expected_postings - actual_postings ||
            find_term(&loaded, word) != NULL) {
            success = 0;
            break;
        }

        term = (Term *)malloc(sizeof(Term));
        if (term == NULL) {
            success = 0;
            break;
        }
        term->word = copy_string(word);
        if (term->word == NULL) {
            free(term);
            success = 0;
            break;
        }

        term->document_frequency = expected_df;
        term->postings = NULL;
        term->next = NULL;

        if (loaded.terms == NULL) {
            loaded.terms = term;
        } else {
            Term *last_term = loaded.terms;
            while (last_term->next != NULL) {
                last_term = last_term->next;
            }
            last_term->next = term;
        }

        for (posting_number = 0; posting_number < expected_df;
             posting_number++) {
            int doc_id;
            int term_frequency;
            Posting *posting;
            Posting *current;

            if (fscanf(file, "%d %d", &doc_id, &term_frequency) != 2 ||
                doc_id <= 0 || term_frequency <= 0) {
                success = 0;
                break;
            }

            current = term->postings;
            while (current != NULL) {
                if (current->doc_id == doc_id) {
                    success = 0;
                    break;
                }
                current = current->next;
            }
            if (!success) {
                break;
            }

            posting = (Posting *)malloc(sizeof(Posting));
            if (posting == NULL) {
                success = 0;
                break;
            }
            posting->doc_id = doc_id;
            posting->term_frequency = term_frequency;
            posting->next = NULL;

            if (term->postings == NULL) {
                term->postings = posting;
            } else {
                last_posting->next = posting;
            }
            last_posting = posting;

            actual_postings++;
            actual_total += term_frequency;
        }

        if (success) {
            actual_terms++;
        }
    }
//check that the loaded counts match the file header
    if (success &&
        (actual_terms != expected_terms ||
         actual_postings != expected_postings ||
         actual_total != expected_total)) {
        success = 0;
    }

    if (success && fscanf(file, "%1s", extra) != EOF) {
        success = 0;
    }
    if (ferror(file)) {
        success = 0;
    }
    if (fclose(file) != 0) {
        success = 0;
    }
//free temporary data if loading failed
    if (!success) {
        index_free(&loaded);
        return 0;
    }
//restore the loaded index counts
    loaded.term_count = actual_terms;
    loaded.posting_count = actual_postings;
    loaded.total_terms = actual_total;
//replace the current index with the loaded index
    index_free(index);
    *index = loaded;
    return 1;
}