#include "tokenizer.h"
#include <ctype.h>

int tokenizer_next(const char *text, int *position, char word[], int word_size){
    int i = 0;

    //Skip characters that are not letters or numbers.
    while (text[*position] != '\0' && !isalnum((unsigned char)text[*position])) {
        (*position)++;
    }
    if (text[*position] == '\0') return 0;
    // Read a sequence of letters or numbers.
    while (isalnum((unsigned char)text[*position])) {
        if (i < word_size - 1) {
            word[i] = (char)tolower((unsigned char)text[*position]);
            i++;
        }
        (*position)++;
    }
    word[i] = '\0';
    return 1;
}
