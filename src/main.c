#include <stdio.h>
#include <stdlib.h>
#include "document.h"
#include <string.h>

extern DocumentCollection* load_collection(const char *folder_path);
extern void free_collection(DocumentCollection *coll);
extern void print_collection_stats(const DocumentCollection *coll);
extern Document* get_document_by_id(DocumentCollection *coll, int doc_id);

void show_menu() {
    printf("\n===== Document Search & IR System =====\n");
    printf("1. Load Document Collection\n");
    printf("2. Build Index (To be implemented)\n");
    printf("3. Show Statistics\n");
    printf("4. Search (To be implemented)\n");
    printf("5. View Document (To be implemented)\n");
    printf("6. Save Results (To be implemented)\n");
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
                printf("Building index...\n");
                break;
            case 3:
                print_collection_stats(collection); 
                break;
            case 4:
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
                    while(getchar() != '\n'); // 清理垃圾输入
                }
                break;
            }
            case 6:
                printf("Not implemented yet.\n");
                break;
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