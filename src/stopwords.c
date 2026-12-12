#include "stopwords.h"
#include <stdio.h>
#include <string.h>

int stopwords_load(const char *filename, StopwordList *list){
    FILE *file;
    char line[128];
    char word[MAX_STOPWORD_LENGTH + 1];
    // Initialize the stopword list
    list->count = 0;
    // Open the stopwords file for reading
    file = fopen(filename, "r");
    if (file == NULL) return 0;

    while (fgets(line, sizeof line, file) != NULL) {
        if (sscanf(line, "%31s", word) == 1) {
            if (word[0] != '#') {
                if (list->count == MAX_STOPWORDS) {
                    fclose(file);
                    return 0;
                }
                strcpy(list->words[list->count], word);
                list->count++;
            }
        }
    }
    fclose(file);
    return 1;
}
int stopwords_contains(const StopwordList *list, const char *word){
    int i;
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->words[i], word) == 0) {
            return 1;
        }
    }
    return 0;
}
