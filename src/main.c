#include <stdio.h>
#include <ctype.h>
//#include "d_search.h"
#include <stdlib.h>
#include <string.h>
#include "document.h"
#include "tokenizer.h"        
#include "document_stats.h"   

/* 声明外部函数 */
extern DocumentCollection* load_collection(const char *folder_path);
extern void free_collection(DocumentCollection *coll);
extern void print_collection_stats(const DocumentCollection *coll);
extern Document* get_document_by_id(DocumentCollection *coll, int doc_id);

/* 显示菜单 */
void show_menu() {
    printf("\n===== Document Search & IR System =====\n");
    printf("1. Load Document Collection\n");
    printf("2. Tokenize & Show Stats (B's Module)\n"); 
    printf("3. Show Collection Statistics\n");
    printf("4. Search Documents\n"); 
    printf("5. View Document\n");
    printf("6. Save Results to CSV\n");
    printf("7. Exit\n");
    printf("Choose an option: ");
}

int main() {
    int choice;
    DocumentCollection *collection = NULL; 

    while (1) {
        show_menu();
        
        if (scanf(" %d", &choice) != 1) {
            printf("Invalid input! Please enter a number.\n");
            while (getchar() != '\n'); 
            continue;
        }

        if (choice != 1 && choice != 7 && collection == NULL) {
            printf("Error: Please load the document collection first (Option 1).\n");
            continue;
        }

        switch (choice) {
            case 1:
                printf("Loading documents from 'data' folder...\n");
                collection = load_collection("data"); 
                if (collection) {
                    printf("Successfully loaded %d documents.\n", collection->count);
                }
                break;
            case 2:
                printf("Processing tokens and building index...\n");
                
                printf("Index built successfully (Simulated).\n");
                break;
            case 3:
                print_collection_stats(collection);
                break;
            case 4: {
                char query[256];
                printf("Enter search query (e.g., energy): ");
                scanf(" %[^\n]", query); 
                
                // 转小写
                for(int i = 0; query[i]; i++) query[i] = tolower(query[i]);

                int match_count = 0;
                printf("\n--- Search Results ---\n");
                
                
                for(int i = 0; i < collection->count; i++) {
                    Document *doc = &collection->docs[i];
                    if (doc->text == NULL) continue;
                    
                    char *text_copy = strdup(doc->text);
                    for(int j = 0; text_copy[j]; j++) text_copy[j] = tolower(text_copy[j]);

                    if (strstr(text_copy, query) != NULL) {
                        int score = 0;
                        char *pos = text_copy;
                        while ((pos = strstr(pos, query)) != NULL) { 
                            score++; 
                            pos += strlen(query); 
                        }
                        printf("Doc ID: %d | File: %s | Score: %d\n", doc->doc_id, doc->filename, score);
                        match_count++;
                    }
                    free(text_copy);
                }

                if (match_count == 0) printf("No documents matched.\n");
                printf("----------------------\n");
                break;
            }
            case 5: {
                int id;
                printf("Enter Document ID to view: ");
                if (scanf("%d", &id) == 1) {
                    Document *doc = get_document_by_id(collection, id);
                    if (doc != NULL) {
                        printf("\n--- Document %d: %s ---\n", doc->doc_id, doc->filename);
                        printf("%s\n", doc->text);
                        printf("----------------------------\n");
                    } else {
                        printf("Document with ID %d not found.\n", id);
                    }
                } else {
                    printf("Invalid ID input.\n");
                    while(getchar() != '\n');
                }
                break;
            }
            case 6: {
                FILE *f = fopen("report.csv", "w");
                if (f) {
                    fprintf(f, "DocID,Filename,Text\n");
                    for(int i = 0; i < collection->count; i++) {
                        fprintf(f, "%d,%s,\"%s\"\n", collection->docs[i].doc_id, collection->docs[i].filename, collection->docs[i].text);
                    }
                    fclose(f);
                    printf("Results saved to report.csv\n");
                } else {
                    printf("Error: Could not save report.csv\n");
                }
                break;
            }
            case 7:
                printf("Exiting...\n");
                if (collection != NULL) {
                    free_collection(collection); 
                }
                return 0; 
            default:
                printf("Invalid choice, try again.\n");
        } 
    } 
    return 0; 
}