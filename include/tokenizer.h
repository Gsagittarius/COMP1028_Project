#ifndef TOKENIZER_H
#define TOKENIZER_H

#define MAX_WORD_LENGTH 100

// Function declaration for tokenizer_next
int tokenizer_next(const char *text, int *position, char word[], int word_size);

#endif
