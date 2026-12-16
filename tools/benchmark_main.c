/*
 * Standalone benchmark driver (Member E).
 *
 * It links against the project's core modules (document loader, tokenizer,
 * stopwords, document stats, inverted index) and measures:
 *   - index construction time
 *   - linear scan vs inverted-index query latency
 *   - memory estimate and per-query timings
 *
 * Build with build_benchmark.bat; run with:
 *   build\benchmark.exe --data data --stopwords stopwords.txt ^
 *                       --out results\benchmark_results.csv
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "benchmark.h"
#include "document.h"
#include "document_stats.h"
#include "index.h"
#include "stopwords.h"

static const char *option(int argc, char **argv, const char *name,
                          const char *fallback)
{
    int i;
    for (i = 1; i + 1 < argc; i++) {
        if (strcmp(argv[i], name) == 0) {
            return argv[i + 1];
        }
    }
    return fallback;
}

int main(int argc, char **argv)
{
    const char *data_path = option(argc, argv, "--data", "data");
    const char *stopword_path = option(argc, argv, "--stopwords", "stopwords.txt");
    const char *csv_path = option(argc, argv, "--out", "benchmark_results.csv");
    DocumentCollection *collection;
    StopwordList stopwords;
    InvertedIndex index;
    clock_t start;
    clock_t end;
    double build_ms;
    int ok;

    printf("=== E benchmark driver ===\n");
    printf("Data folder : %s\n", data_path);
    printf("Stopwords   : %s\n", stopword_path);
    printf("CSV output  : %s\n", csv_path);

    collection = load_collection(data_path);
    if (collection == NULL || collection->count == 0) {
        printf("Error: no documents loaded from '%s'.\n", data_path);
        free_collection(collection);
        return 1;
    }
    printf("Loaded %d documents.\n", collection->count);

    memset(&stopwords, 0, sizeof(stopwords));
    if (!stopwords_load(stopword_path, &stopwords)) {
        printf("Warning: could not load %s; benchmarking without stopword "
               "filtering.\n", stopword_path);
        stopwords.count = 0;
    } else {
        printf("Loaded %d stopwords.\n", stopwords.count);
    }

    if (!document_stats_process_collection(collection, &stopwords)) {
        printf("Warning: document statistics failed.\n");
    }
    printf("Corpus terms (stopword-filtered): %ld\n", collection->total_terms);

    index_init(&index);
    printf("Building inverted index...\n");
    start = clock();
    if (!index_build(&index, collection)) {
        printf("Error: index_build failed.\n");
        free_collection(collection);
        return 1;
    }
    end = clock();
    build_ms = 1000.0 * (double)(end - start) / (double)CLOCKS_PER_SEC;
    printf("Index built in %.2f ms: %d terms, %d postings.\n",
           build_ms, index.term_count, index.posting_count);

    ok = benchmark_run(collection, &index, &stopwords, build_ms, csv_path);

    index_free(&index);
    free_collection(collection);
    return ok ? 0 : 1;
}
