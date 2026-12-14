#include "benchmark.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "tokenizer.h"

#define BENCHMARK_MAX_QUERIES 20
#define BENCHMARK_MAX_QUERY_TERMS 8

typedef struct {
    char text[256];
    int kind; /* 0 = common, 1 = rare, 2 = multi-term */
} BenchmarkQuery;

static int compare_term_frequency_desc(const void *left, const void *right)
{
    const Term *a = *(const Term *const *)left;
    const Term *b = *(const Term *const *)right;

    if (a->document_frequency != b->document_frequency) {
        return a->document_frequency < b->document_frequency ? 1 : -1;
    }
    return strcmp(a->word, b->word);
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left;
    double b = *(const double *)right;

    if (a < b) {
        return -1;
    }
    if (a > b) {
        return 1;
    }
    return 0;
}

static const char *kind_name(int kind)
{
    switch (kind) {
    case 0:
        return "common";
    case 1:
        return "rare";
    default:
        return "multi";
    }
}

static int build_queries(const InvertedIndex *index,
                         const StopwordList *stopwords,
                         BenchmarkQuery queries[BENCHMARK_MAX_QUERIES])
{
    const Term **terms;
    const Term *term;
    int term_count = 0;
    int count = 0;
    int common;
    int i;

    if (index->term_count <= 0) {
        return 0;
    }

    terms = (const Term **)malloc((size_t)index->term_count * sizeof(*terms));
    if (terms == NULL) {
        return 0;
    }

    for (term = index->terms; term != NULL; term = term->next) {
        if (strlen(term->word) < 2) {
            continue;
        }
        if (stopwords != NULL && stopwords_contains(stopwords, term->word)) {
            continue;
        }
        terms[term_count++] = term;
    }
    if (term_count == 0) {
        free(terms);
        return 0;
    }
    qsort(terms, (size_t)term_count, sizeof(*terms),
          compare_term_frequency_desc);

    common = term_count < 5 ? term_count : 5;
    for (i = 0; i < common && count < BENCHMARK_MAX_QUERIES; i++) {
        snprintf(queries[count].text, sizeof(queries[count].text), "%s",
                 terms[i]->word);
        queries[count].kind = 0;
        count++;
    }

    /* Rarest terms: walk from the end of the frequency-sorted array, but do
       not repeat anything already used as a common term. */
    for (i = term_count - 1;
         i >= common && count < BENCHMARK_MAX_QUERIES && i >= term_count - 5;
         i--) {
        snprintf(queries[count].text, sizeof(queries[count].text), "%s",
                 terms[i]->word);
        queries[count].kind = 1;
        count++;
    }

    /* Multi-term queries: adjacent pairs of common terms. */
    for (i = 0; i + 1 < common && count < BENCHMARK_MAX_QUERIES; i++) {
        snprintf(queries[count].text, sizeof(queries[count].text), "%s %s",
                 terms[i]->word, terms[i + 1]->word);
        queries[count].kind = 2;
        count++;
    }

    free(terms);
    return count;
}

static int baseline_once(const DocumentCollection *collection,
                         const StopwordList *stopwords,
                         const char *query,
                         double *scores,
                         int max_doc_id)
{
    char query_terms[BENCHMARK_MAX_QUERY_TERMS][MAX_WORD_LENGTH];
    int query_term_count = 0;
    int position = 0;
    int i;
    char word[MAX_WORD_LENGTH];
    int matched = 0;

    memset(scores, 0, ((size_t)max_doc_id + 1) * sizeof(double));

    while (tokenizer_next(query, &position, word, MAX_WORD_LENGTH)) {
        if (stopwords != NULL && stopwords_contains(stopwords, word)) {
            continue;
        }
        if (query_term_count >= BENCHMARK_MAX_QUERY_TERMS) {
            break;
        }
        snprintf(query_terms[query_term_count], MAX_WORD_LENGTH, "%s", word);
        query_term_count++;
    }
    if (query_term_count == 0) {
        return 0;
    }

    for (i = 0; i < collection->count; i++) {
        const Document *document = &collection->docs[i];
        int document_position = 0;
        int hit = 0;

        if (document->text == NULL || document->doc_id > max_doc_id) {
            continue;
        }

        while (tokenizer_next(document->text, &document_position, word,
                              MAX_WORD_LENGTH)) {
            int k;
            for (k = 0; k < query_term_count; k++) {
                if (strcmp(word, query_terms[k]) == 0) {
                    scores[document->doc_id] += 1.0;
                    hit = 1;
                    break;
                }
            }
        }
        if (hit) {
            matched++;
        }
    }

    return matched;
}

