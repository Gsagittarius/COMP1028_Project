/*
 * Standalone retrieval evaluation driver (Member E).
 *
 * Ranks documents with the same term-frequency sum used by the search module,
 * but reads the postings directly from the inverted index.  This makes the
 * evaluation independent of the menu/UI and lets it run over Cranfield.
 *
 * Metrics: Precision@K, Recall@K (K = 5, 10, 20) and MRR.
 *
 * Usage:
 *   evaluation.exe --docs evaluation\cranfield_ready\docs ^
 *                  --queries evaluation\cranfield_ready\queries.txt ^
 *                  --qrels evaluation\cranfield_ready\qrels.txt ^
 *                  --stopwords stopwords.txt ^
 *                  --out results\evaluation_results.csv
 */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "document.h"
#include "index.h"
#include "stopwords.h"
#include "tokenizer.h"

#define MAX_QUERY_TERMS 16

typedef struct {
    int id;
    char *text;
} Query;

typedef struct {
    int query_id;
    int doc_id;
} Judgment;

typedef struct {
    int doc_id;
    double score;
} Ranked;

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

static char *copy_string(const char *text)
{
    size_t length = strlen(text);
    char *copy = (char *)malloc(length + 1);
    if (copy != NULL) {
        memcpy(copy, text, length + 1);
    }
    return copy;
}

