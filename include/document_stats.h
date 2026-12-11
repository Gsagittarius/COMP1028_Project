#ifndef DOCUMENT_STATS_H
#define DOCUMENT_STATS_H

#include "document.h"
#include "stopwords.h"
// Structure to hold word frequency information
typedef struct {
    char *word;
    int frequency;
} WordFrequency;
// Structure to hold document statistics
typedef struct {
    int total_tokens;   
    int indexed_tokens; 
    int unique_words;  
    WordFrequency *frequencies;
} DocumentStats;
// Function declarations for document statistics operations
int document_stats_build(const char *text,const StopwordList *stopwords, DocumentStats *stats);
void document_stats_free(DocumentStats *stats);
// Function declarations for processing document collections
int document_stats_process_collection(DocumentCollection *collection, const StopwordList *stopwords);

#endif