static int index_once(const InvertedIndex *index,
                      const StopwordList *stopwords,
                      const char *query,
                      double *scores,
                      int max_doc_id)
{
    int position = 0;
    char word[MAX_WORD_LENGTH];
    int matched = 0;
    int i;

    memset(scores, 0, ((size_t)max_doc_id + 1) * sizeof(double));

    while (tokenizer_next(query, &position, word, MAX_WORD_LENGTH)) {
        const Term *term;
        const Posting *posting;

        if (stopwords != NULL && stopwords_contains(stopwords, word)) {
            continue;
        }

        term = index_find_term(index, word);
        if (term == NULL) {
            continue;
        }

        for (posting = term->postings; posting != NULL;
             posting = posting->next) {
            if (posting->doc_id <= max_doc_id) {
                scores[posting->doc_id] += (double)posting->term_frequency;
            }
        }
    }

    for (i = 0; i < max_doc_id + 1; i++) {
        if (scores[i] > 0.0) {
            matched++;
        }
    }
    return matched;
}

static double measure_baseline(const DocumentCollection *collection,
                               const StopwordList *stopwords,
                               const char *query,
                               double *scores,
                               int max_doc_id,
                               int repeats,
                               int *matched_out)
{
    clock_t start;
    clock_t end;
    int i;
    int matched = 0;

    start = clock();
    for (i = 0; i < repeats; i++) {
        matched = baseline_once(collection, stopwords, query, scores,
                                max_doc_id);
    }
    end = clock();

    *matched_out = matched;
    return 1000.0 * (double)(end - start) / (double)CLOCKS_PER_SEC /
           (double)repeats;
}

static double measure_index(const InvertedIndex *index,
                            const StopwordList *stopwords,
                            const char *query,
                            double *scores,
                            int max_doc_id,
                            int repeats,
                            int *matched_out)
{
    clock_t start;
    clock_t end;
    int i;
    int matched = 0;

    start = clock();
    for (i = 0; i < repeats; i++) {
        matched = index_once(index, stopwords, query, scores, max_doc_id);
    }
    end = clock();

    *matched_out = matched;
    return 1000.0 * (double)(end - start) / (double)CLOCKS_PER_SEC /
           (double)repeats;
}

static double average(const double *values, int count)
{
    double sum = 0.0;
    int i;

    for (i = 0; i < count; i++) {
        sum += values[i];
    }
    return count > 0 ? sum / (double)count : 0.0;
}

static double percentile(const double *values, int count, double fraction)
{
    double *copy;
    double result;
    int index;

    if (count <= 0) {
        return 0.0;
    }
    copy = (double *)malloc((size_t)count * sizeof(double));
    if (copy == NULL) {
        return 0.0;
    }
    memcpy(copy, values, (size_t)count * sizeof(double));
    qsort(copy, (size_t)count, sizeof(double), compare_double);

    index = (int)(fraction * (double)count);
    if (index >= count) {
        index = count - 1;
    }
    if (index < 0) {
        index = 0;
    }
    result = copy[index];
    free(copy);
    return result;
}

static size_t estimate_index_memory(const InvertedIndex *index)
{
    const Term *term;
    size_t bytes;

    bytes = sizeof(InvertedIndex);
    bytes += (size_t)index->term_count * sizeof(Term);
    bytes += (size_t)index->posting_count * sizeof(Posting);
    for (term = index->terms; term != NULL; term = term->next) {
        bytes += strlen(term->word) + 1;
    }
    return bytes;
}

