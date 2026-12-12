#include "document_stats.h"
#include "tokenizer.h"

#include <stdlib.h>
#include <string.h>

void document_stats_free(DocumentStats *stats){
    int i;
    if (stats == NULL) return;
    for (i = 0; i < stats->unique_words; i++) {
        free(stats->frequencies[i].word);
    }
    free(stats->frequencies);

    stats->frequencies = NULL;
    stats->total_tokens = 0;
    stats->indexed_tokens = 0;
    stats->unique_words = 0;
}

int document_stats_build(const char *text, const StopwordList *stopwords, DocumentStats *stats){
    char word[MAX_WORD_LENGTH];
    int position;
    int token_count = 0;
    int i;
    int found;
    char *word_copy;

    if (stats == NULL) return 0;
    stats->total_tokens = 0;
    stats->indexed_tokens = 0;
    stats->unique_words = 0;
    stats->frequencies = NULL;

    // First pass to count total tokens
    position = 0;
    while (tokenizer_next(text, &position, word, MAX_WORD_LENGTH)) {
        token_count++;
    }
    stats->total_tokens = token_count;
    if (token_count == 0) return 1;
    stats->frequencies = (WordFrequency *)malloc((size_t)token_count * sizeof(WordFrequency));
    if (stats->frequencies == NULL) return 0;
    // Second pass to count word frequencies
    position = 0;
    while (tokenizer_next(text, &position, word, MAX_WORD_LENGTH)) {
        if (stopwords_contains(stopwords, word)) continue;
        stats->indexed_tokens++;

        found = 0;
        for (i = 0; i < stats->unique_words; i++) {
            if (strcmp(stats->frequencies[i].word, word) == 0) {
                stats->frequencies[i].frequency++;
                found = 1;
                break;
            }
        }

        if (!found) {
            word_copy = (char *)malloc(strlen(word) + 1);
            if (word_copy == NULL) {
                document_stats_free(stats);
                return 0;
            }
            strcpy(word_copy, word);
            stats->frequencies[stats->unique_words].word = word_copy;
            stats->frequencies[stats->unique_words].frequency = 1;
            stats->unique_words++;
        }
    }
    return 1;
}
// Function to process a collection of documents and update their statistics
int document_stats_process_collection(DocumentCollection *collection, const StopwordList *stopwords){
    int i;
    DocumentStats stats;
    Document *doc;

    if (collection == NULL) return 0;
    if (collection->count > 0 && collection->docs == NULL) return 0;
    collection->total_terms = 0;
    for (i = 0; i < collection->count; i++) {
        doc = &collection->docs[i];
        if (!document_stats_build(doc->text, stopwords, &stats)) return 0;
        doc->total_terms = stats.total_tokens;
        doc->unique_terms = stats.unique_words;
        collection->total_terms += doc->total_terms;
        document_stats_free(&stats);
    }
    return 1;
}
