#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge.h"
#include "d_search.h"
#include "document.h"
#include "document_stats.h"
#include "index.h"
#include "persistence.h"
#include "stopwords.h"

typedef struct {
    DocumentCollection *collection;
    InvertedIndex       index;
    StopwordList        stopwords;
    Bridge              bridge;
    DSearchResults      last_results;
    int                 index_ready;
    int                 results_valid;
} App;

/* ------------------------------------------------------------------ */
/* Input helpers (fgets based: bounded, EOF-safe)                      */
/* ------------------------------------------------------------------ */

static int read_line(char *buffer, size_t size)
{
    size_t length;
    int ch;

    if (buffer == NULL || size == 0) {
        return 0;
    }
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return 1;
    }
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard the rest of an over-long line */
    }
    return 1;
}

/* 1 = ok, 0 = EOF, -1 = invalid integer */
static int read_int(const char *prompt, int *value)
{
    char line[64];
    char *end;
    long parsed;

    printf("%s", prompt);
    if (!read_line(line, sizeof(line))) {
        return 0;
    }
    parsed = strtol(line, &end, 10);
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (end == line || *end != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
        return -1;
    }
    *value = (int)parsed;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Application state                                                   */
/* ------------------------------------------------------------------ */

static void app_init(App *app)
{
    memset(app, 0, sizeof(*app));
    index_init(&app->index);
}

static void app_free(App *app)
{
    d_free_search_results(&app->last_results);
    index_free(&app->index);
    free_collection(app->collection);
    app->collection = NULL;
}

static void reset_search_state(App *app)
{
    d_free_search_results(&app->last_results);
    app->results_valid = 0;
}

static void load_documents(App *app)
{
    reset_search_state(app);
    index_free(&app->index);
    app->index_ready = 0;
    if (app->collection != NULL) {
        free_collection(app->collection);
        app->collection = NULL;
    }

    printf("Loading documents from 'data' folder...\n");
    app->collection = load_collection("data");
    if (app->collection == NULL || app->collection->count == 0) {
        printf("Error: no documents loaded. Check that 'data' exists and "
               "contains readable .txt files.\n");
        if (app->collection != NULL) {
            free_collection(app->collection);
            app->collection = NULL;
        }
        return;
    }

    memset(&app->stopwords, 0, sizeof(app->stopwords));
    if (stopwords_load("stopwords.txt", &app->stopwords)) {
        printf("Loaded %d stopwords.\n", app->stopwords.count);
    } else {
        printf("Warning: stopwords.txt not found; query terms will not be "
               "filtered.\n");
        app->stopwords.count = 0;
    }

    if (!document_stats_process_collection(app->collection, &app->stopwords)) {
        printf("Warning: some document statistics could not be computed.\n");
    }

    app->bridge.docs = app->collection;
    app->bridge.index = &app->index;
    app->bridge.stopwords = &app->stopwords;

    print_collection_stats(app->collection);
    printf("Next: option 2 builds the inverted index.\n");
}

static void build_index(App *app)
{
    if (app->collection == NULL) {
        printf("Error: load documents first (option 1).\n");
        return;
    }

    printf("Building inverted index...\n");
    if (!index_build(&app->index, app->collection)) {
        printf("Error: index construction failed (out of memory?).\n");
        app->index_ready = 0;
        return;
    }

    app->index_ready = 1;
    reset_search_state(app);
    index_print_stats(&app->index);
}

static void show_statistics(App *app)
{
    if (app->collection == NULL) {
        printf("Error: load documents first (option 1).\n");
        return;
    }
    print_collection_stats(app->collection);
    if (app->index_ready) {
        index_print_stats(&app->index);
    } else {
        printf("Index has not been built yet (option 2).\n");
    }
}

static void search(App *app)
{
    char query[512];
    char line[64];
    int top_n = 5;
    DStatus status;

    if (app->collection == NULL) {
        printf("Error: load documents first (option 1).\n");
        return;
    }
    if (!app->index_ready) {
        printf("Error: build the index first (option 2).\n");
        return;
    }

    printf("Enter search query (empty to cancel): ");
    if (!read_line(query, sizeof(query))) {
        printf("\n");
        return;
    }
    if (query[0] == '\0') {
        printf("Empty query: nothing to search.\n");
        return;
    }

    printf("Top N results (0 = all, default 5): ");
    if (!read_line(line, sizeof(line))) {
        printf("\n");
        return;
    }
    if (line[0] != '\0') {
        char *end;
        long parsed = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') {
            end++;
        }
        if (end == line || *end != '\0' || parsed < 0 || parsed > 100000) {
            printf("Invalid top-N value; using 5.\n");
        } else {
            top_n = (int)parsed;
        }
    }

    reset_search_state(app);
    status = bridge_search(&app->bridge, query, (size_t)top_n,
                           &app->last_results);
    if (status == D_STATUS_TOKENIZER_ERROR) {
        printf("No searchable terms: the query is empty or contains only "
               "stopwords.\n");
        return;
    }
    if (status != D_STATUS_OK) {
        printf("Search failed: %s\n", d_status_string(status));
        return;
    }

    app->results_valid = 1;
    printf("\n--- Search Results for \"%s\" ---\n", query);
    d_print_results(stdout, &app->last_results,
                    bridge_document_name, &app->bridge);
}

