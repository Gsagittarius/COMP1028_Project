#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include "index.h"

int index_save(const InvertedIndex *index, const char *filename);
int index_load(InvertedIndex *index, const char *filename);

#endif