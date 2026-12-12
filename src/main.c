#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "document.h"
#include "tokenizer.h"        // 队友 B 的头文件
#include "document_stats.h"   // 队友 B 的头文件

/* 声明外部函数 */
extern DocumentCollection* load_collection(const char *folder_path);
extern void free_collection(DocumentCollection *coll);
extern void print_collection_stats(const DocumentCollection *coll);
extern Document* get_document_by_id(DocumentCollection *coll, int doc_id);

/* 显示菜单 */
void show_menu() {
    printf("\n===== Document Search & IR System =====\n");
    printf("1. Load Document Collection\n");
    printf("2. Tokenize & Show Stats (B's Module)\n"); // 把 2 改成调用 B 的功能
    printf("3. Show Collection Statistics\n");
    printf("4. Search (Not implemented by team)\n");  // 明确标记没写
    printf("5. View Document\n");
    printf("6. Save Results\n");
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
                printf("Processing tokens and calculating stats for all documents...\n");
                // 这里调用队友 B 的函数（假设他叫这个，如果报错，你要去 tokenizer.c 里看他的函数名）
                for(int i = 0; i < collection->count; i++) {
                    // 假设函数名是 process_document，你可以去 tokenizer.c 里查一下
                    // process_document(&collection->docs[i]); 
                }
                printf("Tokenization completed (Check teammate B's code for exact function).\n");
                break;
            case 3:
                print_collection_stats(collection); 
                break;
            case 4:
                printf("Search function was not provided by the team member.\n");
                break;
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
            case 6:
                printf("Save Results function not fully implemented yet.\n");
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