static void save_results(App *app)
{
    DStatus status;

    if (!app->results_valid) {
        printf("No search results to save. Run a search first (option 4).\n");
        return;
    }

    status = d_save_results_csv("report.csv", &app->last_results,
                                bridge_document_name, &app->bridge);
    if (status == D_STATUS_OK) {
        printf("Search results saved to report.csv.\n");
    } else {
        printf("Could not save report.csv: %s\n", d_status_string(status));
    }
}

static void save_index(App *app)
{
    if (!app->index_ready) {
        printf("Error: build the index first (option 2).\n");
        return;
    }
    if (index_save(&app->index, "index.txt")) {
        printf("Index saved to index.txt.\n");
    } else {
        printf("Error: could not save index.txt.\n");
    }
}

static void load_index(App *app)
{
    if (app->collection == NULL) {
        printf("Error: load documents first (option 1), so document IDs can "
               "be mapped to file names.\n");
        return;
    }
    if (index_load(&app->index, "index.txt")) {
        app->index_ready = 1;
        reset_search_state(app);
        printf("Index loaded from index.txt.\n");
        index_print_stats(&app->index);
        printf("Note: the loaded index must describe the documents in data/.\n");
    } else {
        printf("Error: could not load index.txt (missing or corrupt).\n");
    }
}

static void view_document(App *app)
{
    int id;
    int result;
    Document *document;

    if (app->collection == NULL) {
        printf("Error: load documents first (option 1).\n");
        return;
    }

    result = read_int("Enter Document ID to view: ", &id);
    if (result == 0) {
        printf("\n");
        return;
    }
    if (result < 0) {
        printf("Invalid document ID.\n");
        return;
    }

    document = get_document_by_id(app->collection, id);
    if (document == NULL) {
        printf("Document with ID %d was not found.\n", id);
        return;
    }

    printf("\n--- Document %d: %s ---\n", document->doc_id,
           document->filename);
    printf("%s\n", document->text != NULL ? document->text : "(empty)");
    printf("--- indexed terms: %ld, unique terms: %ld ---\n",
           document->total_terms, document->unique_terms);
}

static void show_menu(void)
{
    printf("\n===== Document Search & IR System =====\n");
    printf(" 1. Load Document Collection\n");
    printf(" 2. Build Inverted Index\n");
    printf(" 3. Show Collection / Index Statistics\n");
    printf(" 4. Search\n");
    printf(" 5. View Document\n");
    printf(" 6. Save Last Search Results (report.csv)\n");
    printf(" 7. Save Index (index.txt)\n");
    printf(" 8. Load Index (index.txt)\n");
    printf(" 0. Exit\n");
}

int main(void)
{
    App app;
    int choice;

    app_init(&app);
    printf("COMP1028 Document Search & IR System\n");

    for (;;) {
        int result;

        show_menu();
        result = read_int("Choose an option: ", &choice);
        if (result == 0) {
            printf("\nInput closed. Exiting.\n");
            break;
        }
        if (result < 0) {
            printf("Invalid input: please enter a number from the menu.\n");
            continue;
        }

        switch (choice) {
        case 0:
            printf("Exiting...\n");
            app_free(&app);
            return 0;
        case 1:
            load_documents(&app);
            break;
        case 2:
            build_index(&app);
            break;
        case 3:
            show_statistics(&app);
            break;
        case 4:
            search(&app);
            break;
        case 5:
            view_document(&app);
            break;
        case 6:
            save_results(&app);
            break;
        case 7:
            save_index(&app);
            break;
        case 8:
            load_index(&app);
            break;
        default:
            printf("Invalid choice: please enter a number from the menu.\n");
            break;
        }
    }

    app_free(&app);
    return 0;
}
