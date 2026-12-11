#ifndef STOPWORDS_H
#define STOPWORDS_H

#define MAX_STOPWORDS 100
#define MAX_STOPWORD_LENGTH 31

typedef struct {
    char words[MAX_STOPWORDS][MAX_STOPWORD_LENGTH + 1];
    int count;
} StopwordList;
// Function declarations for stopwords operations
int stopwords_load(const char *filename, StopwordList *list);
int stopwords_contains(const StopwordList *list, const char *word);

#endif
