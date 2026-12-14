#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "document.h"
#include "index.h"
#include "stopwords.h"

/*
 * Compare the cost of a linear scan over every document with a lookup in the
 * inverted index.  Results are written as CSV and summarised on stdout.
 *
 * index_build_ms may be 0 when the index was loaded from disk instead of being
 * built in this run.
 *
 * Returns 1 on success, 0 on failure.
 */
int benchmark_run(const DocumentCollection *collection,
                  const InvertedIndex *index,
                  const StopwordList *stopwords,
                  double index_build_ms,
                  const char *csv_path);

#endif