int benchmark_run(const DocumentCollection *collection,
                  const InvertedIndex *index,
                  const StopwordList *stopwords,
                  double index_build_ms,
                  const char *csv_path)
{
    BenchmarkQuery queries[BENCHMARK_MAX_QUERIES];
    double *baseline_times;
    double *index_times;
    int *baseline_matches;
    int *index_matches;
    double *scores;
    int query_count;
    int max_doc_id = 0;
    int baseline_repeats;
    int index_repeats;
    int i;
    FILE *csv;
    double baseline_avg;
    double index_avg;
    double baseline_p95;
    double index_p95;
    double baseline_max;
    double index_max;
    double speedup;
    double throughput;

    if (collection == NULL || index == NULL || collection->count == 0) {
        printf("Benchmark needs a loaded collection and a built index.\n");
        return 0;
    }
    if (index->term_count == 0) {
        printf("Benchmark: the index is empty.\n");
        return 0;
    }

    query_count = build_queries(index, stopwords, queries);
    if (query_count == 0) {
        printf("Benchmark: could not build any queries.\n");
        return 0;
    }

    for (i = 0; i < collection->count; i++) {
        if (collection->docs[i].doc_id > max_doc_id) {
            max_doc_id = collection->docs[i].doc_id;
        }
    }
    if (max_doc_id <= 0) {
        printf("Benchmark: invalid document IDs.\n");
        return 0;
    }

    scores = (double *)calloc((size_t)max_doc_id + 1, sizeof(double));
    baseline_times = (double *)malloc((size_t)query_count * sizeof(double));
    index_times = (double *)malloc((size_t)query_count * sizeof(double));
    baseline_matches = (int *)malloc((size_t)query_count * sizeof(int));
    index_matches = (int *)malloc((size_t)query_count * sizeof(int));
    if (scores == NULL || baseline_times == NULL || index_times == NULL ||
        baseline_matches == NULL || index_matches == NULL) {
        printf("Benchmark: out of memory.\n");
        free(scores);
        free(baseline_times);
        free(index_times);
        free(baseline_matches);
        free(index_matches);
        return 0;
    }

    baseline_repeats = collection->total_terms > 200000 ? 1 : 3;
    index_repeats = index->term_count > 20000 ? 20 : 100;

    printf("\n=== Benchmark: linear scan vs inverted index ===\n");
    printf("Documents: %d, indexed terms: %d, postings: %d\n",
           collection->count, index->term_count, index->posting_count);
    if (index_build_ms > 0.0) {
        printf("Index build time (measured in this run): %.2f ms\n",
               index_build_ms);
    } else {
        printf("Index build time: n/a (index was loaded from disk)\n");
    }
    printf("Queries: %d (5 common + up to 5 rare + up to 5 multi-term)\n",
           query_count);
    printf("Measuring (baseline repeats=%d, index repeats=%d)...\n",
           baseline_repeats, index_repeats);

    for (i = 0; i < query_count; i++) {
        baseline_times[i] = measure_baseline(
            collection, stopwords, queries[i].text, scores, max_doc_id,
            baseline_repeats, &baseline_matches[i]);
        index_times[i] = measure_index(
            index, stopwords, queries[i].text, scores, max_doc_id,
            index_repeats, &index_matches[i]);

        if (baseline_matches[i] != index_matches[i]) {
            printf("Warning: query '%s' matched %d docs by scan but %d by index.\n",
                   queries[i].text, baseline_matches[i], index_matches[i]);
        }
    }

    baseline_avg = average(baseline_times, query_count);
    index_avg = average(index_times, query_count);
    baseline_p95 = percentile(baseline_times, query_count, 0.95);
    index_p95 = percentile(index_times, query_count, 0.95);
    baseline_max = percentile(baseline_times, query_count, 1.0);
    index_max = percentile(index_times, query_count, 1.0);
    speedup = index_avg > 0.0 ? baseline_avg / index_avg : 0.0;
    throughput = index_avg > 0.0 ? 1000.0 / index_avg : 0.0;

    printf("\n%-14s %12s %12s %12s %16s\n", "Method", "Avg (ms)",
           "P95 (ms)", "Max (ms)", "Throughput (q/s)");
    printf("%-14s %12.4f %12.4f %12.4f %16.1f\n", "Linear scan",
           baseline_avg, baseline_p95, baseline_max,
           baseline_avg > 0.0 ? 1000.0 / baseline_avg : 0.0);
    printf("%-14s %12.4f %12.4f %12.4f %16.1f\n", "Index search",
           index_avg, index_p95, index_max, throughput);
    printf("Speed-up (average): %.2fx\n", speedup);
    printf("Estimated index memory: %.1f KB\n",
           (double)estimate_index_memory(index) / 1024.0);

    printf("\nPer-query timings (ms):\n");
    printf("%-4s %-24s %-8s %12s %12s\n", "ID", "Query", "Type",
           "Linear", "Index");
    for (i = 0; i < query_count; i++) {
        printf("%-4d %-24s %-8s %12.4f %12.4f\n", i + 1, queries[i].text,
               kind_name(queries[i].kind), baseline_times[i],
               index_times[i]);
    }

    if (csv_path != NULL) {
        csv = fopen(csv_path, "w");
        if (csv == NULL) {
            printf("Warning: could not write %s\n", csv_path);
        } else {
            fprintf(csv, "query_id,query,kind,method,avg_ms,matched_docs\n");
            for (i = 0; i < query_count; i++) {
                fprintf(csv, "%d,\"%s\",%s,linear,%.4f,%d\n", i + 1,
                        queries[i].text, kind_name(queries[i].kind),
                        baseline_times[i], baseline_matches[i]);
                fprintf(csv, "%d,\"%s\",%s,index,%.4f,%d\n", i + 1,
                        queries[i].text, kind_name(queries[i].kind),
                        index_times[i], index_matches[i]);
            }
            fclose(csv);
        }
    }

    free(scores);
    free(baseline_times);
    free(index_times);
    free(baseline_matches);
    free(index_matches);
    return 1;
}
