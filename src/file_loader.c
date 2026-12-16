#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "document.h"

/* strdup() is POSIX, not standard C: keep a local copy so that the project
   builds cleanly with -std=c11 as well as -std=gnu11. */
static char *copy_string(const char *source)
{
    size_t length;
    char *copy;

    if (source == NULL) {
        return NULL;
    }
    length = strlen(source);
    copy = (char *)malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, source, length + 1);
    return copy;
}

char *read_file_text(const char *filepath)
{
    FILE *file;
    long size;
    size_t read_count;
    char *text;

    if (filepath == NULL) {
        return NULL;
    }

    /* Binary mode avoids the text-mode \r\n translation, which otherwise makes
       the ftell() size disagree with the number of bytes fread() returns. */
    file = fopen(filepath, "rb");
    if (file == NULL) {
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    size = ftell(file);
    if (size < 0) {
        fclose(file);
        return NULL;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }

    text = (char *)malloc((size_t)size + 1);
    if (text == NULL) {
        fclose(file);
        return NULL;
    }

    read_count = fread(text, 1, (size_t)size, file);
    if (ferror(file)) {
        free(text);
        fclose(file);
        return NULL;
    }

    text[read_count] = '\0';
    fclose(file);
    return text;
}

DocumentCollection *load_collection(const char *folder_path)
{
    DocumentCollection *coll;
    DIR *dir;
    struct dirent *entry;
    int capacity = 16;
    int doc_id_counter = 1;

    if (folder_path == NULL) {
        return NULL;
    }

    coll = (DocumentCollection *)calloc(1, sizeof(DocumentCollection));
    if (coll == NULL) {
        return NULL;
    }

    dir = opendir(folder_path);
    if (dir == NULL) {
        printf("Error: cannot open folder '%s'.\n", folder_path);
        return coll;
    }

    coll->docs = (Document *)malloc((size_t)capacity * sizeof(Document));
    if (coll->docs == NULL) {
        printf("Error: out of memory while loading documents.\n");
        closedir(dir);
        free(coll);
        return NULL;
    }

    while ((entry = readdir(dir)) != NULL) {
        int len;
        char fullpath[1024];
        int written;
        char *text;
        char *filename;
        char *filepath;
        Document *doc;

        if (entry->d_name[0] == '.') {
            continue;
        }
        len = (int)strlen(entry->d_name);
        if (len < 4 || strcmp(entry->d_name + len - 4, ".txt") != 0) {
            continue;
        }

        written = snprintf(fullpath, sizeof(fullpath), "%s/%s",
                           folder_path, entry->d_name);
        if (written < 0 || (size_t)written >= sizeof(fullpath)) {
            printf("Warning: path too long, skipped: %s\n", entry->d_name);
            continue;
        }

        text = read_file_text(fullpath);
        if (text == NULL) {
            printf("Warning: cannot read '%s', skipped.\n", entry->d_name);
            continue;
        }

        if (coll->count == capacity) {
            int new_capacity = capacity * 2;
            Document *new_docs = (Document *)realloc(
                coll->docs, (size_t)new_capacity * sizeof(Document));
            if (new_docs == NULL) {
                printf("Error: out of memory while growing the document list.\n");
                free(text);
                break;
            }
            coll->docs = new_docs;
            capacity = new_capacity;
        }

        filename = copy_string(entry->d_name);
        filepath = copy_string(fullpath);
        if (filename == NULL || filepath == NULL) {
            free(filename);
            free(filepath);
            free(text);
            printf("Error: out of memory while copying document metadata.\n");
            break;
        }

        doc = &coll->docs[coll->count];
        doc->doc_id = doc_id_counter++;
        doc->filename = filename;
        doc->filepath = filepath;
        doc->text = text;
        doc->total_terms = 0;
        doc->unique_terms = 0;

        coll->count++;
        printf("Loaded: %s (ID: %d)\n", doc->filename, doc->doc_id);
    }

    closedir(dir);
    return coll;
}

void free_collection(DocumentCollection *coll)
{
    int i;

    if (coll == NULL) {
        return;
    }
    for (i = 0; i < coll->count; i++) {
        free(coll->docs[i].filename);
        free(coll->docs[i].filepath);
        free(coll->docs[i].text);
    }
    free(coll->docs);
    free(coll);
}

void print_collection_stats(const DocumentCollection *coll)
{
    double average;

    if (coll == NULL || coll->count == 0) {
        printf("Collection is empty. Load documents first (option 1).\n");
        return;
    }

    average = (double)coll->total_terms / (double)coll->count;
    printf("\n--- Collection Statistics ---\n");
    printf("Documents:                    %d\n", coll->count);
    printf("Total indexed terms:          %ld\n", coll->total_terms);
    printf("Average terms per document:   %.2f\n", average);
    printf("------------------------------\n");
}

Document *get_document_by_id(DocumentCollection *coll, int doc_id)
{
    int i;

    if (coll == NULL) {
        return NULL;
    }
    for (i = 0; i < coll->count; i++) {
        if (coll->docs[i].doc_id == doc_id) {
            return &coll->docs[i];
        }
    }
    return NULL;
}