static void trim(char *text)
{
    size_t length;
    char *start = text;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

static int load_queries(const char *path, Query **out_queries, int *out_count)
{
    FILE *file = fopen(path, "r");
    char line[2048];
    Query *queries = NULL;
    int count = 0;
    int capacity = 0;

    if (file == NULL) {
        printf("Cannot open queries file: %s\n", path);
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *tab;
        Query *new_queries;
        int id;

        trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        tab = strchr(line, '\t');
        if (tab == NULL) {
            continue;
        }
        *tab = '\0';
        id = atoi(line);
        if (id <= 0) {
            continue;
        }
        if (count == capacity) {
            capacity = capacity == 0 ? 256 : capacity * 2;
            new_queries = (Query *)realloc(
                queries, (size_t)capacity * sizeof(Query));
            if (new_queries == NULL) {
                fclose(file);
                free(queries);
                return 0;
            }
            queries = new_queries;
        }
        queries[count].id = id;
        queries[count].text = copy_string(tab + 1);
        if (queries[count].text == NULL) {
            fclose(file);
            free(queries);
            return 0;
        }
        count++;
    }

    fclose(file);
    *out_queries = queries;
    *out_count = count;
    return count > 0;
}

static int load_qrels(const char *path, Judgment **out_judgments, int *out_count)
{
    FILE *file = fopen(path, "r");
    char line[512];
    Judgment *judgments = NULL;
    int count = 0;
    int capacity = 0;

    if (file == NULL) {
        printf("Cannot open qrels file: %s\n", path);
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        int a;
        int b;
        int c;
        int d;
        int fields;
        int query_id;
        int doc_id;
        int relevance;
        Judgment *new_judgments;

        trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        fields = sscanf(line, "%d %d %d %d", &a, &b, &c, &d);
        if (fields == 4) {
            query_id = a;
            doc_id = c;
            relevance = d;
        } else if (fields == 3) {
            query_id = a;
            doc_id = b;
            relevance = c;
        } else {
            continue;
        }
        if (relevance <= 0 || query_id <= 0 || doc_id <= 0) {
            continue;
        }
        if (count == capacity) {
            capacity = capacity == 0 ? 512 : capacity * 2;
            new_judgments = (Judgment *)realloc(
                judgments, (size_t)capacity * sizeof(Judgment));
            if (new_judgments == NULL) {
                fclose(file);
                free(judgments);
                return 0;
            }
            judgments = new_judgments;
        }
        judgments[count].query_id = query_id;
        judgments[count].doc_id = doc_id;
        count++;
    }

    fclose(file);
    *out_judgments = judgments;
    *out_count = count;
    return count > 0;
}

static int external_doc_id(const char *filename)
{
    const char *cursor;
    int last_number = -1;
    int current = 0;
    int have_digits = 0;

    for (cursor = filename; *cursor != '\0'; cursor++) {
        if (*cursor >= '0' && *cursor <= '9') {
            current = current * 10 + (*cursor - '0');
            have_digits = 1;
        } else {
            if (have_digits) {
                last_number = current;
            }
            current = 0;
            have_digits = 0;
        }
    }
    if (have_digits) {
        last_number = current;
    }
    return last_number;
}

static int count_relevant(const Judgment *judgments, int judgment_count,
                          int query_id)
{
    int i;
    int count = 0;
    for (i = 0; i < judgment_count; i++) {
        if (judgments[i].query_id == query_id) {
            count++;
        }
    }
    return count;
}

static int is_relevant(const Judgment *judgments, int judgment_count,
                       int query_id, int doc_id)
{
    int i;
    for (i = 0; i < judgment_count; i++) {
        if (judgments[i].query_id == query_id &&
            judgments[i].doc_id == doc_id) {
            return 1;
        }
    }
    return 0;
}

static int compare_ranked(const void *left, const void *right)
{
    const Ranked *a = (const Ranked *)left;
    const Ranked *b = (const Ranked *)right;

    if (a->score > b->score) {
        return -1;
    }
    if (a->score < b->score) {
        return 1;
    }
    if (a->doc_id < b->doc_id) {
        return -1;
    }
    if (a->doc_id > b->doc_id) {
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *docs_path = option(argc, argv, "--docs", "evaluation/cranfield_ready/docs");
    const char *queries_path = option(argc, argv, "--queries", "evaluation/cranfield_ready/queries.txt");
    const char *qrels_path = option(argc, argv, "--qrels", "evaluation/cranfield_ready/qrels.txt");
    const char *stopword_path = option(argc, argv, "--stopwords", "stopwords.txt");
    const char *csv_path = option(argc, argv, "--out", "evaluation_results.csv");
    const char *scoring = option(argc, argv, "--scoring", "tfidf");
    int use_tfidf = strcmp(scoring, "tfidf") == 0;
    DocumentCollection *collection;
    StopwordList stopwords;
    InvertedIndex index;
    Query *queries = NULL;
    Judgment *judgments = NULL;
    int query_count = 0;
    int judgment_count = 0;
    int max_id = 0;
    int *external_ids = NULL;
    double *scores = NULL;
    double *doc_norm = NULL;
    Ranked *ranked = NULL;
    FILE *csv;
    clock_t start;
    clock_t end;
    int i;
    int evaluated = 0;
    int skipped = 0;
    double sum_p5 = 0.0;
    double sum_r5 = 0.0;
    double sum_p10 = 0.0;
    double sum_r10 = 0.0;
    double sum_p20 = 0.0;
    double sum_r20 = 0.0;
    double sum_rr = 0.0;

    printf("=== E evaluation driver ===\n");
    printf("Documents: %s\nQueries:   %s\nQrels:     %s\nScoring:   %s\n",
           docs_path, queries_path, qrels_path,
           use_tfidf ? "TF-IDF cosine" : "raw TF sum");

    collection = load_collection(docs_path);
    if (collection == NULL || collection->count == 0) {
        printf("Error: no documents loaded.\n");
        free_collection(collection);
        return 1;
    }
    for (i = 0; i < collection->count; i++) {
        if (collection->docs[i].doc_id > max_id) {
            max_id = collection->docs[i].doc_id;
        }
    }

    memset(&stopwords, 0, sizeof(stopwords));
    if (!stopwords_load(stopword_path, &stopwords)) {
        printf("Warning: could not load %s; no stopword filtering.\n",
               stopword_path);
        stopwords.count = 0;
    } else {
        printf("Loaded %d stopwords.\n", stopwords.count);
    }

    if (!load_queries(queries_path, &queries, &query_count)) {
        printf("No queries loaded.\n");
        free_collection(collection);
        return 1;
    }
    if (!load_qrels(qrels_path, &judgments, &judgment_count)) {
        printf("No qrels loaded.\n");
        free_collection(collection);
        free(queries);
        return 1;
    }
    printf("Loaded %d queries and %d positive judgments.\n",
           query_count, judgment_count);

    index_init(&index);
    printf("Building index...\n");
    start = clock();
    if (!index_build(&index, collection)) {
        printf("Error: index_build failed.\n");
        free_collection(collection);
        return 1;
    }
    end = clock();
    printf("Index built in %.2f ms: %d terms, %d postings.\n",
           1000.0 * (double)(end - start) / (double)CLOCKS_PER_SEC,
           index.term_count, index.posting_count);

    external_ids = (int *)malloc(((size_t)max_id + 1) * sizeof(int));
    scores = (double *)malloc(((size_t)max_id + 1) * sizeof(double));
    doc_norm = (double *)malloc(((size_t)max_id + 1) * sizeof(double));
    ranked = (Ranked *)malloc(((size_t)max_id + 1) * sizeof(Ranked));
    if (external_ids == NULL || scores == NULL || doc_norm == NULL ||
        ranked == NULL) {
        printf("Out of memory.\n");
        index_free(&index);
        free_collection(collection);
        free(queries);
        free(judgments);
        free(doc_norm);
        return 1;
    }
    for (i = 0; i <= max_id; i++) {
        doc_norm[i] = 0.0;
    }
    for (i = 0; i < collection->count; i++) {
        int id = collection->docs[i].doc_id;
        int external = external_doc_id(collection->docs[i].filename);
        if (id >= 0 && id <= max_id && external > 0) {
            external_ids[id] = external;
        }
    }

    if (use_tfidf) {
        const Term *term;
        for (term = index.terms; term != NULL; term = term->next) {
            const Posting *posting;
            for (posting = term->postings; posting != NULL;
                 posting = posting->next) {
                if (posting->doc_id >= 0 && posting->doc_id <= max_id) {
                    double tf = (double)posting->term_frequency;
                    doc_norm[posting->doc_id] += tf * tf;
                }
            }
        }
        for (i = 0; i <= max_id; i++) {
            doc_norm[i] = sqrt(doc_norm[i]);
            if (doc_norm[i] <= 0.0) {
                doc_norm[i] = 1.0;
            }
        }
    }

    csv = fopen(csv_path, "w");
    if (csv != NULL) {
        fprintf(csv, "query_id,query,P@5,R@5,P@10,R@10,P@20,R@20,RR,"
                     "relevant,returned\n");
    } else {
        printf("Warning: cannot write %s\n", csv_path);
    }

    for (i = 0; i < query_count; i++) {
        char terms[MAX_QUERY_TERMS][MAX_WORD_LENGTH];
        int term_count = 0;
        int position = 0;
        char word[MAX_WORD_LENGTH];
        int j;
        int ranked_count = 0;
        int relevant_total;
        int hits5 = 0;
        int hits10 = 0;
        int hits20 = 0;
        int first_rank = 0;
        double p5;
        double r5;
        double p10;
        double r10;
        double p20;
        double r20;
        double rr;

        relevant_total = count_relevant(judgments, judgment_count, queries[i].id);
        if (relevant_total == 0) {
            skipped++;
            continue;
        }

        memset(scores, 0, ((size_t)max_id + 1) * sizeof(double));
        while (tokenizer_next(queries[i].text, &position, word,
                              MAX_WORD_LENGTH)) {
            const Term *term;
            const Posting *posting;
            int duplicate = 0;
            int k;

            if (stopwords_contains(&stopwords, word)) {
                continue;
            }
            for (k = 0; k < term_count; k++) {
                if (strcmp(terms[k], word) == 0) {
                    duplicate = 1;
                    break;
                }
            }
            if (duplicate || term_count >= MAX_QUERY_TERMS) {
                continue;
            }
            snprintf(terms[term_count], MAX_WORD_LENGTH, "%s", word);
            term_count++;

            term = index_find_term(&index, word);
            if (term == NULL) {
                continue;
            }
            {
                double weight = 1.0;
                if (use_tfidf) {
                    double df = (double)term->document_frequency;
                    weight = log(((double)collection->count + 1.0) /
                                 (df + 1.0)) + 1.0;
                }
                for (posting = term->postings; posting != NULL;
                     posting = posting->next) {
                    if (posting->doc_id >= 0 && posting->doc_id <= max_id) {
                        scores[posting->doc_id] +=
                            (double)posting->term_frequency * weight;
                    }
                }
            }
        }

        if (use_tfidf) {
            for (j = 1; j <= max_id; j++) {
                if (scores[j] > 0.0) {
                    scores[j] /= doc_norm[j];
                }
            }
        }

        for (j = 1; j <= max_id; j++) {
            if (scores[j] > 0.0) {
                ranked[ranked_count].doc_id = j;
                ranked[ranked_count].score = scores[j];
                ranked_count++;
            }
        }
        qsort(ranked, (size_t)ranked_count, sizeof(Ranked), compare_ranked);

        for (j = 0; j < ranked_count; j++) {
            int external = external_ids[ranked[j].doc_id];
            if (is_relevant(judgments, judgment_count, queries[i].id, external)) {
                if (j < 5) {
                    hits5++;
                }
                if (j < 10) {
                    hits10++;
                }
                if (j < 20) {
                    hits20++;
                }
                if (first_rank == 0) {
                    first_rank = j + 1;
                }
            }
        }

        p5 = (double)hits5 / 5.0;
        r5 = (double)hits5 / (double)relevant_total;
        p10 = (double)hits10 / 10.0;
        r10 = (double)hits10 / (double)relevant_total;
        p20 = (double)hits20 / 20.0;
        r20 = (double)hits20 / (double)relevant_total;
        rr = first_rank > 0 ? 1.0 / (double)first_rank : 0.0;

        sum_p5 += p5;
        sum_r5 += r5;
        sum_p10 += p10;
        sum_r10 += r10;
        sum_p20 += p20;
        sum_r20 += r20;
        sum_rr += rr;
        evaluated++;

        if (csv != NULL) {
            fprintf(csv, "%d,\"%s\",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d\n",
                    queries[i].id, queries[i].text, p5, r5, p10, r10, p20,
                    r20, rr, relevant_total, ranked_count);
        }
    }

    if (csv != NULL) {
        fclose(csv);
    }

    printf("\n=== Evaluation results (%d queries, %d skipped) ===\n",
           evaluated, skipped);
    if (evaluated > 0) {
        printf("Precision@5:  %.4f    Recall@5:  %.4f\n",
               sum_p5 / evaluated, sum_r5 / evaluated);
        printf("Precision@10: %.4f    Recall@10: %.4f\n",
               sum_p10 / evaluated, sum_r10 / evaluated);
        printf("Precision@20: %.4f    Recall@20: %.4f\n",
               sum_p20 / evaluated, sum_r20 / evaluated);
        printf("MRR:          %.4f\n", sum_rr / evaluated);
    }

    free(external_ids);
    free(scores);
    free(doc_norm);
    free(ranked);
    index_free(&index);
    free_collection(collection);
    for (i = 0; i < query_count; i++) {
        free(queries[i].text);
    }
    free(queries);
    free(judgments);
    return evaluated > 0 ? 0 : 1;
}
