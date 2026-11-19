#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>  
#include "document.h"


char* read_file_text(const char* filepath) {
    FILE *f = fopen(filepath, "r");
    if (!f) return NULL; 

    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *text = (char*)malloc(size + 1);
    if (text) {
        fread(text, 1, size, f);
        text[size] = '\0';      
    }
    fclose(f);
    return text;
}


DocumentCollection* load_collection(const char *folder_path) {
    DocumentCollection *coll = (DocumentCollection*)malloc(sizeof(DocumentCollection));
    coll->docs = NULL;
    coll->count = 0;
    coll->total_terms = 0;

    DIR *dir = opendir(folder_path);
    if (!dir) {
        printf("Error: Cannot open folder %s\n", folder_path);
        return coll;
    }

    struct dirent *entry;
    int capacity = 10; 
    coll->docs = (Document*)malloc(capacity * sizeof(Document));

    int doc_id_counter = 1;

    
    while ((entry = readdir(dir)) != NULL) {
        
        if (entry->d_name[0] == '.') continue;
        int len = strlen(entry->d_name);
        if (len < 4 || strcmp(entry->d_name + len - 4, ".txt") != 0) continue;

        
        if (coll->count >= capacity) {
            capacity *= 2;
            coll->docs = (Document*)realloc(coll->docs, capacity * sizeof(Document));
        }

       
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", folder_path, entry->d_name);

        
        Document *doc = &coll->docs[coll->count];
        doc->doc_id = doc_id_counter++;
        doc->filename = strdup(entry->d_name);
        doc->filepath = strdup(fullpath);
        doc->text = read_file_text(fullpath);
        doc->total_terms = 0; 
        doc->unique_terms = 0;

        if (doc->text) {
            coll->count++;
            printf("Loaded: %s (ID: %d)\n", doc->filename, doc->doc_id);
        }
    }
    closedir(dir);
    return coll;
}


void free_collection(DocumentCollection *coll) {
    if (!coll) return;
    for (int i = 0; i < coll->count; i++) {
        free(coll->docs[i].filename);
        free(coll->docs[i].filepath);
        free(coll->docs[i].text);
    }
    free(coll->docs);
    free(coll);
}


void print_collection_stats(const DocumentCollection *coll) {
    if (!coll || coll->count == 0) {
        printf("Collection is empty. Load documents first.\n");
        return;
    }
    printf("\n--- Collection Statistics ---\n");
    printf("Total Documents: %d\n", coll->count);
    printf("-----------------------------\n");
}


Document* get_document_by_id(DocumentCollection *coll, int doc_id) {
    if (!coll) return NULL;
    for (int i = 0; i < coll->count; i++) {
        if (coll->docs[i].doc_id == doc_id) {
            return &coll->docs[i];
        }
    }
    return NULL;
}